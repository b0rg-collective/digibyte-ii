// Copyright (c) 2010 Satoshi Nakamoto
// Copyright (c) 2009-2022 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <chainparams.h>

#include <chainparamsbase.h>
#include <common/args.h>
#include <consensus/params.h>
#include <deploymentinfo.h>
#include <logging.h>
#include <tinyformat.h>
#include <util/chaintype.h>
#include <util/strencodings.h>
#include <util/string.h>

#include <cassert>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

void ReadSigNetArgs(const ArgsManager& args, CChainParams::SigNetOptions& options)
{
    if (args.IsArgSet("-signetseednode")) {
        options.seeds.emplace(args.GetArgs("-signetseednode"));
    }
    if (args.IsArgSet("-signetchallenge")) {
        const auto signet_challenge = args.GetArgs("-signetchallenge");
        if (signet_challenge.size() != 1) {
            throw std::runtime_error("-signetchallenge cannot be multiple values.");
        }
        const auto val{TryParseHex<uint8_t>(signet_challenge[0])};
        if (!val) {
            throw std::runtime_error(strprintf("-signetchallenge must be hex, not '%s'.", signet_challenge[0]));
        }
        options.challenge.emplace(*val);
    }
}

static void ReadSplitOverrideArgs(const ArgsManager& args, std::optional<int>& split_height, std::optional<int>& v82612_height, std::optional<std::pair<int, uint256>>& split_checkpoint, std::optional<std::pair<int, uint32_t>>& test_nbits, std::optional<uint32_t>& test_aux_nbits, std::optional<uint32_t>& test_scrypt_nbits, std::optional<uint32_t>& test_scrypt_aux_nbits)
{
    if (auto h = args.GetIntArg("-1x0v82612height")) {
        if (*h < 0 || *h >= std::numeric_limits<int>::max()) {
            throw std::runtime_error(strprintf("Invalid -1x0v82612height value (%d).", *h));
        }
        v82612_height = static_cast<int>(*h);
    }
    if (auto h = args.GetIntArg("-1x0splitheight")) {
        if (*h < 0 || *h >= std::numeric_limits<int>::max()) {
            throw std::runtime_error(strprintf("Invalid -1x0splitheight value (%d).", *h));
        }
        split_height = static_cast<int>(*h);
    }
    if (args.IsArgSet("-1x0splitcheckpoint")) {
        const std::string val = args.GetArg("-1x0splitcheckpoint", "");
        const auto sep = val.find(':');
        if (sep == std::string::npos) {
            throw std::runtime_error("Invalid format for -1x0splitcheckpoint=<height>:<hash>.");
        }
        int32_t cp_height{0};
        if (!ParseInt32(val.substr(0, sep), &cp_height) || cp_height <= 0) {
            throw std::runtime_error(strprintf("Invalid height in -1x0splitcheckpoint (%s).", val));
        }
        const std::string hex_hash = val.substr(sep + 1);
        if (!IsHex(hex_hash) || hex_hash.size() != 64) {
            throw std::runtime_error(strprintf("Invalid 64-char hex hash in -1x0splitcheckpoint (%s).", val));
        }
        split_checkpoint = std::make_pair(int{cp_height}, uint256S(hex_hash));
    }
    if (args.IsArgSet("-1x0testnbits")) {
        const std::string val = args.GetArg("-1x0testnbits", "");
        const auto sep = val.find(':');
        if (sep == std::string::npos) {
            throw std::runtime_error("Invalid format for -1x0testnbits=<height>:<hex>.");
        }
        int32_t h{0};
        if (!ParseInt32(val.substr(0, sep), &h) || h <= 0) {
            throw std::runtime_error(strprintf("Invalid height in -1x0testnbits (%s).", val));
        }
        const std::string hex_bits = val.substr(sep + 1);
        if (!IsHex(hex_bits) || hex_bits.size() != 8) {
            throw std::runtime_error(strprintf("Invalid 8-char hex nBits in -1x0testnbits (%s).", val));
        }
        uint32_t nbits = static_cast<uint32_t>(std::stoul(hex_bits, nullptr, 16));
        test_nbits = std::make_pair(int{h}, nbits);
    }
    if (args.IsArgSet("-1x0testauxnbits")) {
        const std::string hex_bits = args.GetArg("-1x0testauxnbits", "");
        if (!IsHex(hex_bits) || hex_bits.size() != 8) {
            throw std::runtime_error(strprintf("Invalid 8-char hex nBits in -1x0testauxnbits (%s).", hex_bits));
        }
        test_aux_nbits = static_cast<uint32_t>(std::stoul(hex_bits, nullptr, 16));
    }
    if (args.IsArgSet("-1x0testscryptnbits")) {
        const std::string hex_bits = args.GetArg("-1x0testscryptnbits", "");
        if (!IsHex(hex_bits) || hex_bits.size() != 8) {
            throw std::runtime_error(strprintf("Invalid 8-char hex nBits in -1x0testscryptnbits (%s).", hex_bits));
        }
        test_scrypt_nbits = static_cast<uint32_t>(std::stoul(hex_bits, nullptr, 16));
    }
    if (args.IsArgSet("-1x0testscryptauxnbits")) {
        const std::string hex_bits = args.GetArg("-1x0testscryptauxnbits", "");
        if (!IsHex(hex_bits) || hex_bits.size() != 8) {
            throw std::runtime_error(strprintf("Invalid 8-char hex nBits in -1x0testscryptauxnbits (%s).", hex_bits));
        }
        test_scrypt_aux_nbits = static_cast<uint32_t>(std::stoul(hex_bits, nullptr, 16));
    }
}

