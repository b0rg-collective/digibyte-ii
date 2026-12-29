// Copyright (c) 2011-2023 The Bitcoin Core developers
// Copyright (c) 2026 The DigiByte-II Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <common/args.h>
#include <primitives/pureheader.h>
#include <rpc/auxpow_miner.h>
#include <rpc/util.h>
#include <script/script.h>
#include <util/translation.h>
#include <wallet/rpc/util.h>
#include <wallet/wallet.h>

#include <univalue.h>

namespace wallet
{

namespace
{

class ReservedKeysForMining
{
private:
    struct PerWallet
    {
        CScript coinbaseScript;
        std::set<std::string> blockHashes;

        explicit PerWallet(const CScript& scr)
            : coinbaseScript(scr)
        {}
        PerWallet(PerWallet&&) = default;
    };

    std::map<std::string, PerWallet> data;
    mutable RecursiveMutex cs;

public:
    ReservedKeysForMining() = default;

    CScript GetCoinbaseScript(CWallet* pwallet)
    {
        LOCK2(cs, pwallet->cs_wallet);

        const auto mit = data.find(pwallet->GetName());
        if (mit != data.end())
            return mit->second.coinbaseScript;

        ReserveDestination rdest(pwallet, pwallet->m_default_address_type);
        const auto op_dest = rdest.GetReservedDestination(false);
        if (!op_dest)
            throw JSONRPCError(RPC_WALLET_KEYPOOL_RAN_OUT,
                               strprintf("Failed to generate mining address: %s",
                                         util::ErrorString(op_dest).original));
        rdest.KeepDestination();

        const CScript res = GetScriptForDestination(*op_dest);
        data.emplace(pwallet->GetName(), PerWallet(res));
        return res;
    }

    void AddBlockHash(const CWallet* pwallet, const std::string& hashHex)
    {
        LOCK(cs);
        const auto mit = data.find(pwallet->GetName());
        assert(mit != data.end());
        mit->second.blockHashes.insert(hashHex);
    }

    void MarkBlockSubmitted(const CWallet* pwallet, const std::string& hashHex)
    {
        LOCK(cs);
        const auto mit = data.find(pwallet->GetName());
        if (mit == data.end())
            return;
        if (mit->second.blockHashes.count(hashHex) > 0)
            data.erase(mit);
    }
};

ReservedKeysForMining g_mining_keys;

} // anonymous namespace

RPCHelpMan getauxblock()
{
    return RPCHelpMan{"getauxblock",
        "\nCreates or submits a merge-mined block.\n"
        "\nWithout arguments, creates a new block (using -miningalgo, default sha256d) and returns\n"
        "information required to merge-mine it. With two arguments, submits a solved\n"
        "auxpow for a previously returned block.\n",
        {
            {"hash", RPCArg::Type::STR_HEX, RPCArg::Optional::OMITTED, "Hash of the block to submit"},
            {"auxpow", RPCArg::Type::STR_HEX, RPCArg::Optional::OMITTED, "Serialised auxpow found"},
        },
        {
            RPCResult{"without arguments",
                RPCResult::Type::OBJ, "", "",
                {
                    {RPCResult::Type::STR_HEX, "hash", "hash of the created block"},
                    {RPCResult::Type::NUM, "chainid", "chain ID for this block"},
                    {RPCResult::Type::STR_HEX, "previousblockhash", "hash of the previous block"},
                    {RPCResult::Type::NUM, "coinbasevalue", "value of the block's coinbase"},
                    {RPCResult::Type::STR_HEX, "bits", "compressed target of the block"},
                    {RPCResult::Type::NUM, "height", "height of the block"},
                    {RPCResult::Type::STR, "algo", "mining algorithm (sha256d or scrypt)"},
                    {RPCResult::Type::STR_HEX, "target", "target in big-endian hex"},
                    {RPCResult::Type::STR_HEX, "_target", "target in reversed byte order"},
                },
            },
            {"with arguments",
                RPCResult::Type::BOOL, "", "whether the submitted block was correct"
            },
        },
        RPCExamples{
            HelpExampleCli("getauxblock", "")
            + HelpExampleCli("getauxblock", "\"hash\" \"serialised auxpow\"")
            + HelpExampleRpc("getauxblock", "")
        },
        [&](const RPCHelpMan& self, const JSONRPCRequest& request) -> UniValue
{
    if (request.params.size() != 0 && request.params.size() != 2)
        throw std::runtime_error(self.ToString());

    std::shared_ptr<CWallet> const wallet = GetWalletForJSONRPCRequest(request);
    if (!wallet) return NullUniValue;
    CWallet* const pwallet = wallet.get();

    if (pwallet->IsWalletFlagSet(WALLET_FLAG_DISABLE_PRIVATE_KEYS)) {
        throw JSONRPCError(RPC_WALLET_ERROR, "Error: Private keys are disabled for this wallet");
    }

    node::NodeContext* node = pwallet->chain().context();
    if (!node) {
        throw JSONRPCError(RPC_INTERNAL_ERROR, "Node context not found");
    }

    if (request.params.size() == 0)
    {
        const int algo = GetAlgoByName(gArgs.GetArg("-miningalgo", "sha256d"), ALGO_SHA256D);
        const CScript coinbaseScript = g_mining_keys.GetCoinbaseScript(pwallet);
        const UniValue res = AuxpowMiner::get().createAuxBlock(*node, coinbaseScript, algo);
        g_mining_keys.AddBlockHash(pwallet, res["hash"].get_str());
        return res;
    }

    assert(request.params.size() == 2);
    const std::string& hash = request.params[0].get_str();
    const bool fAccepted = AuxpowMiner::get().submitAuxBlock(*node, hash, request.params[1].get_str());
    if (fAccepted)
        g_mining_keys.MarkBlockSubmitted(pwallet, hash);

    return fAccepted;
},
    };
}

} // namespace wallet
