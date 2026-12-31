// Copyright (c) 2010 Satoshi Nakamoto
// Copyright (c) 2009-2021 The Bitcoin Core developers
// Copyright (c) 2014-2025 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#include <kernel/chainparams.h>

#include <chainparamsseeds.h>
#include <consensus/amount.h>
#include <consensus/merkle.h>
#include <consensus/params.h>
#include <hash.h>
#include <kernel/messagestartchars.h>
#include <logging.h>
#include <primitives/block.h>
#include <primitives/transaction.h>
#include <script/interpreter.h>
#include <script/script.h>
#include <uint256.h>
#include <util/chaintype.h>
#include <util/strencodings.h>
#include <arith_uint256.h>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <type_traits>

static CBlock CreateGenesisBlock(const char* pszTimestamp, const CScript& genesisOutputScript, uint32_t nTime, uint32_t nNonce, uint32_t nBits, int32_t nVersion, const CAmount& genesisReward)
{
    CMutableTransaction txNew;
    txNew.nVersion = 1;
    txNew.vin.resize(1);
    txNew.vout.resize(1);
    txNew.vin[0].scriptSig = CScript() << 486604799 << CScriptNum(4) << std::vector<unsigned char>((const unsigned char*)pszTimestamp, (const unsigned char*)pszTimestamp + strlen(pszTimestamp));
    txNew.vout[0].nValue = genesisReward;
    txNew.vout[0].scriptPubKey = genesisOutputScript;

    CBlock genesis;
    genesis.nTime    = nTime;
    genesis.nBits    = nBits;
    genesis.nNonce   = nNonce;
    genesis.nVersion = nVersion;
    genesis.vtx.push_back(MakeTransactionRef(std::move(txNew)));
    genesis.hashPrevBlock.SetNull();
    genesis.hashMerkleRoot = BlockMerkleRoot(genesis);
    return genesis;
}

/**
 * Build the genesis block. Note that the output of its generation
 * transaction cannot be spent since it did not originally exist in the
 * database.
 *
 * CBlock(hash=000000000019d6, ver=1, hashPrevBlock=00000000000000, hashMerkleRoot=4a5e1e, nTime=1231006505, nBits=1d00ffff, nNonce=2083236893, vtx=1)
 *   CTransaction(hash=4a5e1e, ver=1, vin.size=1, vout.size=1, nLockTime=0)
 *     CTxIn(COutPoint(000000, -1), coinbase 04ffff001d0104455468652054696d65732030332f4a616e2f32303039204368616e63656c6c6f72206f6e206272696e6b206f66207365636f6e64206261696c6f757420666f722062616e6b73)
 *     CTxOut(nValue=50.00000000, scriptPubKey=0x5F1DF16B2B704C8A578D0B)
 *   vMerkleTree: 4a5e1e
 */
static CBlock CreateGenesisBlock(uint32_t nTime, uint32_t nNonce, uint32_t nBits, int32_t nVersion, const CAmount& genesisReward)
{
    const char* pszTimestamp = "Decentralized in an age of centralized conflict and constrained energy.";
    const CScript genesisOutputScript = CScript() << 0x0 << OP_CHECKSIG;
    return CreateGenesisBlock(pszTimestamp, genesisOutputScript, nTime, nNonce, nBits, nVersion, genesisReward);
}

/**
 * Main network on which people trade goods and services.
 */
