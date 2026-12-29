// Copyright (c) 2018-2023 Daniel Kraft
// Copyright (c) 2026 The DigiByte-II Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef DIGIBYTE_RPC_AUXPOW_MINER_H
#define DIGIBYTE_RPC_AUXPOW_MINER_H

#include <node/miner.h>
#include <primitives/block.h>
#include <script/script.h>
#include <script/standard.h>
#include <sync.h>
#include <txmempool.h>
#include <uint256.h>
#include <univalue.h>

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class CBlockIndex;
class ChainstateManager;
namespace node { struct NodeContext; }

class AuxpowMiner
{
private:
    mutable RecursiveMutex cs;

    std::vector<std::unique_ptr<node::CBlockTemplate>> templates;
    std::map<uint256, const CBlock*> blocks;
    std::map<std::pair<CScriptID, int>, const CBlock*> curBlocks;

    unsigned txUpdatedLast{0};
    const CBlockIndex* pindexPrev{nullptr};
    uint64_t startTime{0};

    const CBlock* getCurrentBlock(const ChainstateManager& chainman,
                                  const CTxMemPool& mempool,
                                  const CScript& scriptPubKey,
                                  int algo,
                                  uint256& target);

    const CBlock* lookupSavedBlock(const std::string& hashHex) const;

public:
    AuxpowMiner() = default;

    UniValue createAuxBlock(node::NodeContext& node,
                            const CScript& scriptPubKey,
                            int algo);

    bool submitAuxBlock(node::NodeContext& node,
                        const std::string& hashHex,
                        const std::string& auxpowHex) const;

    static AuxpowMiner& get();
};

#endif // DIGIBYTE_RPC_AUXPOW_MINER_H