void ReadTestNetArgs(const ArgsManager& args, CChainParams::TestNetOptions& options)
{
    ReadSplitOverrideArgs(args, options.split_height, options.v82612_height, options.split_checkpoint, options.test_nbits, options.test_aux_nbits, options.test_scrypt_nbits, options.test_scrypt_aux_nbits);
}

void ReadRegTestArgs(const ArgsManager& args, CChainParams::RegTestOptions& options)
{
    if (auto value = args.GetBoolArg("-fastprune")) options.fastprune = *value;
    if (auto value = args.GetBoolArg("-easypow")) options.easy_pow = *value;
    ReadSplitOverrideArgs(args, options.split_height, options.v82612_height, options.split_checkpoint, options.test_nbits, options.test_aux_nbits, options.test_scrypt_nbits, options.test_scrypt_aux_nbits);

    for (const std::string& arg : args.GetArgs("-testactivationheight")) {
        const auto found{arg.find('@')};
        if (found == std::string::npos) {
            throw std::runtime_error(strprintf("Invalid format (%s) for -testactivationheight=name@height.", arg));
        }

        const auto value{arg.substr(found + 1)};
        int32_t height;
        if (!ParseInt32(value, &height) || height < 0 || height >= std::numeric_limits<int>::max()) {
            throw std::runtime_error(strprintf("Invalid height value (%s) for -testactivationheight=name@height.", arg));
        }

        const auto deployment_name{arg.substr(0, found)};
        if (const auto buried_deployment = GetBuriedDeployment(deployment_name)) {
            options.activation_heights[*buried_deployment] = height;
        } else {
            throw std::runtime_error(strprintf("Invalid name (%s) for -testactivationheight=name@height.", arg));
        }
    }

    if (!args.IsArgSet("-vbparams")) return;

    for (const std::string& strDeployment : args.GetArgs("-vbparams")) {
        std::vector<std::string> vDeploymentParams = SplitString(strDeployment, ':');
        if (vDeploymentParams.size() < 3 || 4 < vDeploymentParams.size()) {
            throw std::runtime_error("Version bits parameters malformed, expecting deployment:start:end[:min_activation_height]");
        }
        CChainParams::VersionBitsParameters vbparams{};
        if (!ParseInt64(vDeploymentParams[1], &vbparams.start_time)) {
            throw std::runtime_error(strprintf("Invalid nStartTime (%s)", vDeploymentParams[1]));
        }
        if (!ParseInt64(vDeploymentParams[2], &vbparams.timeout)) {
            throw std::runtime_error(strprintf("Invalid nTimeout (%s)", vDeploymentParams[2]));
        }
        if (vDeploymentParams.size() >= 4) {
            if (!ParseInt32(vDeploymentParams[3], &vbparams.min_activation_height)) {
                throw std::runtime_error(strprintf("Invalid min_activation_height (%s)", vDeploymentParams[3]));
            }
        } else {
            vbparams.min_activation_height = 0;
        }
        bool found = false;
        for (int j=0; j < (int)Consensus::MAX_VERSION_BITS_DEPLOYMENTS; ++j) {
            if (vDeploymentParams[0] == VersionBitsDeploymentInfo[j].name) {
                options.version_bits_parameters[Consensus::DeploymentPos(j)] = vbparams;
                found = true;
                LogPrintf("Setting version bits activation parameters for %s to start=%ld, timeout=%ld, min_activation_height=%d\n", vDeploymentParams[0], vbparams.start_time, vbparams.timeout, vbparams.min_activation_height);
                break;
            }
        }
        if (!found) {
            throw std::runtime_error(strprintf("Invalid deployment (%s)", vDeploymentParams[0]));
        }
    }
}

static std::unique_ptr<const CChainParams> globalChainParams;

const CChainParams &Params() {
    assert(globalChainParams);
    return *globalChainParams;
}

std::unique_ptr<const CChainParams> CreateChainParams(const ArgsManager& args, const ChainType chain)
{
    switch (chain) {
    case ChainType::MAIN:
        if (args.IsArgSet("-1x0splitheight") || args.IsArgSet("-1x0v82612height") || args.IsArgSet("-1x0splitcheckpoint") || args.IsArgSet("-1x0testnbits") || args.IsArgSet("-1x0testauxnbits") || args.IsArgSet("-1x0testscryptnbits") || args.IsArgSet("-1x0testscryptauxnbits")) {
            throw std::runtime_error("-1x0splitheight, -1x0splitcheckpoint, and -1x0test*nbits are only allowed on regtest/testnet.");
        }
        return CChainParams::Main();
    case ChainType::TESTNET: {
        auto opts = CChainParams::TestNetOptions{};
        ReadTestNetArgs(args, opts);
        return CChainParams::TestNet(opts);
    }
    case ChainType::SIGNET: {
        auto opts = CChainParams::SigNetOptions{};
        ReadSigNetArgs(args, opts);
        return CChainParams::SigNet(opts);
    }
    case ChainType::REGTEST: {
        auto opts = CChainParams::RegTestOptions{};
        ReadRegTestArgs(args, opts);
        return CChainParams::RegTest(opts);
    }
    }
    assert(false);
}

void SelectParams(const ChainType chain)
{
    SelectBaseParams(chain);
    globalChainParams = CreateChainParams(gArgs, chain);
}