class CMainParams : public CChainParams {
public:
    CMainParams() {
        m_chain_type = ChainType::MAIN;
        consensus.signet_blocks = false;
        consensus.signet_challenge.clear();
        consensus.nSubsidyHalvingInterval = 8409600 * 5; // Scaled x5 for 30s post-split target
        // BIP16 and Taproot exceptions (script validation rules)
        consensus.script_flag_exceptions.emplace( // BIP16 exception
            uint256S("0x00000000000002dc756eebf4f49723ed8d30cc28a5f108eb94b1ba88ac4f9c22"), SCRIPT_VERIFY_NONE);
        consensus.script_flag_exceptions.emplace( // Taproot exception
            uint256S("0x0000000000000000000f14c35b2d841e986ab5441de8c585d5ffe55ea1e395ad"), SCRIPT_VERIFY_P2SH | SCRIPT_VERIFY_WITNESS);

        // DigiByte-II activates modern script rules from chain start.
        consensus.BIP34Hash = uint256{};
        consensus.BIP34Height = consensus.BIP65Height = consensus.BIP66Height = 1;
        consensus.CSVHeight = 1;
        consensus.SegwitHeight = 0;
        consensus.MinBIP9WarningHeight = 0;
        // Single split + activation constant for DigiByte One (DG1).
        // Governs: SHA-256 + Scrypt AuxPoW activation, Scrypt algo activation,
        // 2-algo 300s per-algo target spacing, per-algo difficulty reset at split,
        // and SIGHASH_FORKID replay protection.
        // Locked mainnet split height for One of None (1x0): DGB2 tip (117,757) + 1.
        static constexpr int MAINNET_DG1_SPLIT_HEIGHT = 117758;
        consensus.nAuxpowChainId = 3425; // 0x0D61 ("DG1"), unused across known AuxPoW chains
        consensus.nAuxpowStartHeight = MAINNET_DG1_SPLIT_HEIGHT;
        consensus.fStrictChainId = true;
        // Shears 2 Lanes + StallGuard (MIT, Shears Mining: https://git.shears.co.uk/Shears-Mining/shears-addins):
        // Active from the 1x0 split height for both SHA-256D and Scrypt (4 lanes x 120s = 30s combined).
        consensus.nLanesHeight = MAINNET_DG1_SPLIT_HEIGHT;
        // PLACEHOLDER: v8.26.12 security hard-fork activation height (~1 hour / ~120 blocks past mainnet tip 118285 at 06:42 CT Dec 31, 2026).
        // Lock final height to ~tip + 120 blocks at release time so all operator nodes can upgrade first.
        static constexpr int MAINNET_V82612_FORK_HEIGHT_PLACEHOLDER = 118410;
        consensus.nV82612ForkHeight = MAINNET_V82612_FORK_HEIGHT_PLACEHOLDER;
        consensus.nSoloFloorBits = 0x1b03fffc;       // SHA-256D solo floor: diff 16,384 (~38-70s on 1-2 TH/s Bitaxe)
        consensus.nAuxFloorBits = 0x1b00ffff;        // SHA-256D aux floor:  diff 65,536 (4x solo; scales with merge pools)
        consensus.nScryptSoloFloorBits = 0x1c3fffc0; // Scrypt solo floor:   diff 4.0 (~93s on 185 MH/s Mini-DOGE, ~28s on 625 MH/s A4)
        consensus.nScryptAuxFloorBits = 0x1c0ffff0;  // Scrypt aux floor:    diff 16.0 (4x solo; scales with LTC merge pools)
        consensus.nLanesHalfLife = 30 * 60;          // 30 min ASERT half-life
        consensus.nSoloClimbHalfLife = 7 * 60 + 30;  // solo lanes climb 4x faster on quick blocks
        consensus.nStallGuardDelay = 60 * 60;        // StallGuard: if no block for 1 hour...
        consensus.nStallGuardStep = 15 * 60;         // ...halve difficulty every 15 minutes down to lane floor
        // Hard pre-split DGB2 checkpoint (height 117,757, locked at launch) for wipe-out protection.
        consensus.nSplitCheckpointHeight = 117757;
        consensus.hashSplitCheckpoint = uint256S("0x000000000000014f4bc9bf3b0265a6567ca0acc2e4ffbb3e918db296c27b3481");

        consensus.powLimit = ArithToUint256(~arith_uint256(0) >> 20);
        consensus.initialTarget[ALGO_ODO] = ArithToUint256(~arith_uint256(0) >> 40); // 256 difficulty
        // Per-algo difficulty reset targets at DG1 split height (first 10 blocks per algo):
        // ~0 >> 40 => compact 0x1c00ffff (diff 256, ~1.1e12 hashes/block):
        // - SHA-256D: >4,000x drop from DGB2 difficulty; minable by small SHA-256 pools or Bitaxes.
        // - Scrypt: sized for initial merged-Scrypt hashrate (~1.2 GH/s => ~15 min/block).
        consensus.initialTarget[ALGO_SHA256D] = ArithToUint256(~arith_uint256(0) >> 40);
        consensus.initialTarget[ALGO_SCRYPT] = ArithToUint256(~arith_uint256(0) >> 40);
        consensus.nPowTargetTimespan = 14 * 24 * 60 * 60; // two weeks
        consensus.nPowTargetSpacing = 60; // 60 seconds
        consensus.fPowAllowMinDifficultyBlocks = false;
        consensus.fEasyPow = false;
        consensus.fPowNoRetargeting = false;
        consensus.fRbfEnabled = false;

        // DigiByte Specific Consensus Code
        consensus.nOdoShapechangeInterval = 10*24*60*60; // 10 days
        consensus.nRuleChangeActivationThreshold = 28224 * 5; // 141120 - 70% of 201600 blocks (scaled x5 for 30s blocks)
        consensus.nMinerConfirmationWindow = 40320 * 5; // 201600 blocks (scaled x5 for 30s blocks)

        // No delayed BIP9 warning window for this chain launch profile.
        consensus.MinBIP9WarningHeight = 0;

        // DigiByte-II launch profile: algo/fork logic enabled from chain start.
        consensus.multiAlgoDiffChangeTarget = 0;
        consensus.alwaysUpdateDiffChangeTarget = 400000; // Block 400,000 MultiShield Hard Fork
        consensus.workComputationChangeTarget = 1430000; // Block 1,430,000 DigiSpeed Hard Fork
        consensus.algoSwapChangeTarget = 0;
        consensus.OdoHeight = 1;
        consensus.ReserveAlgoBitsHeight = 1;

        // DigiByte-specific difficulty adjustment parameters
        consensus.nTargetTimespan = 0.10 * 24 * 60 * 60; // 2.4 hours
        consensus.nTargetSpacing = 60; // 60 seconds
        consensus.nInterval = consensus.nTargetTimespan / consensus.nTargetSpacing;
        consensus.nDiffChangeTarget = 67200; // DigiShield Hard Fork Block BIP34Height 67,200

        // Old 1% monthly DGB Reward before 15 second block change
        consensus.patchBlockRewardDuration = 10080; //10080; - No longer used
        //4 blocks per min, x60 minutes x 24hours x 14 days = 80,160 blocks for 0.5% reduction in DGB reward supply - No longer used
        consensus.patchBlockRewardDuration2 = 80160; //80160;
        consensus.nTargetTimespanRe = 1*60; // 60 Seconds
        consensus.nTargetSpacingRe = 1*60; // 60 seconds
        consensus.nIntervalRe = consensus.nTargetTimespanRe / consensus.nTargetSpacingRe; // 1 block

        consensus.nAveragingInterval = 10; // 10 blocks
        consensus.multiAlgoTargetSpacing = 30*5; // NUM_ALGOS * 30 seconds
        consensus.multiAlgoTargetSpacingV4 = 15*5; // NUM_ALGOS * 15 seconds
        consensus.nAveragingTargetTimespan = consensus.nAveragingInterval * consensus.multiAlgoTargetSpacing; // 10* NUM_ALGOS * 30
        consensus.nAveragingTargetTimespanV4 = consensus.nAveragingInterval * consensus.multiAlgoTargetSpacingV4; // 10 * NUM_ALGOS * 15

        consensus.nMaxAdjustDown = 40; // 40% adjustment down
        consensus.nMaxAdjustUp = 20; // 20% adjustment up
        consensus.nMaxAdjustDownV3 = 16; // 16% adjustment down
        consensus.nMaxAdjustUpV3 = 8; // 8% adjustment up
        consensus.nMaxAdjustDownV4 = 16;
        consensus.nMaxAdjustUpV4 = 8;

        consensus.nMinActualTimespan = consensus.nAveragingTargetTimespan * (100 - consensus.nMaxAdjustUp) / 100;
        consensus.nMaxActualTimespan = consensus.nAveragingTargetTimespan * (100 + consensus.nMaxAdjustDown) / 100;
        consensus.nMinActualTimespanV3 = consensus.nAveragingTargetTimespan * (100 - consensus.nMaxAdjustUpV3) / 100;
        consensus.nMaxActualTimespanV3 = consensus.nAveragingTargetTimespan * (100 + consensus.nMaxAdjustDownV3) / 100;
        consensus.nMinActualTimespanV4 = consensus.nAveragingTargetTimespanV4 * (100 - consensus.nMaxAdjustUpV4) / 100;
        consensus.nMaxActualTimespanV4 = consensus.nAveragingTargetTimespanV4 * (100 + consensus.nMaxAdjustDownV4) / 100;
        // From nAuxpowStartHeight (DG1 split: 30s combined target across 2 active algos SHA-256 + Scrypt):
        // Each algo targets 60s (2 * 30s = 60s). Averaging window scales x5 (10 -> 50 blocks per algo)
        // so the time-based smoothing window stays 3,000s (50 min) per algo.
        consensus.nPostSplitSpeedupFactor = 5;
        consensus.nCoinbaseMaturityPostSplit = 500; // 500 x 30s = 250 min (same real-time maturity as 100 x 150s)
        consensus.nAveragingIntervalAuxpow = consensus.nAveragingInterval * consensus.nPostSplitSpeedupFactor; // 50 blocks/algo
        consensus.multiAlgoTargetSpacingAuxpow = 60; // 60s per algo => 30s combined across SHA-256 + Scrypt
        consensus.nAveragingTargetTimespanAuxpow = consensus.nAveragingIntervalAuxpow * consensus.multiAlgoTargetSpacingAuxpow; // 3000s
        consensus.nMinActualTimespanAuxpow = consensus.nAveragingTargetTimespanAuxpow * (100 - consensus.nMaxAdjustUp) / 100; // 2400s
        consensus.nMaxActualTimespanAuxpow = consensus.nAveragingTargetTimespanAuxpow * (100 + consensus.nMaxAdjustDown) / 100; // 4200s

        consensus.nLocalTargetAdjustment = 4; //target adjustment per algo
        consensus.nLocalDifficultyAdjustment = 4; //local difficulty adjustment
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].bit = 27;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nStartTime = Consensus::BIP9Deployment::NEVER_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].min_activation_height = 0; // No activation delay

        // Deployment of Taproot (BIPs 340-342)
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].bit = 2;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nStartTime = 1736510438; // 10th January 2025
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nTimeout = 1799582438; // 10th January 2027
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].min_activation_height = 0; // No activation delay

        // The best chain should have at least this much work.
        consensus.nMinimumChainWork = uint256S("0x00");

        // New chain bootstrap: do not assume historical validity from another chain history.
        consensus.defaultAssumeValid = uint256{};

        /**
         * The message start string is designed to be unlikely to occur in normal data.
         * The characters are rarely used upper ASCII, not valid as UTF-8, and produce
         * a large 32-bit integer with any alignment.
         */
        pchMessageStart[0] = 0xd1;
        pchMessageStart[1] = 0xa7;
        pchMessageStart[2] = 0x9b;
        pchMessageStart[3] = 0xe1;
        nDefaultPort = 22124;
        nPruneAfterHeight = 100000;
        m_assumed_blockchain_size = 32;
        m_assumed_chain_state_size = 1;

        genesis = CreateGenesisBlock(1774396800, 843784, 0x1e0ffff0, 0x200, 8000);
        consensus.hashGenesisBlock = genesis.GetHash();
        assert(consensus.hashGenesisBlock == uint256S("0x0000020cd465d0fe0fe7eba5993b1cadfc059fb33d0dac696ca68d6d846bfee5"));
        assert(genesis.hashMerkleRoot == uint256S("0xd7885a1114aa804f13aff5a65f7fc0eb03eeaeed13fe172bf499ecedc7a2dcc1"));

        // One of None (1x0) mainnet DNS seed.
        vSeeds.clear();
        vSeeds.emplace_back("pool.shed-p00l.com");

        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1,75); // One of None (1x0): P2PKH addresses start with X
        base58Prefixes[SCRIPT_ADDRESS_OLD] = std::vector<unsigned char>(1,5);
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1,70); // One of None (1x0): P2SH addresses start with V (avoids Miningcore byte-80 quirk)
        base58Prefixes[SECRET_KEY] =     std::vector<unsigned char>(1,203); // One of None (1x0): WIF starts with 7 (uncompressed) / X (compressed). Legacy DGB2 WIFs (128) still decode, see DecodeSecret
        base58Prefixes[SECRET_KEY_OLD] = std::vector<unsigned char>(1,158);
        base58Prefixes[EXT_PUBLIC_KEY] = {0x04, 0x88, 0xB2, 0x1E};
        base58Prefixes[EXT_SECRET_KEY] = {0x04, 0x88, 0xAD, 0xE4};

        bech32_hrp = "1x0";

        // 1x0-specific fixed seed fallback.
        vFixedSeeds = std::vector<uint8_t>(std::begin(chainparams_seed_main), std::end(chainparams_seed_main));

        fDefaultConsistencyChecks = false;
        m_is_mockable_chain = false;

        checkpointData = {
            {
                {0, consensus.hashGenesisBlock},
                {10000, uint256S("0x00000000000003bd2bf2a14d826fc8a85cef0dbabc6a1473e6f16238552b6443")},
                {50000, uint256S("0x00000000000003c6ffd8d647c02ec5e41ece36327025ed0836c0c3e26e90e959")},
                {100000, uint256S("0x000000000000043dbaec26f35b726dbe9671a9c206877ac7a461f89f89dce9d5")},
                {117000, uint256S("0x0000000000000bc72f40a3868158877adfa46a94b421353cbb64b92f012f11af")},
                {117757, uint256S("0x000000000000014f4bc9bf3b0265a6567ca0acc2e4ffbb3e918db296c27b3481")},
            }
        };

        m_assumeutxo_data = {
            {
                .height = 21'700'000,
                .hash_serialized = AssumeutxoHash{uint256S("0x0000000000000000000000000000000000000000000000000000000000000000")}, // TODO: Calculate actual UTXO set hash
                .nChainTx = 0, // TODO: Calculate actual total transaction count
                .blockhash = uint256S("0x457f6864b52e5076a433afe3c28e3ae0bbeeaba9036a782ddb691242326fcb80")
            },
        };

        chainTxData = ChainTxData{
            .nTime    = 0,
            .nTxCount = 0,
            .dTxRate  = 0,
        };
    }
};

