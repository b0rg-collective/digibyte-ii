// Copyright (c) 2018-2023 Daniel Kraft
// Copyright (c) 2026 The DigiByte-II Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <pow.h>
#include <rpc/auxpow_miner.h>

#include <arith_uint256.h>
#include <auxpow.h>
#include <chainparams.h>
#include <consensus/merkle.h>
#include <net.h>
#include <node/context.h>
#include <rpc/blockchain.h>
#include <rpc/protocol.h>
#include <rpc/request.h>
#include <rpc/server_util.h>
#include <util/strencodings.h>
#include <util/time.h>
#include <validation.h>

#include <cassert>

namespace
{

using node::BlockAssembler;

void auxMiningCheck(const node::NodeContext& node)
{
    const auto& connman = EnsureConnman(node);
    const auto& chainman = EnsureChainman(node);

    if (connman.GetNodeCount(ConnectionDirection::Both) == 0
        && !Params().MineBlocksOnDemand())
        throw JSONRPCError(RPC_CLIENT_NOT_CONNECTED,
                           "DigiByte-II is not connected!");

    if (chainman.IsInitialBlockDownload() && !Params().MineBlocksOnDemand())
        throw JSONRPCError(RPC_CLIENT_IN_INITIAL_DOWNLOAD,
                           "DigiByte-II is downloading blocks...");

    {
        LOCK(cs_main);
        const auto auxpowStart = Params().GetConsensus().nAuxpowStartHeight;
        if (chainman.ActiveHeight() + 1 < auxpowStart)
            throw JSONRPCError(RPC_MISC_ERROR,
                               strprintf("AuxPoW mining is not active until height %d (current height %d)",
                                         auxpowStart, chainman.ActiveHeight()));
    }
}

} // anonymous namespace

const CBlock* AuxpowMiner::getCurrentBlock(const ChainstateManager& chainman,
                                           const CTxMemPool& mempool,
                                           const CScript& scriptPubKey,
                                           int algo,
                                           uint256& target)
{
    AssertLockHeld(cs);
    const CBlock* pblockCur = nullptr;

    {
        LOCK(cs_main);
        const auto& consensus = Params().GetConsensus();
        const CBlockIndex* tip = chainman.ActiveChain().Tip();
        if (!IsAlgoActive(tip, consensus, algo)) {
            throw JSONRPCError(RPC_INVALID_PARAMETER,
                               strprintf("Algorithm '%s' is not active at height %d",
                                         GetAlgoName(algo), tip ? tip->nHeight + 1 : 0));
        }

        const auto key = std::make_pair(CScriptID(scriptPubKey), algo);
        auto iter = curBlocks.find(key);
        if (iter != curBlocks.end())
            pblockCur = iter->second;

        if (pblockCur == nullptr
            || pindexPrev != tip
            || (mempool.GetTransactionsUpdated() != txUpdatedLast
                && GetTime() - startTime > 60))
        {
            if (pindexPrev != tip)
            {
                blocks.clear();
                templates.clear();
                curBlocks.clear();
            }

            std::unique_ptr<node::CBlockTemplate> newBlock
                = BlockAssembler(chainman.ActiveChainstate(), &mempool)
                    .CreateNewBlock(scriptPubKey, algo);
            if (newBlock == nullptr)
                throw JSONRPCError(RPC_OUT_OF_MEMORY, "out of memory");

            txUpdatedLast = mempool.GetTransactionsUpdated();
            pindexPrev = chainman.ActiveTip();
            startTime = GetTime();

            // Set AuxPoW version: base version + chain ID + algo + AuxPoW flag
            newBlock->block.SetAuxpowVersion(false);
            newBlock->block.SetBaseVersion(BLOCK_VERSION_DEFAULT, consensus.nAuxpowChainId);
            newBlock->block.SetAlgo(algo);
            newBlock->block.SetAuxpowVersion(true);
            // Shears 2 Lanes: now that the block is flagged merge-mined, assign the merge-mined lane's difficulty.
            newBlock->block.nBits = GetNextWorkRequired(pindexPrev, &newBlock->block, consensus, algo);
            newBlock->block.hashMerkleRoot = BlockMerkleRoot(newBlock->block);

            pblockCur = &newBlock->block;
            curBlocks.emplace(key, pblockCur);
            blocks[pblockCur->GetHash()] = pblockCur;
            templates.push_back(std::move(newBlock));
        }
    }

    assert(pblockCur);

    arith_uint256 arithTarget;
    bool fNegative, fOverflow;
    arithTarget.SetCompact(pblockCur->nBits, &fNegative, &fOverflow);
    if (fNegative || fOverflow || arithTarget == 0)
        throw std::runtime_error("invalid difficulty bits in block");
    target = ArithToUint256(arithTarget);

    return pblockCur;
}

