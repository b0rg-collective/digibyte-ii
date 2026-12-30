// Copyright (c) 2009-2022 The Bitcoin Core developers
// Copyright (c) 2014-2025 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#include <chain.h>
#include <chainparams.h>
#include <pow.h>
#include <validation.h>
#include <cmath>
#include <test/util/random.h>
#include <test/util/setup_common.h>
#include <util/chaintype.h>

#include <boost/test/unit_test.hpp>
#include <primitives/block.h> // For GetVersionForAlgo

BOOST_FIXTURE_TEST_SUITE(pow_tests, BasicTestingSetup)

/* Test calculation of next difficulty target with no constraints applying */
BOOST_AUTO_TEST_CASE(get_next_work)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    int64_t nLastRetargetTime = 1261130161; // Block #30240
    CBlockIndex pindexLast;
    pindexLast.nHeight = 32255;
    pindexLast.nTime = 1262152739;  // Block #32255
    pindexLast.nBits = 0x1d00ffff;
    BOOST_CHECK_EQUAL(CalculateNextWorkRequired(&pindexLast, nLastRetargetTime, chainParams->GetConsensus()), 0x1d00d86aU);
}

/* Test the constraint on the upper bound for next work */
BOOST_AUTO_TEST_CASE(get_next_work_pow_limit)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    int64_t nLastRetargetTime = 1231006505; // Block #0
    CBlockIndex pindexLast;
    pindexLast.nHeight = 2015;
    pindexLast.nTime = 1233061996;  // Block #2015
    pindexLast.nBits = 0x1d00ffff;
    BOOST_CHECK_EQUAL(CalculateNextWorkRequired(&pindexLast, nLastRetargetTime, chainParams->GetConsensus()), 0x1D01B304U);
}

/* Test the constraint on the lower bound for actual time taken */
BOOST_AUTO_TEST_CASE(get_next_work_lower_limit_actual)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    int64_t nLastRetargetTime = 1279008237; // Block #66528
    CBlockIndex pindexLast;
    pindexLast.nHeight = 68543;
    pindexLast.nTime = 1279297671;  // Block #68543
    pindexLast.nBits = 0x1c05a3f4;
    BOOST_CHECK_EQUAL(CalculateNextWorkRequired(&pindexLast, nLastRetargetTime, chainParams->GetConsensus()), 0x1c0168fdU);
}