/**
 * Testnet (v3): public test network which is reset from time to time.
 */
class CTestNetParams : public CChainParams {
public:
    explicit CTestNetParams(const TestNetOptions& opts) {
        m_chain_type = ChainType::TESTNET;
        consensus.signet_blocks = false;
        consensus.signet_challenge.clear();
        consensus.nSubsidyHalvingInterval = 300;
        consensus.script_flag_exceptions.emplace( // BIP16 exception
            uint256S("0x00000000dd30457c001f4095d208cc1296b0eed002427aa599874af7a432b105"), SCRIPT_VERIFY_NONE);
        consensus.BIP34Height = 500; // BIP34 activated on testnet (Used in functional tests)
        consensus.BIP34Hash = uint256S("0x0");
        consensus.BIP65Height = 1351; // BIP65 activated on testnet (Used in functional tests)
        consensus.BIP66Height = 1251; // BIP66 activated on testnet (Used in functional tests)
        consensus.CSVHeight = 1; // CSV activated on testnet (Used in rpc activation tests)
        consensus.SegwitHeight = 0; // SEGWIT is always activated on testnet unless overridden
        consensus.MinBIP9WarningHeight = 0;
        consensus.nAuxpowChainId = 3425;
        consensus.nAuxpowStartHeight = opts.split_height.value_or(20);
        consensus.fStrictChainId = true;
        if (opts.split_checkpoint) {
            consensus.nSplitCheckpointHeight = opts.split_checkpoint->first;
            consensus.hashSplitCheckpoint = opts.split_checkpoint->second;
        }
        if (opts.test_nbits) {
            consensus.nTestNBitsHeight = opts.test_nbits->first;
            consensus.nTestNBits = opts.test_nbits->second;
        }
        if (opts.test_aux_nbits) {
            consensus.nTestAuxNBits = *opts.test_aux_nbits;
        }
        if (opts.test_scrypt_nbits) {
            consensus.nTestScryptNBits = *opts.test_scrypt_nbits;
        }
        if (opts.test_scrypt_aux_nbits) {
            consensus.nTestScryptAuxNBits = *opts.test_scrypt_aux_nbits;
        }
        consensus.nLanesHeight = consensus.nAuxpowStartHeight;
        consensus.nV82612ForkHeight = opts.v82612_height.value_or(consensus.nLanesHeight + 40);
        consensus.nLanesHalfLife = 5 * 60;
        consensus.nSoloClimbHalfLife = 75;
        consensus.nStallGuardDelay = 60 * 60;
        consensus.nStallGuardStep = 15 * 60;
        consensus.powLimit = ArithToUint256(~arith_uint256(0) >> 20);
        consensus.initialTarget[ALGO_ODO] = ArithToUint256(~arith_uint256(0) >> 36); // 16 difficulty
        consensus.initialTarget[ALGO_SHA256D] = consensus.powLimit;
        consensus.initialTarget[ALGO_SCRYPT] = consensus.powLimit;
        consensus.nPowTargetTimespan = 14 * 24 * 60 * 60; // two weeks
        consensus.nPowTargetSpacing = 60;
        consensus.fPowAllowMinDifficultyBlocks = true;
        consensus.fEasyPow = false;
        consensus.fPowNoRetargeting = true;
        consensus.nRuleChangeActivationThreshold = 4032 * 5; // 20160 - 70% of 28800 (scaled x5 for 30s blocks)
        consensus.nMinerConfirmationWindow = 5760 * 5; // 28800 blocks (scaled x5 for 30s blocks)
        consensus.fRbfEnabled = false;
        
        // DigiByte Specific Consensus Code from v8.22.2
        consensus.nTargetTimespan =  0.10 * 24 * 60 * 60; // 2.4 hours
        consensus.nTargetSpacing = 60; // 60 seconds
        consensus.nInterval = consensus.nTargetTimespan / consensus.nTargetSpacing;
        consensus.nDiffChangeTarget = 67; // DigiShield Hard Fork Block BIP34Height 67,200
        consensus.patchBlockRewardDuration = 10; // Old 1% monthly DGB Reward
        consensus.patchBlockRewardDuration2 = 80; // 4 blocks per min
        consensus.nTargetTimespanRe = 1*60; // 60 Seconds
        consensus.nTargetSpacingRe = 1*60; // 60 seconds
        consensus.nIntervalRe = consensus.nTargetTimespanRe / consensus.nTargetSpacingRe; // 1 block
        consensus.nAveragingInterval = 10; // 10 blocks
        consensus.multiAlgoTargetSpacing = 30*5; // NUM_ALGOS * 30 seconds
        consensus.multiAlgoTargetSpacingV4 = 15*5; // NUM_ALGOS * 15 seconds
        consensus.nAveragingTargetTimespan = consensus.nAveragingInterval * consensus.multiAlgoTargetSpacing;
        consensus.nAveragingTargetTimespanV4 = consensus.nAveragingInterval * consensus.multiAlgoTargetSpacingV4;
        consensus.nMaxAdjustDown = 40; // 40% adjustment down
        consensus.nMaxAdjustUp = 20; // 20% adjustment up
        consensus.nMaxAdjustDownV3 = 16; // 16% adjustment down
        consensus.nMaxAdjustUpV3 = 8; // 8% adjustment up
        consensus.nMaxAdjustDownV4 = 16;
        consensus.nMaxAdjustUpV4 = 8;
        consensus.nMinActualTimespan = consensus.nAveragingTargetTimespan * (100 - consensus.nMaxAdjustUp) / 100;
        consensus.nMaxActualTimespan = consensus.nAveragingTargetTimespan * (100 + consensus.nMaxAdjustDown) / 100;
        consensus.nMinActualTimespanV3 = consensus.nAveragingTargetTimespan * (100 - consensus.nMaxAdjustUpV3) / 100;
        consensus.nMaxActualTimespanV3 = consensus.nAveragingTargetTimespan * (100 + consensus.nMaxAdjustUpV3) / 100;
        consensus.nMinActualTimespanV4 = consensus.nAveragingTargetTimespanV4 * (100 - consensus.nMaxAdjustUpV4) / 100;
        consensus.nMaxActualTimespanV4 = consensus.nAveragingTargetTimespanV4 * (100 + consensus.nMaxAdjustUpV4) / 100;
        // From nAuxpowStartHeight (DG1 split: 30s combined target across 2 active algos SHA-256 + Scrypt):
        // Each algo targets 60s (2 * 30s = 60s). Averaging window scales x5 (10 -> 50 blocks per algo)
        // so the time-based smoothing window stays 3,000s (50 min) per algo.
        consensus.nPostSplitSpeedupFactor = 5;
        consensus.nCoinbaseMaturityPostSplit = 500; // 500 x 30s = 250 min (same real-time maturity as 100 x 150s)
        consensus.nAveragingIntervalAuxpow = consensus.nAveragingInterval * consensus.nPostSplitSpeedupFactor; // 50 blocks/algo
        consensus.multiAlgoTargetSpacingAuxpow = 60; // 60s per algo => 30s combined across SHA-256 + Scrypt
        consensus.nAveragingTargetTimespanAuxpow = consensus.nAveragingIntervalAuxpow * consensus.multiAlgoTargetSpacingAuxpow; // 3000s
        consensus.nMinActualTimespanAuxpow = consensus.nAveragingTargetTimespanAuxpow * (100 - consensus.nMaxAdjustUp) / 100; // 2400s
        consensus.nMaxActualTimespanAuxpow = consensus.nAveragingTargetTimespanAuxpow * (100 + consensus.nMaxAdjustDown) / 100; // 4200s
        consensus.nLocalTargetAdjustment = 4; // target adjustment per algo
        consensus.nLocalDifficultyAdjustment = 4; // difficulty adjustment per algo

        // DigiByte Hard Fork Block Heights for testnet
        consensus.multiAlgoDiffChangeTarget = 0; // Match DGB2 mainnet launch profile
        consensus.alwaysUpdateDiffChangeTarget = 400; // Block 400,000 MultiShield Hard Fork
        consensus.workComputationChangeTarget = 1430; // Block 1,430,000 DigiSpeed Hard Fork
        consensus.algoSwapChangeTarget = 20000; // Block 9,000,000 Odo PoW Hard Fork
        consensus.OdoHeight = 600;
        consensus.ReserveAlgoBitsHeight = 0;
        consensus.nOdoShapechangeInterval = 1*24*60*60; // 1 day
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].bit = 27;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nStartTime = Consensus::BIP9Deployment::NEVER_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].min_activation_height = 0; // No activation delay

        // Deployment of Taproot (BIPs 340-342)
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].bit = 2;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nStartTime = 1718921304; // 20th June 2024 Testnet
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nTimeout = 1750457304; // 20th June 2025 Testnet
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].min_activation_height = 0; // No activation delay

        consensus.nMinimumChainWork = uint256S("0x00");
        consensus.defaultAssumeValid = uint256S("0x00"); //1079274

        pchMessageStart[0] = 0xd1;
        pchMessageStart[1] = 0xb8;
        pchMessageStart[2] = 0xac;
        pchMessageStart[3] = 0xf2;
        nDefaultPort = 22126;
        nPruneAfterHeight = 1000;
        m_assumed_blockchain_size = 40;
        m_assumed_chain_state_size = 2;

        genesis = CreateGenesisBlock(1516939474, 1058503, 0x1e0ffff0, 0x200, 8000);
        consensus.hashGenesisBlock = genesis.GetHash();
        assert(consensus.hashGenesisBlock == uint256S("0x00000930533888d111f2606c926d33e4e5d385c7aa8debdf2013a19d35b2a0aa"));
        assert(genesis.hashMerkleRoot == uint256S("0xd7885a1114aa804f13aff5a65f7fc0eb03eeaeed13fe172bf499ecedc7a2dcc1"));

        vFixedSeeds.clear();
        vSeeds.clear();

        // DigiByte-II TESTNET DNS Seed Servers:
        // TBD: add DG1 testnet DNS seeds when ready
        vSeeds.clear();

        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1,65); // One of None (1x0) test networks: P2PKH addresses start with T
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1,73); // One of None (1x0) test networks: P2SH addresses start with W
        base58Prefixes[SECRET_KEY] =     std::vector<unsigned char>(1,239); // One of None (1x0) test networks: WIF starts with 9 / c. Legacy DGB2 test WIFs (254) still decode
        base58Prefixes[EXT_PUBLIC_KEY] = {0x04, 0x35, 0x87, 0xCF};
        base58Prefixes[EXT_SECRET_KEY] = {0x04, 0x35, 0x83, 0x94};

        bech32_hrp = "t1x0";

        // Do not bootstrap testnet from baked-in fixed seed snapshots.
        vFixedSeeds.clear();

        fDefaultConsistencyChecks = false;
        m_is_mockable_chain = false;

        checkpointData = {
            {
                {   546, uint256S("0x08fa50178f4b4f9fe1bbaed3b0a2ee58d1c51cc8185f70c8089e4b95763d9cdb")},
            }
        };

        m_assumeutxo_data = {
            // TODO to be specified in a future patch.
        };

        chainTxData = ChainTxData{
            // DigiByte testnet: Estimated data
            .nTime    = 1700000000,  // Approximate November 2023
            .nTxCount = 1000000,     // Approximate testnet transactions
            .dTxRate  = 0.01,        // Lower rate for testnet
        };
    }
};