const CBlock* AuxpowMiner::lookupSavedBlock(const std::string& hashHex) const
{
    AssertLockHeld(cs);

    uint256 hash;
    hash.SetHex(hashHex);

    const auto iter = blocks.find(hash);
    if (iter == blocks.end())
        throw JSONRPCError(RPC_INVALID_PARAMETER, "block hash unknown");

    return iter->second;
}

UniValue AuxpowMiner::createAuxBlock(node::NodeContext& node,
                                     const CScript& scriptPubKey,
                                     int algo)
{
    LOCK(cs);
    auxMiningCheck(node);
    const auto& mempool = EnsureMemPool(node);
    const auto& chainman = EnsureChainman(node);

    uint256 target;
    const CBlock* pblock = getCurrentBlock(chainman, mempool, scriptPubKey, algo, target);

    UniValue result(UniValue::VOBJ);
    result.pushKV("hash", pblock->GetHash().GetHex());
    result.pushKV("chainid", pblock->GetChainId());
    result.pushKV("previousblockhash", pblock->hashPrevBlock.GetHex());
    result.pushKV("coinbasevalue", static_cast<int64_t>(pblock->vtx[0]->vout[0].nValue));
    result.pushKV("bits", strprintf("%08x", pblock->nBits));
    result.pushKV("height", static_cast<int64_t>(pindexPrev->nHeight + 1));
    result.pushKV("algo", GetAlgoName(pblock->GetAlgo()));
    result.pushKV("target", target.GetHex());
    result.pushKV("_target", HexStr(target));

    return result;
}

bool AuxpowMiner::submitAuxBlock(node::NodeContext& node,
                                 const std::string& hashHex,
                                 const std::string& auxpowHex) const
{
    auxMiningCheck(node);
    auto& chainman = EnsureChainman(node);

    std::shared_ptr<CBlock> shared_block;
    {
        LOCK(cs);
        const CBlock* pblock = lookupSavedBlock(hashHex);
        shared_block = std::make_shared<CBlock>(*pblock);
    }

    const std::vector<unsigned char> vchAuxPow = ParseHex(auxpowHex);
    CDataStream ss(vchAuxPow, SER_NETWORK, PROTOCOL_VERSION);
    std::unique_ptr<CAuxPow> pow(new CAuxPow());
    try {
        ss >> *pow;
    } catch (const std::exception& e) {
        throw JSONRPCError(RPC_DESERIALIZATION_ERROR, strprintf("AuxPoW decode failed: %s", e.what()));
    }
    shared_block->SetAuxpow(std::move(pow));
    assert(shared_block->GetHash().GetHex() == hashHex);

    return chainman.ProcessNewBlock(shared_block, /*force_processing=*/true,
                                    /*min_pow_checked=*/true, nullptr);
}

AuxpowMiner& AuxpowMiner::get()
{
    static AuxpowMiner* instance = nullptr;
    static RecursiveMutex lock;

    LOCK(lock);
    if (instance == nullptr)
        instance = new AuxpowMiner();

    return *instance;
}