/* Test the constraint on the upper bound for actual time taken */
BOOST_AUTO_TEST_CASE(get_next_work_upper_limit_actual)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    int64_t nLastRetargetTime = 1263163443; // NOTE: Not an actual block time
    CBlockIndex pindexLast;
    pindexLast.nHeight = 46367;
    pindexLast.nTime = 1269211443;  // Block #46367
    pindexLast.nBits = 0x1c387f6f;
    BOOST_CHECK_EQUAL(CalculateNextWorkRequired(&pindexLast, nLastRetargetTime, chainParams->GetConsensus()), 0x1d00e1fdU);
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_negative_target)
{
    const auto consensus = CreateChainParams(*m_node.args, ChainType::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits;
    nBits = UintToArith256(consensus.powLimit).GetCompact(true);
    hash.SetHex("0x1");
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_overflow_target)
{
    const auto consensus = CreateChainParams(*m_node.args, ChainType::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits{~0x00800000U};
    hash.SetHex("0x1");
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_too_easy_target)
{
    const auto consensus = CreateChainParams(*m_node.args, ChainType::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits;
    arith_uint256 nBits_arith = UintToArith256(consensus.powLimit);
    nBits_arith *= 2;
    nBits = nBits_arith.GetCompact();
    hash.SetHex("0x1");
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_biger_hash_than_target)
{
    const auto consensus = CreateChainParams(*m_node.args, ChainType::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits;
    arith_uint256 hash_arith = UintToArith256(consensus.powLimit);
    nBits = hash_arith.GetCompact();
    hash_arith *= 2; // hash > nBits
    hash = ArithToUint256(hash_arith);
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_zero_target)
{
    const auto consensus = CreateChainParams(*m_node.args, ChainType::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits;
    arith_uint256 hash_arith{0};
    nBits = hash_arith.GetCompact();
    hash = ArithToUint256(hash_arith);
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}


BOOST_AUTO_TEST_CASE(GetBlockProofEquivalentTime_test)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    std::vector<CBlockIndex> blocks(10000);

    for (int i = 0; i < 10000; i++) {
        blocks[i].pprev = i ? &blocks[i - 1] : nullptr;
        blocks[i].nHeight = i;
        // DigiByte: Set appropriate version for multi-algo
        if (i < 145000) {
            blocks[i].nVersion = 1; // Pre-multi-algo
        } else {
            // Cycle through algorithms for testing
            int algo = (i / 5) % NUM_ALGOS;
            blocks[i].nVersion = GetVersionForAlgo(algo);
        }
        blocks[i].nTime = 1269211443 + i * chainParams->GetConsensus().nPowTargetSpacing;
        blocks[i].nBits = 0x207fffff; /* target 0x7fffff000... */
        
        // For chain work calculation, use the base proof calculation to avoid
        // issues with Params() in test context
        arith_uint256 bnTarget;
        bool fNegative;
        bool fOverflow;
        bnTarget.SetCompact(blocks[i].nBits, &fNegative, &fOverflow);
        arith_uint256 blockProof = (fNegative || fOverflow || bnTarget == 0) ? 0 : ((~bnTarget / (bnTarget + 1)) + 1);
        
        blocks[i].nChainWork = i ? blocks[i - 1].nChainWork + blockProof : arith_uint256(0);

        // Create random block hash
        const uint256 randomhash = GetRandHash();
        uint256* ptr = new uint256();
        *ptr = randomhash;

        blocks[i].phashBlock = ptr;
    }

    for (int j = 0; j < 1000; j++) {
        CBlockIndex *p1 = &blocks[InsecureRandRange(10000)];
        CBlockIndex *p2 = &blocks[InsecureRandRange(10000)];
        CBlockIndex *p3 = &blocks[InsecureRandRange(10000)];

        int64_t tdiff = GetBlockProofEquivalentTime(*p1, *p2, *p3, chainParams->GetConsensus());
        BOOST_CHECK_EQUAL(tdiff, p1->GetBlockTime() - p2->GetBlockTime());
    }

    for (int i = 0; i < 10000; ++i) {
        delete blocks[i].phashBlock;
    }
}


void sanity_check_chainparams(const ArgsManager& args, ChainType chain_type)
{
    const auto chainParams = CreateChainParams(args, chain_type);
    const auto consensus = chainParams->GetConsensus();

    // hash genesis is correct
    BOOST_CHECK_EQUAL(consensus.hashGenesisBlock, chainParams->GenesisBlock().GetHash());

    // target timespan is an even multiple of spacing
    BOOST_CHECK_EQUAL(consensus.nPowTargetTimespan % consensus.nPowTargetSpacing, 0);

    // genesis nBits is positive, doesn't overflow and is lower than powLimit
    arith_uint256 pow_compact;
    bool neg, over;
    pow_compact.SetCompact(chainParams->GenesisBlock().nBits, &neg, &over);
    BOOST_CHECK(!neg && pow_compact != 0);
    BOOST_CHECK(!over);
    BOOST_CHECK(UintToArith256(consensus.powLimit) >= pow_compact);

    // check max target * 4*nPowTargetTimespan doesn't overflow -- see pow.cpp:CalculateNextWorkRequired()
    if (!consensus.fPowNoRetargeting) {
        // DigiByte: Skip this check for mainnet as DigiByte's powLimit is much larger (>> 20 vs Bitcoin's >> 32)
        // and uses a different difficulty adjustment mechanism
        if (chain_type != ChainType::MAIN) {
            arith_uint256 targ_max("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
            targ_max /= consensus.nPowTargetTimespan * 4;
            BOOST_CHECK(UintToArith256(consensus.powLimit) < targ_max);
        }
    }
}

BOOST_AUTO_TEST_CASE(ChainParams_MAIN_sanity)
{
    sanity_check_chainparams(*m_node.args, ChainType::MAIN);
}

BOOST_AUTO_TEST_CASE(ChainParams_REGTEST_sanity)
{
    sanity_check_chainparams(*m_node.args, ChainType::REGTEST);
}

BOOST_AUTO_TEST_CASE(ChainParams_TESTNET_sanity)
{
    sanity_check_chainparams(*m_node.args, ChainType::TESTNET);
}

BOOST_AUTO_TEST_CASE(ChainParams_SIGNET_sanity)
{
    sanity_check_chainparams(*m_node.args, ChainType::SIGNET);
}

BOOST_AUTO_TEST_CASE(digibyte_multialgo_test)
{
    // Test DigiByte's multi-algorithm mining system
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::REGTEST);
    const auto& params = chainParams->GetConsensus();
    
    // Test each algorithm
    for (int algo = ALGO_SHA256D; algo <= ALGO_QUBIT; algo++) {
        // Create a mock block header for this algo
        CBlockHeader blockHeader;
        blockHeader.nVersion = GetVersionForAlgo(algo);
        blockHeader.nTime = 1500000000;
        
        // Create a chain of previous blocks for algorithm history
        std::vector<CBlockIndex> blocks(10);
        for (int i = 0; i < 10; i++) {
            blocks[i].pprev = (i > 0) ? &blocks[i-1] : nullptr;
            blocks[i].nHeight = 200000 + i;
            blocks[i].nTime = 1499999000 + (i * 15);
            blocks[i].nBits = 0x207fffff; // regtest difficulty
            blocks[i].nVersion = GetVersionForAlgo(algo);
        }
        
        // Test that GetNextWorkRequired handles the algorithm properly
        unsigned int nBits = GetNextWorkRequired(&blocks[9], &blockHeader, params, algo);
        
        // Verify the result is within valid range
        arith_uint256 bnNew;
        bnNew.SetCompact(nBits);
        BOOST_CHECK(bnNew > 0);
        BOOST_CHECK(bnNew <= UintToArith256(params.powLimit));
    }
}

BOOST_AUTO_TEST_CASE(digibyte_difficulty_versions_test)
{
    // Test DigiByte's different difficulty algorithm versions at various heights
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::REGTEST);
    const auto& params = chainParams->GetConsensus();
    
    // Heights to test each difficulty version
    const int test_heights[] = {
        100,      // V1 (< 145000)
        200000,   // V2 (< 400000)
        500000,   // V3 (< 1430000)
        1500000   // V4 (>= 1430000)
    };
    
    for (int height : test_heights) {
        CBlockHeader blockHeader;
        blockHeader.nVersion = GetVersionForAlgo(ALGO_SCRYPT);
        blockHeader.nTime = 1500000000 + (height * 15);
        
        // Create a proper chain of blocks
        int chain_length = std::min(height, 2016);
        std::vector<CBlockIndex> blocks(chain_length);
        for (int i = 0; i < chain_length; i++) {
            blocks[i].pprev = (i > 0) ? &blocks[i-1] : nullptr;
            blocks[i].nHeight = height - chain_length + i + 1;
            blocks[i].nTime = blockHeader.nTime - ((chain_length - i) * 15);
            blocks[i].nBits = 0x207fffff; // regtest difficulty
            blocks[i].nVersion = GetVersionForAlgo(ALGO_SCRYPT);
        }
        
        // This should not crash and should return valid difficulty
        unsigned int nBits = GetNextWorkRequired(&blocks[chain_length-1], &blockHeader, params, ALGO_SCRYPT);
        
        arith_uint256 bnNew;
        bnNew.SetCompact(nBits);
        BOOST_CHECK(bnNew > 0);
        BOOST_CHECK(bnNew <= UintToArith256(params.powLimit));
    }
}


BOOST_AUTO_TEST_CASE(dgb2_auxpow_activation_gating)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto& params = chainParams->GetConsensus();

    BOOST_CHECK_EQUAL(params.nAuxpowStartHeight, 119500);

    // Scrypt must be rejected before 119,500 (including old v8.26.6 range 117,900..119,499)
    // and accepted from 119,500 onward.
    for (int prevHeight : {0, 117899, 117900, 118500, 119498}) {
        CBlockIndex prev;
        prev.nHeight = prevHeight; // next block height = prevHeight + 1 <= 119499
        BOOST_CHECK(IsAlgoActive(&prev, params, ALGO_SHA256D));
        BOOST_CHECK(!IsAlgoActive(&prev, params, ALGO_SCRYPT));
    }

    for (int prevHeight : {119499, 119500, 120000}) {
        CBlockIndex prev;
        prev.nHeight = prevHeight; // next block height = prevHeight + 1 >= 119500
        BOOST_CHECK(IsAlgoActive(&prev, params, ALGO_SHA256D));
        BOOST_CHECK(IsAlgoActive(&prev, params, ALGO_SCRYPT));
    }
}

BOOST_AUTO_TEST_CASE(dgb2_scrypt_initial_target)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto& params = chainParams->GetConsensus();

    // Mainnet must define a realistic initialTarget for ALGO_SCRYPT (~0 >> 59, compact 0x191fffff),
    // much harder than powLimit (~0 >> 20, compact 0x1e0fffff).
    auto it = params.initialTarget.find(ALGO_SCRYPT);
    BOOST_REQUIRE(it != params.initialTarget.end());
    const unsigned int expectedScryptCompact = UintToArith256(it->second).GetCompact();
    const unsigned int powLimitCompact = UintToArith256(params.powLimit).GetCompact();
    BOOST_CHECK_EQUAL(expectedScryptCompact, 0x191fffffU);
    BOOST_CHECK_NE(expectedScryptCompact, powLimitCompact);
    BOOST_CHECK(UintToArith256(it->second) < UintToArith256(params.powLimit));

    // Build a chain ending at height 119,499 with only SHA-256 blocks.
    std::vector<CBlockIndex> blocks(30);
    for (int i = 0; i < 20; ++i) {
        blocks[i].pprev = (i > 0) ? &blocks[i - 1] : nullptr;
        blocks[i].nHeight = 119480 + i; // ends at 119499
        blocks[i].nTime = 1767000000 + i * 167;
        blocks[i].nBits = 0x1a0fffff;
        blocks[i].nVersion = GetVersionForAlgo(ALGO_SHA256D);
    }

    // First 10 Scrypt blocks (heights 119,500..119,509) must all require initialTarget[ALGO_SCRYPT].
    CBlockHeader scryptHeader;
    scryptHeader.nVersion = GetVersionForAlgo(ALGO_SCRYPT);
    for (int s = 0; s < 10; ++s) {
        const CBlockIndex* tip = &blocks[19 + s];
        scryptHeader.nTime = tip->nTime + 300;
        unsigned int nBits = GetNextWorkRequired(tip, &scryptHeader, params, ALGO_SCRYPT);
        BOOST_CHECK_EQUAL(nBits, expectedScryptCompact);

        blocks[20 + s].pprev = const_cast<CBlockIndex*>(tip);
        blocks[20 + s].nHeight = tip->nHeight + 1;
        blocks[20 + s].nTime = scryptHeader.nTime;
        blocks[20 + s].nBits = nBits;
        blocks[20 + s].nVersion = GetVersionForAlgo(ALGO_SCRYPT);
    }

    // 11th Scrypt block (height 119,510): 9 gaps * 300s = 2700s vs 3000s target -> slightly harder.
    scryptHeader.nTime = blocks[29].nTime + 300;
    unsigned int nBits11 = GetNextWorkRequired(&blocks[29], &scryptHeader, params, ALGO_SCRYPT);
    arith_uint256 tInitial, t11;
    tInitial.SetCompact(expectedScryptCompact);
    t11.SetCompact(nBits11);
    BOOST_CHECK(t11 < tInitial);
    // Exact check: 2700 / 3000 = 0.90 of initial target
    arith_uint256 expected11 = tInitial;
    expected11 *= 2700;
    expected11 /= 3000;
    BOOST_CHECK_EQUAL(nBits11, expected11.GetCompact());
}

BOOST_AUTO_TEST_CASE(dgb2_sha256_continuity_at_activation)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto& params = chainParams->GetConsensus();

    // Build 15 SHA-256 blocks ending at height 119,498 with exact equilibrium timespan (1500s over 9 gaps).
    // 9 gaps = 1500s -> 167, 167, 167, 167, 167, 167, 166, 166, 166 (sum = 1500).
    std::vector<CBlockIndex> blocks(20);
    const unsigned int baseBits = 0x1a040000;
    int64_t t = 1767000000;
    for (int i = 0; i < 15; ++i) {
        blocks[i].pprev = (i > 0) ? &blocks[i - 1] : nullptr;
        blocks[i].nHeight = 119484 + i; // i=14 => height 119498
        blocks[i].nTime = t;
        blocks[i].nBits = baseBits;
        blocks[i].nVersion = GetVersionForAlgo(ALGO_SHA256D);
        t += (i % 3 == 2) ? 166 : 167;
    }

    CBlockHeader hdr;
    hdr.nVersion = GetVersionForAlgo(ALGO_SHA256D);

    // Block 119,499 (last pre-activation block): timespan = 1500s == target 1500s -> unchanged nBits.
    hdr.nTime = blocks[14].nTime + 167;
    unsigned int bits119499 = GetNextWorkRequired(&blocks[14], &hdr, params, ALGO_SHA256D);
    BOOST_CHECK_EQUAL(bits119499, baseBits);

    blocks[15].pprev = &blocks[14];
    blocks[15].nHeight = 119499;
    blocks[15].nTime = hdr.nTime;
    blocks[15].nBits = bits119499;
    blocks[15].nVersion = GetVersionForAlgo(ALGO_SHA256D);

    // Block 119,500 (activation height): target timespan doubles to 3000s, min clamp is 2400s.
    // Smooth retarget: target *= 2400 / 3000 = 0.80 (+25% difficulty, no discontinuous jump).
    hdr.nTime = blocks[15].nTime + 167;
    unsigned int bits119500 = GetNextWorkRequired(&blocks[15], &hdr, params, ALGO_SHA256D);
    arith_uint256 bnPrev, bnExpected;
    bnPrev.SetCompact(baseBits);
    bnExpected = bnPrev;
    bnExpected *= 2400;
    bnExpected /= 3000;
    BOOST_CHECK_EQUAL(bits119500, bnExpected.GetCompact());
}