/**
 * Signet: test network with an additional consensus parameter (see BIP325).
 */
class SigNetParams : public CChainParams {
public:
    explicit SigNetParams(const SigNetOptions& options)
    {
        std::vector<uint8_t> bin;
        vSeeds.clear();

        if (!options.challenge) {
            bin = ParseHex("512103ad5e0edad18cb1f0fc0d28a3d4f1f3e445640337489abb10404f2d1e086be430210359ef5021964fe22d6f8e05b2463c9540ce96883fe3b278760f048f5189f2e6c452ae");
            vSeeds.clear();

            consensus.nMinimumChainWork = uint256S("0x000000000000000000000000000000000000000000000000000001ad46be4862");
            consensus.defaultAssumeValid = uint256S("0x0000013d778ba3f914530f11f6b69869c9fab54acff85acd7b8201d111f19b7f"); // 150000
            m_assumed_blockchain_size = 1;
            m_assumed_chain_state_size = 0;
            chainTxData = ChainTxData{
                // Data from RPC: getchaintxstats 4096 0000013d778ba3f914530f11f6b69869c9fab54acff85acd7b8201d111f19b7f
                .nTime    = 1688366339,
                .nTxCount = 2262750,
                .dTxRate  = 0.003414084572046456,
            };
        } else {
            bin = *options.challenge;
            consensus.nMinimumChainWork = uint256{};
            consensus.defaultAssumeValid = uint256{};
            m_assumed_blockchain_size = 0;
            m_assumed_chain_state_size = 0;
            chainTxData = ChainTxData{
                0,
                0,
                0,
            };
            LogPrintf("Signet with challenge %s\n", HexStr(bin));
        }

        if (options.seeds) {
            vSeeds = *options.seeds;
        }

        m_chain_type = ChainType::SIGNET;
        consensus.signet_blocks = true;
        consensus.signet_challenge.assign(bin.begin(), bin.end());
        consensus.nSubsidyHalvingInterval = 300; // DigiByte halving interval for signet (same as testnet)
        consensus.BIP34Height = 1;
        consensus.BIP34Hash = uint256{};
        consensus.BIP65Height = 1;
        consensus.BIP66Height = 1;
        consensus.CSVHeight = 1;
        consensus.SegwitHeight = 1;
        consensus.nPowTargetTimespan = 14 * 24 * 60 * 60; // two weeks
        consensus.nPowTargetSpacing = 60; // 60 seconds
        consensus.fPowAllowMinDifficultyBlocks = true; // DigiByte allows min difficulty blocks
        consensus.fEasyPow = false; // DigiByte setting
        consensus.fPowNoRetargeting = false;
        consensus.fRbfEnabled = false; // DigiByte RBF disabled
        
        // DigiByte Specific Consensus Code for signet (same as testnet)
        consensus.nOdoShapechangeInterval = 1*24*60*60; // 1 day
        consensus.nTargetTimespan =  0.10 * 24 * 60 * 60; // 2.4 hours
        consensus.nTargetSpacing = 60; // 60 seconds
        consensus.nInterval = consensus.nTargetTimespan / consensus.nTargetSpacing;
        consensus.nDiffChangeTarget = 67; // DigiShield Hard Fork Block
        consensus.patchBlockRewardDuration = 10; 
        consensus.patchBlockRewardDuration2 = 80;
        consensus.nTargetTimespanRe = 1*60; // 60 Seconds
        consensus.nTargetSpacingRe = 1*60; // 60 seconds
        consensus.nIntervalRe = consensus.nTargetTimespanRe / consensus.nTargetSpacingRe; // 1 block
        consensus.nAveragingInterval = 10; // 10 blocks
        consensus.multiAlgoTargetSpacing = 30*5; // NUM_ALGOS * 30 seconds
        consensus.multiAlgoTargetSpacingV4 = 15*5; // NUM_ALGOS * 15 seconds
        consensus.nAveragingTargetTimespan = consensus.nAveragingInterval * consensus.multiAlgoTargetSpacing;
        consensus.nAveragingTargetTimespanV4 = consensus.nAveragingInterval * consensus.multiAlgoTargetSpacingV4;
        consensus.nMaxAdjustDown = 40; // 40% adjustment down
        consensus.nMaxAdjustUp = 20; // 20% adjustment up
        consensus.nMaxAdjustDownV3 = 16; // 16% adjustment down
        consensus.nMaxAdjustUpV3 = 8; // 8% adjustment up
        consensus.nMaxAdjustDownV4 = 16;
        consensus.nMaxAdjustUpV4 = 8;
        consensus.nMinActualTimespan = consensus.nAveragingTargetTimespan * (100 - consensus.nMaxAdjustUp) / 100;
        consensus.nMaxActualTimespan = consensus.nAveragingTargetTimespan * (100 + consensus.nMaxAdjustDown) / 100;
        consensus.nMinActualTimespanV3 = consensus.nAveragingTargetTimespan * (100 - consensus.nMaxAdjustUpV3) / 100;
        consensus.nMaxActualTimespanV3 = consensus.nAveragingTargetTimespan * (100 + consensus.nMaxAdjustUpV3) / 100;
        consensus.nMinActualTimespanV4 = consensus.nAveragingTargetTimespanV4 * (100 - consensus.nMaxAdjustUpV4) / 100;
        consensus.nMaxActualTimespanV4 = consensus.nAveragingTargetTimespanV4 * (100 + consensus.nMaxAdjustUpV4) / 100;
        // From nAuxpowStartHeight (DG1 split: 30s combined target across 2 active algos SHA-256 + Scrypt):
        // Each algo targets 60s (2 * 30s = 60s). Averaging window scales x5 (10 -> 50 blocks per algo)
        // so the time-based smoothing window stays 3,000s (50 min) per algo.
        consensus.nPostSplitSpeedupFactor = 5;
        consensus.nCoinbaseMaturityPostSplit = 500; // 500 x 30s = 250 min (same real-time maturity as 100 x 150s)
        consensus.nAveragingIntervalAuxpow = consensus.nAveragingInterval * consensus.nPostSplitSpeedupFactor; // 50 blocks/algo
        consensus.multiAlgoTargetSpacingAuxpow = 60; // 60s per algo => 30s combined across SHA-256 + Scrypt
        consensus.nAveragingTargetTimespanAuxpow = consensus.nAveragingIntervalAuxpow * consensus.multiAlgoTargetSpacingAuxpow; // 3000s
        consensus.nMinActualTimespanAuxpow = consensus.nAveragingTargetTimespanAuxpow * (100 - consensus.nMaxAdjustUp) / 100; // 2400s
        consensus.nMaxActualTimespanAuxpow = consensus.nAveragingTargetTimespanAuxpow * (100 + consensus.nMaxAdjustDown) / 100; // 4200s
        consensus.nLocalTargetAdjustment = 4; // target adjustment per algo
        consensus.nLocalDifficultyAdjustment = 4; // difficulty adjustment per algo
        
        // DigiByte Hard Fork Block Heights for signet (same as testnet)
        consensus.multiAlgoDiffChangeTarget = 0; // Match DGB2 mainnet launch profile
        consensus.alwaysUpdateDiffChangeTarget = 400; // Block 400 MultiShield Hard Fork
        consensus.workComputationChangeTarget = 1430; // Block 1,430 DigiSpeed Hard Fork
        consensus.algoSwapChangeTarget = 20000; // Block 20,000 Odo PoW Hard Fork
        consensus.OdoHeight = 600;
        consensus.ReserveAlgoBitsHeight = 0;
        consensus.initialTarget[ALGO_ODO] = ArithToUint256(~arith_uint256(0) >> 36); // 16 difficulty
        
        consensus.nRuleChangeActivationThreshold = 1815; // 90% of 2016
        consensus.nMinerConfirmationWindow = 2016; // nPowTargetTimespan / nPowTargetSpacing
        consensus.MinBIP9WarningHeight = 0;
        consensus.powLimit = uint256S("00000377ae000000000000000000000000000000000000000000000000000000");
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].bit = 27;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nStartTime = Consensus::BIP9Deployment::NEVER_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].min_activation_height = 0; // No activation delay

        // Activation of Taproot (BIPs 340-342)
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].bit = 2;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nStartTime = Consensus::BIP9Deployment::ALWAYS_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].min_activation_height = 0; // No activation delay

        // message start is defined as the first 4 bytes of the sha256d of the block script
        HashWriter h{};
        h << consensus.signet_challenge;
        uint256 hash = h.GetHash();
        std::copy_n(hash.begin(), 4, pchMessageStart.begin());

        consensus.nAuxpowChainId = 3425;
        consensus.nAuxpowStartHeight = 20;
        nDefaultPort = 32124;
        nPruneAfterHeight = 1000;

        genesis = CreateGenesisBlock(1598918400, 853438, 0x1e0377ae, 0x200, 8000);
        consensus.hashGenesisBlock = genesis.GetHash();
        assert(consensus.hashGenesisBlock == uint256S("0x00000079b3a92699f1e75d43dbbfe95035ca9a082162c704ec1ab8b86bb0dbc2"));
        assert(genesis.hashMerkleRoot == uint256S("0xd7885a1114aa804f13aff5a65f7fc0eb03eeaeed13fe172bf499ecedc7a2dcc1"));

        vFixedSeeds.clear();

        m_assumeutxo_data = {
            {
                .height = 160'000,
                .hash_serialized = AssumeutxoHash{uint256S("0xfe0a44309b74d6b5883d246cb419c6221bcccf0b308c9b59b7d70783dbdf928a")},
                .nChainTx = 2289496,
                .blockhash = uint256S("0x0000003ca3c99aff040f2563c2ad8f8ec88bd0fd6b8f0895cfaf1ef90353a62c")
            }
        };

        // DigiByte: Use same prefixes as testnet for signet
        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1,65); // One of None (1x0) test networks: P2PKH addresses start with T
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1,73); // One of None (1x0) test networks: P2SH addresses start with W
        base58Prefixes[SECRET_KEY] =     std::vector<unsigned char>(1,239); // One of None (1x0) test networks: WIF starts with 9 / c. Legacy DGB2 test WIFs (254) still decode
        base58Prefixes[EXT_PUBLIC_KEY] = {0x04, 0x35, 0x87, 0xCF};
        base58Prefixes[EXT_SECRET_KEY] = {0x04, 0x35, 0x83, 0x94};

        bech32_hrp = "t1x0";

        fDefaultConsistencyChecks = false;
        m_is_mockable_chain = false;
    }
};

/**
 * Regression test: intended for private networks only. Has minimal difficulty to ensure that
 * blocks can be found instantly.
 */
class CRegTestParams : public CChainParams
{
public:
    explicit CRegTestParams(const RegTestOptions& opts)
    {
        m_chain_type = ChainType::REGTEST;
        consensus.signet_blocks = false;
        consensus.signet_challenge.clear();
        consensus.nSubsidyHalvingInterval = 300; // DigiByte halving interval for regtest
        consensus.BIP34Height = 1; // Always active unless overridden
        consensus.BIP34Hash = uint256();
        consensus.BIP65Height = 1;  // Always active unless overridden
        consensus.BIP66Height = 1;  // Always active unless overridden
        consensus.CSVHeight = 1;    // Always active unless overridden
        consensus.SegwitHeight = 0; // Always active unless overridden
        consensus.ReserveAlgoBitsHeight = 0; // DigiByte ReserveAlgoBits
        consensus.OdoHeight = 600; // DigiByte Odocrypt height
        consensus.MinBIP9WarningHeight = 0;
        consensus.nAuxpowChainId = 3425;
        consensus.nAuxpowStartHeight = opts.split_height.value_or(20);
        consensus.fStrictChainId = true;
        if (opts.split_checkpoint) {
            consensus.nSplitCheckpointHeight = opts.split_checkpoint->first;
            consensus.hashSplitCheckpoint = opts.split_checkpoint->second;
        }
        if (opts.test_nbits) {
            consensus.nTestNBitsHeight = opts.test_nbits->first;
            consensus.nTestNBits = opts.test_nbits->second;
        }
        if (opts.test_aux_nbits) {
            consensus.nTestAuxNBits = *opts.test_aux_nbits;
        }
        if (opts.test_scrypt_nbits) {
            consensus.nTestScryptNBits = *opts.test_scrypt_nbits;
        }
        if (opts.test_scrypt_aux_nbits) {
            consensus.nTestScryptAuxNBits = *opts.test_scrypt_aux_nbits;
        }
        consensus.nLanesHeight = consensus.nAuxpowStartHeight;
        consensus.nV82612ForkHeight = opts.v82612_height.value_or(consensus.nLanesHeight + 40);
        consensus.nLanesHalfLife = 5 * 60;     // 5 min half-life in regtest so ASERT adjustments are visible in live tests
        consensus.nSoloClimbHalfLife = 75;     // 4x faster solo climb
        consensus.nStallGuardDelay = 60 * 60;
        consensus.nStallGuardStep = 15 * 60;
        consensus.powLimit = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        // Set initial targets for all algorithms (easy difficulty for regtest)
        consensus.initialTarget[ALGO_SHA256D] = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.initialTarget[ALGO_SCRYPT] = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.initialTarget[ALGO_GROESTL] = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.initialTarget[ALGO_SKEIN] = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.initialTarget[ALGO_QUBIT] = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.initialTarget[ALGO_ODO] = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"); // Odocrypt initial target
        consensus.nPowTargetTimespan = 14 * 24 * 60 * 60; // two weeks
        consensus.nPowTargetSpacing = 60; // 60 seconds
        consensus.fPowAllowMinDifficultyBlocks = true;
        consensus.fEasyPow = opts.easy_pow.value_or(true); // DigiByte setting - allow easy pow for regtest
        consensus.fPowNoRetargeting = true; // No retargeting in regtest for faster mining
        consensus.fRbfEnabled = false; // DigiByte RBF disabled
        
        // DigiByte Specific Consensus Code
        consensus.nOdoShapechangeInterval = 10*24*60*60; // 10 days
        consensus.nTargetTimespan = 0.10 * 48 * 60 * 60; // 4.8 hours
        consensus.nTargetSpacing = 60; // 60 seconds
        consensus.nInterval = consensus.nTargetTimespan / consensus.nTargetSpacing;
        consensus.nDiffChangeTarget = 334; // DigiShield Hard Fork Block
        consensus.patchBlockRewardDuration = 10; // DigiByte reward duration
        consensus.patchBlockRewardDuration2 = 80; // DigiByte reward duration 2
        consensus.nTargetTimespanRe = 1*60; // 60 Seconds
        consensus.nTargetSpacingRe = 1*60; // 60 seconds
        consensus.nIntervalRe = consensus.nTargetTimespanRe / consensus.nTargetSpacingRe; // 1 block
        consensus.nAveragingInterval = 10; // 10 blocks
        consensus.multiAlgoTargetSpacing = 30*5; // NUM_ALGOS * 30 seconds
        consensus.multiAlgoTargetSpacingV4 = 15*5; // NUM_ALGOS * 15 seconds
        consensus.nAveragingTargetTimespan = consensus.nAveragingInterval * consensus.multiAlgoTargetSpacing; // 10* NUM_ALGOS * 30
        consensus.nAveragingTargetTimespanV4 = consensus.nAveragingInterval * consensus.multiAlgoTargetSpacingV4; // 10 * NUM_ALGOS * 15
        consensus.nMaxAdjustDown = 40; // 40% adjustment down
        consensus.nMaxAdjustUp = 20; // 20% adjustment up
        consensus.nMaxAdjustDownV3 = 16; // 16% adjustment down
        consensus.nMaxAdjustUpV3 = 8; // 8% adjustment up
        consensus.nMaxAdjustDownV4 = 16;
        consensus.nMaxAdjustUpV4 = 8;
        consensus.nMinActualTimespan = consensus.nAveragingTargetTimespan * (100 - consensus.nMaxAdjustUp) / 100;
        consensus.nMaxActualTimespan = consensus.nAveragingTargetTimespan * (100 + consensus.nMaxAdjustDown) / 100;
        consensus.nMinActualTimespanV3 = consensus.nAveragingTargetTimespan * (100 - consensus.nMaxAdjustUpV3) / 100;
        consensus.nMaxActualTimespanV3 = consensus.nAveragingTargetTimespan * (100 + consensus.nMaxAdjustUpV3) / 100;
        consensus.nMinActualTimespanV4 = consensus.nAveragingTargetTimespanV4 * (100 - consensus.nMaxAdjustUpV4) / 100;
        consensus.nMaxActualTimespanV4 = consensus.nAveragingTargetTimespanV4 * (100 + consensus.nMaxAdjustUpV4) / 100;
        // From nAuxpowStartHeight (DG1 split: 30s combined target across 2 active algos SHA-256 + Scrypt):
        // Each algo targets 60s (2 * 30s = 60s). Averaging window scales x5 (10 -> 50 blocks per algo)
        // so the time-based smoothing window stays 3,000s (50 min) per algo.
        consensus.nPostSplitSpeedupFactor = 5;
        consensus.nCoinbaseMaturityPostSplit = 500; // 500 x 30s = 250 min (same real-time maturity as 100 x 150s)
        consensus.nAveragingIntervalAuxpow = consensus.nAveragingInterval * consensus.nPostSplitSpeedupFactor; // 50 blocks/algo
        consensus.multiAlgoTargetSpacingAuxpow = 60; // 60s per algo => 30s combined across SHA-256 + Scrypt
        consensus.nAveragingTargetTimespanAuxpow = consensus.nAveragingIntervalAuxpow * consensus.multiAlgoTargetSpacingAuxpow; // 3000s
        consensus.nMinActualTimespanAuxpow = consensus.nAveragingTargetTimespanAuxpow * (100 - consensus.nMaxAdjustUp) / 100; // 2400s
        consensus.nMaxActualTimespanAuxpow = consensus.nAveragingTargetTimespanAuxpow * (100 + consensus.nMaxAdjustDown) / 100; // 4200s
        consensus.nLocalTargetAdjustment = 4; // target adjustment per algo
        consensus.nLocalDifficultyAdjustment = 4; // difficulty adjustment per algo
        
        // DigiByte Hard Fork Block Heights for regtest
        consensus.multiAlgoDiffChangeTarget = 100; // Block 100 MultiAlgo Hard Fork
        consensus.alwaysUpdateDiffChangeTarget = 200; // Block 200 MultiShield Hard Fork
        consensus.workComputationChangeTarget = 400; // Block 400 DigiSpeed Hard Fork
        consensus.algoSwapChangeTarget = 600; // Block 600 Odo PoW Hard Fork
        consensus.nRuleChangeActivationThreshold = 108 * 5; // 540 - 75% of 720 (scaled x5 for 30s blocks)
        consensus.nMinerConfirmationWindow = 144 * 5; // 720 blocks (scaled x5 for 30s blocks)

        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].bit = 27;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nStartTime = 0;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].min_activation_height = 0; // No activation delay

        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].bit = 2;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nStartTime = Consensus::BIP9Deployment::ALWAYS_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].min_activation_height = 0; // No activation delay

        consensus.nMinimumChainWork = uint256{};
        consensus.defaultAssumeValid = uint256{};

        pchMessageStart[0] = 0xd1;
        pchMessageStart[1] = 0xc9;
        pchMessageStart[2] = 0xbd;
        pchMessageStart[3] = 0xe5;
        nDefaultPort = 28124;
        nPruneAfterHeight = opts.fastprune ? 100 : 1000;
        m_assumed_blockchain_size = 0;
        m_assumed_chain_state_size = 0;

        for (const auto& [dep, height] : opts.activation_heights) {
            switch (dep) {
            case Consensus::BuriedDeployment::DEPLOYMENT_SEGWIT:
                consensus.SegwitHeight = int{height};
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_HEIGHTINCB:
                consensus.BIP34Height = int{height};
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_DERSIG:
                consensus.BIP66Height = int{height};
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_CLTV:
                consensus.BIP65Height = int{height};
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_CSV:
                consensus.CSVHeight = int{height};
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_NVERSIONBIPS:
                // Handle NVERSIONBIPS deployment
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_RESERVEALGO:
                // Handle ReserveAlgo deployment
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_ODO:
                // Handle Odo deployment
                break;
            }
        }

        for (const auto& [deployment_pos, version_bits_params] : opts.version_bits_parameters) {
            consensus.vDeployments[deployment_pos].nStartTime = version_bits_params.start_time;
            consensus.vDeployments[deployment_pos].nTimeout = version_bits_params.timeout;
            consensus.vDeployments[deployment_pos].min_activation_height = version_bits_params.min_activation_height;
        }

        genesis = CreateGenesisBlock(1519460922, 1, 0x207fffff, 0x200, 8000);
        consensus.hashGenesisBlock = genesis.GetHash();
        assert(consensus.hashGenesisBlock == uint256S("0x2c644d4e85352f766c797dc56d22ea4f6e1cb2ccec2c42ddf29c0430e95edbbc"));
        assert(genesis.hashMerkleRoot == uint256S("0xd7885a1114aa804f13aff5a65f7fc0eb03eeaeed13fe172bf499ecedc7a2dcc1"));

        vFixedSeeds.clear(); //!< Regtest mode doesn't have any fixed seeds.
        vSeeds.clear();
        vSeeds.emplace_back("dummySeed.invalid.");

        fDefaultConsistencyChecks = true;
        m_is_mockable_chain = true;

        checkpointData = {
            {
                {0, consensus.hashGenesisBlock},
            }
        };

        m_assumeutxo_data = {
            {
                // DigiByte regtest values at height 110
                .height = 110,
                .hash_serialized = AssumeutxoHash{uint256S("0x2da005f8e675e4c37ea7d7266d11d2d9c2485c095fff21692ef299fbba42f87c")}, // TODO: Generate actual UTXO hash
                .nChainTx = 111,
                .blockhash = uint256S("0x56b2d1cd24ac6d9c74d3f06867eb2d1b1ca1d455f635dac3e1a450da96ed6374")
            },
            {
                // For use by test/functional/feature_assumeutxo.py
                // DigiByte regtest values at height 299
                .height = 299,
                .hash_serialized = AssumeutxoHash{uint256S("0x0c3eb8c1b150495afa0aa96879243937ae989b45b9f8cd14947f5eec8ba7a103")}, // TODO: Generate actual UTXO hash
                .nChainTx = 300,
                .blockhash = uint256S("0x2294ffc34eb5504fd3a497ea00b0acc5cf54bad0d17d48e0fc3463ddbae016ca")
            },
        };

        chainTxData = ChainTxData{
            0,
            0,
            0
        };

        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1,65); // One of None (1x0) test networks: P2PKH addresses start with T
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1,73); // One of None (1x0) test networks: P2SH addresses start with W
        base58Prefixes[SECRET_KEY] =     std::vector<unsigned char>(1,239); // One of None (1x0) test networks: WIF starts with 9 / c. Legacy DGB2 test WIFs (254) still decode
        base58Prefixes[EXT_PUBLIC_KEY] = {0x04, 0x35, 0x87, 0xCF};
        base58Prefixes[EXT_SECRET_KEY] = {0x04, 0x35, 0x83, 0x94};

        bech32_hrp = "r1x0";
    }
};

std::unique_ptr<const CChainParams> CChainParams::SigNet(const SigNetOptions& options)
{
    return std::make_unique<const SigNetParams>(options);
}

std::unique_ptr<const CChainParams> CChainParams::RegTest(const RegTestOptions& options)
{
    return std::make_unique<const CRegTestParams>(options);
}

std::unique_ptr<const CChainParams> CChainParams::Main()
{
    return std::make_unique<const CMainParams>();
}

std::unique_ptr<const CChainParams> CChainParams::TestNet()
{
    return std::make_unique<const CTestNetParams>(TestNetOptions{});
}

std::unique_ptr<const CChainParams> CChainParams::TestNet(const TestNetOptions& opts)
{
    return std::make_unique<const CTestNetParams>(opts);
}