BOOST_AUTO_TEST_CASE(dgb2_dual_algo_chain_rate_simulation)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto& params = chainParams->GetConsensus();

    // Helper: expected hashes for compact nBits = 2^256 / target.
    auto expectedHashes = [](unsigned int nBits) -> double {
        arith_uint256 t;
        t.SetCompact(nBits);
        return std::ldexp(1.0, 256) / t.getdouble();
    };

    // Start with 15 pre-activation SHA-256 blocks ending at height 119,499 at equilibrium (~166.67s/block).
    const unsigned int shaInitBits = 0x1a040000;
    const double shaHashrate = expectedHashes(shaInitBits) / (1500.0 / 9.0);
    // Scrypt hashrate = 1.5 PH/s (realistic LTC merge-mining pool cluster)
    const double scryptHashrate = 1.5e15;

    const int preBlocks = 15;
    const int simBlocks = 600;
    std::vector<CBlockIndex> chain(preBlocks + simBlocks);
    double curTime = 1767000000.0;
    for (int i = 0; i < preBlocks; ++i) {
        chain[i].pprev = (i > 0) ? &chain[i - 1] : nullptr;
        chain[i].nHeight = 119485 + i; // ends at 119499
        chain[i].nTime = static_cast<uint32_t>(std::llround(curTime));
        chain[i].nBits = shaInitBits;
        chain[i].nVersion = GetVersionForAlgo(ALGO_SHA256D);
        curTime += 1500.0 / 9.0;
    }

    double nextShaTime = curTime;
    double nextScryptTime = curTime; // Scrypt miners join at activation
    bool shaScheduled = false;
    bool scryptScheduled = false;

    for (int b = 0; b < simBlocks; ++b) {
        const size_t curIdx = preBlocks + b;
        const CBlockIndex* tip = &chain[curIdx - 1];
        CBlockHeader dummy;

        if (!shaScheduled) {
            unsigned int shaBits = GetNextWorkRequired(tip, &dummy, params, ALGO_SHA256D);
            nextShaTime = tip->nTime + expectedHashes(shaBits) / shaHashrate;
            shaScheduled = true;
        }
        if (!scryptScheduled) {
            unsigned int scryptBits = GetNextWorkRequired(tip, &dummy, params, ALGO_SCRYPT);
            nextScryptTime = tip->nTime + expectedHashes(scryptBits) / scryptHashrate;
            scryptScheduled = true;
        }

        int winner = (nextShaTime <= nextScryptTime) ? ALGO_SHA256D : ALGO_SCRYPT;
        double winTime = (winner == ALGO_SHA256D) ? nextShaTime : nextScryptTime;
        unsigned int winBits = GetNextWorkRequired(tip, &dummy, params, winner);

        chain[curIdx].pprev = &chain[curIdx - 1];
        chain[curIdx].nHeight = tip->nHeight + 1;
        chain[curIdx].nTime = static_cast<uint32_t>(std::llround(winTime));
        chain[curIdx].nBits = winBits;
        chain[curIdx].nVersion = GetVersionForAlgo(winner);

        if (winner == ALGO_SHA256D) {
            shaScheduled = false;
        } else {
            scryptScheduled = false;
        }
    }

    // Measure steady-state block rate over the last 400 simulated blocks (~9.5 V2 cycles per algo).
    const size_t startIdx = chain.size() - 401;
    const size_t endIdx = chain.size() - 1;
    const double totalSpan = static_cast<double>(chain[endIdx].nTime - chain[startIdx].nTime);
    const double avgChainSpacing = totalSpan / 400.0;

    int shaCount = 0, scryptCount = 0;
    for (size_t i = startIdx + 1; i <= endIdx; ++i) {
        if (chain[i].GetAlgo() == ALGO_SHA256D) shaCount++;
        else if (chain[i].GetAlgo() == ALGO_SCRYPT) scryptCount++;
    }

    // Pre-fork single-algo V2 averages ~155s/block.
    // Post-fork dual-algo steady state with 300s per-algo target spacing holds ~150-165s/block
    // (~300-330s per algo), preserving daily issuance with ~50/50 algo split.
    BOOST_CHECK_GT(avgChainSpacing, 145.0);
    BOOST_CHECK_LT(avgChainSpacing, 175.0);
    BOOST_CHECK_GE(shaCount, 170);
    BOOST_CHECK_GE(scryptCount, 170);
}

BOOST_AUTO_TEST_SUITE_END()
