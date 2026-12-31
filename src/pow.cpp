// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2022 The Bitcoin Core developers
// Copyright (c) 2014-2025 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#include <pow.h>
#include <logging.h>
#include <arith_uint256.h>
#include <chain.h>
#include <primitives/block.h>
#include <uint256.h>
#include <chainparams.h>

inline unsigned int PowLimit(const Consensus::Params& params)
{
    return UintToArith256(params.powLimit).GetCompact();
}

unsigned int InitialDifficulty(const Consensus::Params& params, int algo)
{
    const auto& it = params.initialTarget.find(algo);
    if (it == params.initialTarget.end())
        return PowLimit(params);
    return UintToArith256(it->second).GetCompact();
}


// DGB2's original fallback when the per-algo averaging window is not yet full.
// Mainnet originally defined initialTarget only for Odocrypt; SHA-256D and Scrypt
// fell back to powLimit (compact 0x1e0fffff). The 1x0 SHA-256D/Scrypt initial
// targets (0x1c00ffff) must not be used before the split height.
static unsigned int LegacyInitialDifficulty(const Consensus::Params& params, int algo)
{
    if (algo == ALGO_ODO) {
        const auto& it = params.initialTarget.find(algo);
        if (it != params.initialTarget.end()) {
            return UintToArith256(it->second).GetCompact();
        }
    }
    return PowLimit(params);
}

unsigned int GetNextWorkRequiredV1(const CBlockIndex* pindexLast, const Consensus::Params& params, int algo)
{
    int nHeight = pindexLast->nHeight + 1;
    bool fNewDifficultyProtocol = (nHeight >= params.nDiffChangeTarget);
    int blockstogoback = 0;

    //set default to pre-v2.0 values
    int64_t retargetTimespan = params.nTargetTimespan;
    //int64_t retargetSpacing = nTargetSpacing;
    int64_t retargetInterval = params.nInterval;

    //if v2.0 changes are in effect for block num, alter retarget values
    if(fNewDifficultyProtocol && !params.fPowAllowMinDifficultyBlocks) {
        LogPrintf("GetNextWorkRequired nActualTimespan Limiting\n");
        retargetTimespan = params.nTargetTimespanRe;
        //retargetSpacing = nTargetSpacingRe;
        retargetInterval = params.nIntervalRe;
    }

    // Only change once per interval
    if ((pindexLast->nHeight+1) % retargetInterval != 0)
    {
        return pindexLast->nBits;
    }

    // DigiByte: This fixes an issue where a 51% attack can change difficulty at will.
    // Go back the full period unless it's the first retarget after genesis. Code courtesy of Art Forz
    blockstogoback = retargetInterval-1;
    if ((pindexLast->nHeight+1) != retargetInterval)
        blockstogoback = retargetInterval;

    // Go back by what we want to be 14 days worth of blocks
    const CBlockIndex* pindexFirst = pindexLast;
    for (int i = 0; pindexFirst && i < blockstogoback; i++)
        pindexFirst = pindexFirst->pprev;
    assert(pindexFirst);

    // Limit adjustment step
    int64_t nActualTimespan = pindexLast->GetBlockTime() - pindexFirst->GetBlockTime();

    // thanks to RealSolid & WDC for this code
    if(fNewDifficultyProtocol && !params.fPowAllowMinDifficultyBlocks) {
        if (nActualTimespan < (retargetTimespan - (retargetTimespan/4)) ) nActualTimespan = (retargetTimespan - (retargetTimespan/4));
        if (nActualTimespan > (retargetTimespan + (retargetTimespan/2)) ) nActualTimespan = (retargetTimespan + (retargetTimespan/2));
    }
    else {
        if (nActualTimespan < retargetTimespan/4) nActualTimespan = retargetTimespan/4;
        if (nActualTimespan > retargetTimespan*4) nActualTimespan = retargetTimespan*4;
    }

    arith_uint256 bnNew;
    arith_uint256 bnBefore;
    bnNew.SetCompact(pindexLast->nBits);
    bnBefore=bnNew;
    bnNew *= nActualTimespan;
    bnNew /= retargetTimespan;

    if (bnNew > UintToArith256(params.powLimit))
        bnNew = UintToArith256(params.powLimit);

    // debug print
    LogPrintf("nTargetTimespan = %d    nActualTimespan = %d\n", retargetTimespan, nActualTimespan);
    LogPrintf("Before: %08x  %s\n", pindexLast->nBits, ArithToUint256(bnBefore).ToString());
    LogPrintf("After:  %08x  %s\n", bnNew.GetCompact(), ArithToUint256(bnNew).ToString());

    return bnNew.GetCompact();
}

unsigned int GetNextWorkRequiredV2(const CBlockIndex* pindexLast, const Consensus::Params& params, int algo)
{
    LogPrintf("Height (Before): %s\n", pindexLast->nHeight);

    const int nNextHeight = pindexLast->nHeight + 1;
    const bool fSplitActive = (nNextHeight >= params.nAuxpowStartHeight);

    // find previous block with same algo
    const CBlockIndex* pindexPrev = GetLastBlockIndexForAlgo(pindexLast, params, algo);

    // At and after the DG1 split height, reset per-algo difficulty so the smaller
    // post-split hashrate can mine immediately: ignore pre-split blocks in the
    // averaging window, so the first nAveragingInterval blocks of each active algo
    // use InitialDifficulty(params, algo).
    if (fSplitActive && pindexPrev && pindexPrev->nHeight < params.nAuxpowStartHeight) {
        return InitialDifficulty(params, algo);
    }

    // find first block in averaging interval
    // Go back by nAveragingIntervalAuxpow (50 blocks) post-split or nAveragingInterval (10 blocks) pre-split
    const int64_t nAvgInterval = (fSplitActive && params.nAveragingIntervalAuxpow > 0)
        ? params.nAveragingIntervalAuxpow
        : params.nAveragingInterval;
    const CBlockIndex* pindexFirst = pindexPrev;
    for (int i = 0; pindexFirst && i < nAvgInterval - 1; i++)
    {
        pindexFirst = pindexFirst->pprev;
        pindexFirst = GetLastBlockIndexForAlgo(pindexFirst, params, algo);
        if (fSplitActive && pindexFirst && pindexFirst->nHeight < params.nAuxpowStartHeight) {
            pindexFirst = nullptr;
            break;
        }
    }

    if (pindexFirst == nullptr)
    {
        LogPrintf("Use default POW Limit\n");
        // Pre-split heights must match DGB2 exactly, including the empty-window fallback.
        if (nNextHeight < params.nAuxpowStartHeight) {
            return LegacyInitialDifficulty(params, algo);
        }
        return InitialDifficulty(params, algo);
    }

    // Height-gated post-activation per-algo target timespan (2 active algos: SHA-256 + Scrypt).
    // Pre-activation heights (< nAuxpowStartHeight) use the original timespan unchanged.
    const bool fAuxpowActive = (params.nAveragingTargetTimespanAuxpow > 0 && fSplitActive);
    const int64_t nTargetTimespan = fAuxpowActive ? params.nAveragingTargetTimespanAuxpow : params.nAveragingTargetTimespan;
    const int64_t nMinTimespan = fAuxpowActive ? params.nMinActualTimespanAuxpow : params.nMinActualTimespan;
    const int64_t nMaxTimespan = fAuxpowActive ? params.nMaxActualTimespanAuxpow : params.nMaxActualTimespan;

    // Limit adjustment step
    int64_t nActualTimespan = pindexPrev->GetBlockTime() - pindexFirst->GetBlockTime();
    if (nActualTimespan < nMinTimespan)
        nActualTimespan = nMinTimespan;
    if (nActualTimespan > nMaxTimespan)
        nActualTimespan = nMaxTimespan;

    // Retarget

    arith_uint256 bnNew;
    bnNew.SetCompact(pindexPrev->nBits);
    bnNew *= nActualTimespan;
    bnNew /= nTargetTimespan;

    if (bnNew > UintToArith256(params.powLimit))
    {
        bnNew = UintToArith256(params.powLimit);
    }

    return bnNew.GetCompact();    
}

unsigned int GetNextWorkRequiredV3(const CBlockIndex* pindexLast, const Consensus::Params& params, int algo)
{
    // find first block in averaging interval
    // Go back by what we want to be nAveragingInterval blocks per algo
    const CBlockIndex* pindexFirst = pindexLast;
    for (int i = 0; pindexFirst && i < NUM_ALGOS*params.nAveragingInterval; i++)
    {
        pindexFirst = pindexFirst->pprev;
    }
    const CBlockIndex* pindexPrevAlgo = GetLastBlockIndexForAlgo(pindexLast, params, algo);
    if (pindexPrevAlgo == nullptr || pindexFirst == nullptr) {
        // Not enough blocks available. Pre-split: DGB2's original fallback.
        if (pindexLast->nHeight + 1 < params.nAuxpowStartHeight) {
            return LegacyInitialDifficulty(params, algo);
        }
        return InitialDifficulty(params, algo);
    }

    // Limit adjustment step
    // Use medians to prevent time-warp attacks
    int64_t nActualTimespan = pindexLast->GetMedianTimePast() - pindexFirst->GetMedianTimePast();
    nActualTimespan = params.nAveragingTargetTimespan + (nActualTimespan - params.nAveragingTargetTimespan)/6;
    if (nActualTimespan < params.nMinActualTimespanV3)
        nActualTimespan = params.nMinActualTimespanV3;
    if (nActualTimespan > params.nMaxActualTimespanV3)
        nActualTimespan = params.nMaxActualTimespanV3;

    // Global retarget
    arith_uint256 bnNew;
    bnNew.SetCompact(pindexPrevAlgo->nBits);
    bnNew *= nActualTimespan;
    bnNew /= params.nAveragingTargetTimespan;

    // Per-algo retarget
    int nAdjustments = pindexPrevAlgo->nHeight - pindexLast->nHeight + NUM_ALGOS - 1;
    if (nAdjustments > 0)
    {
        for (int i = 0; i < nAdjustments; i++)
        {
            bnNew *= 100;
            bnNew /= 100 + params.nLocalDifficultyAdjustment;
        }
    }
    if (nAdjustments < 0)
    {
        for (int i = 0; i < -nAdjustments; i++)
        {
            bnNew *= 100 + params.nLocalDifficultyAdjustment;
            bnNew /= 100;
        }
    }

    if (bnNew > UintToArith256(params.powLimit))
        bnNew = UintToArith256(params.powLimit);

    return bnNew.GetCompact();
}

unsigned int GetNextWorkRequiredV4(const CBlockIndex* pindexLast, const Consensus::Params& params, int algo)
{
    // find first block in averaging interval
    // Go back by what we want to be nAveragingInterval blocks per algo
    const CBlockIndex* pindexFirst = pindexLast;
    for (int i = 0; pindexFirst && i < NUM_ALGOS*params.nAveragingInterval; i++)
    {
        pindexFirst = pindexFirst->pprev;
    }

    const CBlockIndex* pindexPrevAlgo = GetLastBlockIndexForAlgoFast(pindexLast, params, algo);
    if (pindexPrevAlgo == nullptr || pindexFirst == nullptr)
    {
        // Pre-split: DGB2's original fallback.
        if (pindexLast->nHeight + 1 < params.nAuxpowStartHeight) {
            return LegacyInitialDifficulty(params, algo);
        }
        return InitialDifficulty(params, algo);
    }

    // Limit adjustment step
    // Use medians to prevent time-warp attacks
    int64_t nActualTimespan = pindexLast-> GetMedianTimePast() - pindexFirst->GetMedianTimePast();
    nActualTimespan = params.nAveragingTargetTimespanV4 + (nActualTimespan - params.nAveragingTargetTimespanV4)/4;

    if (nActualTimespan < params.nMinActualTimespanV4)
        nActualTimespan = params.nMinActualTimespanV4;
    if (nActualTimespan > params.nMaxActualTimespanV4)
        nActualTimespan = params.nMaxActualTimespanV4;

    //Global retarget
    arith_uint256 bnNew;
    bnNew.SetCompact(pindexPrevAlgo->nBits);

    bnNew *= nActualTimespan;
    bnNew /= params.nAveragingTargetTimespanV4;

    //Per-algo retarget
    int nAdjustments = pindexPrevAlgo->nHeight + NUM_ALGOS - 1 - pindexLast->nHeight;
    if (nAdjustments > 0)
    {
        for (int i = 0; i < nAdjustments; i++)
        {
            bnNew *= 100;
            bnNew /= (100 + params.nLocalTargetAdjustment);
        }
    }
    else if (nAdjustments < 0)//make it easier
    {
        for (int i = 0; i < -nAdjustments; i++)
        {
            bnNew *= (100 + params.nLocalTargetAdjustment);
            bnNew /= 100;
            if (bnNew > UintToArith256(params.powLimit)) {
              bnNew = UintToArith256(params.powLimit);
              break;
            }            
        }
    }

    if (bnNew > UintToArith256(params.powLimit))
    {
        bnNew = UintToArith256(params.powLimit);
    }

    return bnNew.GetCompact();
}

// ASERT exponential step (aserti3-2d, Bitcoin Cash Node; Mark Lundeberg & Jonathan Toomim),
// ported from Shears Mining's CLC2 2 Lanes implementation (MIT license,
// https://git.shears.co.uk/Shears-Mining/shears-addins/src/branch/main/2-lanes.md):
// refTarget * 2^((nTimeDiff - nPowTargetSpacing * (nHeightDiff + 1)) / nHalfLife).
arith_uint256 CalculateASERT(const arith_uint256& refTarget, int64_t nPowTargetSpacing, int64_t nTimeDiff,
                             int64_t nHeightDiff, const arith_uint256& powLimit, int64_t nHalfLife) noexcept
{
    assert(refTarget > 0 && refTarget <= powLimit);
    assert(nHeightDiff >= 0);
    assert(nHalfLife > 0);
    int scaled = 0;
    arith_uint256 ref = refTarget;
    if (ref.bits() > 256 - 17) {
        scaled = ref.bits() - (256 - 17);
        ref >>= scaled;
    }

    const int64_t exponent = ((nTimeDiff - nPowTargetSpacing * (nHeightDiff + 1)) * 65536) / nHalfLife;
    static_assert(int64_t(-1) >> 1 == int64_t(-1), "ASERT algorithm needs arithmetic shift support");
    int64_t shifts = exponent >> 16;
    const auto frac = uint16_t(exponent);
    const uint32_t factor = 65536 + ((
        + 195766423245049ull * frac
        + 971821376ull * frac * frac
        + 5127ull * frac * frac * frac
        + (1ull << 47)
        ) >> 48);

    arith_uint256 nextTarget = ref * factor;
    shifts += scaled - 16;
    if (shifts <= 0) {
        nextTarget >>= (shifts < -256 ? 256 : -shifts);
    } else if (shifts >= 256) {
        return powLimit;
    } else {
        const arith_uint256 shifted = nextTarget << shifts;
        if ((shifted >> shifts) != nextTarget) return powLimit;
        nextTarget = shifted;
    }
    if (nextTarget == 0) nextTarget = arith_uint256(1);
    if (nextTarget > powLimit) nextTarget = powLimit;
    return nextTarget;
}

// Shears 2 Lanes + StallGuard for 1x0 SHA-256D and Scrypt (MIT license, credited to Shears Mining:
// https://git.shears.co.uk/Shears-Mining/shears-addins/src/branch/main/2-lanes.md).
// Both SHA-256D and Scrypt split into solo (!IsAuxpow) and merge-mined (IsAuxpow) difficulty lanes
// on one chain. Each of the 4 lanes targets 2x multiAlgoTargetSpacingAuxpow (120s each => 60s per
// algo => 30s combined overall).
static unsigned int GetNextWorkRequiredLanes(const CBlockIndex* pindexLast, const CBlockHeader* pblock,
                                             const Consensus::Params& params, int algo)
{
    const arith_uint256 powLimit = UintToArith256(params.powLimit);
    const bool aux = (pblock != nullptr && pblock->IsAuxpow());

    // Determine lane floor / initial difficulty target
    uint32_t floorBits = 0;
    if (algo == ALGO_SHA256D) {
        floorBits = aux ? params.nAuxFloorBits : params.nSoloFloorBits;
        if (params.fPowAllowMinDifficultyBlocks && params.nTestNBits != 0 && pindexLast->nHeight + 1 >= params.nTestNBitsHeight) {
            floorBits = (aux && params.nTestAuxNBits != 0) ? params.nTestAuxNBits : params.nTestNBits;
        }
    } else if (algo == ALGO_SCRYPT) {
        floorBits = aux ? params.nScryptAuxFloorBits : params.nScryptSoloFloorBits;
        if (params.fPowAllowMinDifficultyBlocks && params.nTestNBits != 0 && pindexLast->nHeight + 1 >= params.nTestNBitsHeight) {
            if (aux && params.nTestScryptAuxNBits != 0) floorBits = params.nTestScryptAuxNBits;
            else if (params.nTestScryptNBits != 0) floorBits = params.nTestScryptNBits;
            else floorBits = params.nTestNBits;
        }
    }
    arith_uint256 floorTarget = powLimit;
    if (floorBits != 0) {
        floorTarget.SetCompact(floorBits);
        if (floorTarget == 0 || floorTarget > powLimit) floorTarget = powLimit;
    } else {
        floorTarget.SetCompact(InitialDifficulty(params, algo));
        if (floorTarget == 0 || floorTarget > powLimit) floorTarget = powLimit;
    }

    // O(1) lookup via CBlockIndex::lastLaneBlocks (N-04), with linear fallback for synthetic unit-test chains
    const CBlockIndex* pindex = nullptr;
    const int laneIdx = CBlockIndex::GetLaneIndex(algo, aux);
    if (pindexLast->m_lane_cache_valid && laneIdx >= 0) {
        pindex = pindexLast->lastLaneBlocks[laneIdx];
    } else {
        const int algoVersionBits = GetVersionForAlgo(algo);
        pindex = pindexLast;
        while (pindex && pindex->nHeight >= params.nLanesHeight) {
            if ((pindex->nVersion & BLOCK_VERSION_ALGO) == algoVersionBits && pindex->IsAuxpow() == aux) break;
            pindex = pindex->pprev;
        }
    }
    if (pindex == nullptr || pindex->pprev == nullptr || pindex->nHeight < params.nLanesHeight) {
        return floorTarget.GetCompact();
    }

    arith_uint256 ref;
    ref.SetCompact(pindex->nBits);
    if (ref == 0 || ref > powLimit) ref = powLimit;

    const int64_t algoSpacing = (params.multiAlgoTargetSpacingAuxpow > 0) ? params.multiAlgoTargetSpacingAuxpow : 60;
    const int64_t laneSpacing = 2 * algoSpacing; // 120s per lane => 60s per algo => 30s combined across 4 lanes
    int64_t timediff = pindexLast->GetBlockTime() - pindex->pprev->GetBlockTime();
    const int64_t limit = 365LL * 24 * 60 * 60;
    // Post-v8.26.12 (N-01): Prevent legal backward timestamps (MTP+1 after a +2h block) from producing
    // huge negative timediffs that spike solo-lane difficulty by 2^16x-2^32x.
    if ((pindexLast->nHeight + 1) >= params.nV82612ForkHeight) {
        if (timediff < 0) timediff = 0;
    } else {
        if (timediff < -limit) timediff = -limit;
    }
    if (timediff > limit) timediff = limit;

    int64_t halflife = (params.nLanesHalfLife > 0) ? params.nLanesHalfLife : (30 * 60);
    if (!aux && params.nSoloClimbHalfLife > 0 && timediff < laneSpacing && (pindexLast->nHeight + 1) < params.nV82612ForkHeight) {
        halflife = params.nSoloClimbHalfLife;
    }

    arith_uint256 target = CalculateASERT(ref, laneSpacing, timediff, 0, powLimit, halflife);

    // Shears StallGuard: if the chain has been idle longer than nStallGuardDelay, halve
    // difficulty every nStallGuardStep down to floorTarget so no lane can ever freeze.
    if (pblock != nullptr && params.nStallGuardDelay > 0 && params.nStallGuardStep > 0) {
        const int64_t wait = pblock->GetBlockTime() - pindexLast->GetBlockTime();
        if (wait > params.nStallGuardDelay) {
            const int64_t steps = (wait - params.nStallGuardDelay) / params.nStallGuardStep;
            if (steps >= 256) {
                target = floorTarget;
            } else if (steps > 0) {
                const arith_uint256 shifted = target << int(steps);
                target = ((shifted >> int(steps)) != target) ? floorTarget : shifted;
            }
        }
    }

    if (target > floorTarget) target = floorTarget;
    return target.GetCompact();
}

unsigned int GetNextWorkRequired(const CBlockIndex* pindexLast, const CBlockHeader *pblock, const Consensus::Params& params, int algo)
{
    // Genesis block
    if (pindexLast == nullptr)
        return InitialDifficulty(params, algo);

    const int nNextHeight = pindexLast->nHeight + 1;

    // Shears 2 Lanes for both SHA-256D and Scrypt from nLanesHeight onward:
    // On mainnet always active; on regtest/testnet active when -1x0testnbits is set.
    if (params.IsLanesActive(nNextHeight) && (algo == ALGO_SHA256D || algo == ALGO_SCRYPT) &&
        (!params.fPowAllowMinDifficultyBlocks || (params.nTestNBits != 0 && nNextHeight >= params.nTestNBitsHeight))) {
        return GetNextWorkRequiredLanes(pindexLast, pblock, params, algo);
    }

    if (params.fPowAllowMinDifficultyBlocks && params.nTestNBits != 0 && nNextHeight >= params.nTestNBitsHeight) {
        return params.nTestNBits;
    }

    if (params.fPowAllowMinDifficultyBlocks)
    {
        // Special difficulty rule for regtest:
        // Always allow min difficulty blocks if fEasyPow is set
        if (params.fEasyPow) {
            return PowLimit(params);
        }

        // Special difficulty rule for testnet:
        // If the new block's timestamp is more than 2 minutes
        // then allow mining of a min-difficulty block.
        if (pblock && pblock->nTime > pindexLast->nTime + params.nTargetSpacing*2)
            return PowLimit(params);
    }

    // From the DG1 split height onward, always use V2 (2-algo SHA-256 + Scrypt, 60s per algo / 30s combined)
    // so 5-algo V3/V4 never triggers on the 2-algo chain.
    if (nNextHeight >= params.nAuxpowStartHeight)
        return GetNextWorkRequiredV2(pindexLast, params, algo);
    if (pindexLast->nHeight < params.multiAlgoDiffChangeTarget)
        return GetNextWorkRequiredV1(pindexLast, params, algo);
    else if (pindexLast->nHeight < params.alwaysUpdateDiffChangeTarget){
        return GetNextWorkRequiredV2(pindexLast, params, algo);
    } else if(pindexLast->nHeight < params.workComputationChangeTarget)
        return GetNextWorkRequiredV3(pindexLast, params, algo);
    else
        return GetNextWorkRequiredV4(pindexLast, params, algo);
}

unsigned int CalculateNextWorkRequired(const CBlockIndex* pindexLast, int64_t nFirstBlockTime, const Consensus::Params& params)
{
    if (params.fPowNoRetargeting)
        return pindexLast->nBits;

    // Limit adjustment step
    int64_t nActualTimespan = pindexLast->GetBlockTime() - nFirstBlockTime;
    if (nActualTimespan < params.nPowTargetTimespan/4)
        nActualTimespan = params.nPowTargetTimespan/4;
    if (nActualTimespan > params.nPowTargetTimespan*4)
        nActualTimespan = params.nPowTargetTimespan*4;

    // Retarget
    const arith_uint256 bnPowLimit = UintToArith256(params.powLimit);
    arith_uint256 bnNew;
    bnNew.SetCompact(pindexLast->nBits);
    bnNew *= nActualTimespan;
    bnNew /= params.nPowTargetTimespan;

    if (bnNew > bnPowLimit)
        bnNew = bnPowLimit;

    return bnNew.GetCompact();
}

// Check that on difficulty adjustments, the new difficulty does not increase
// or decrease beyond the permitted limits.
bool PermittedDifficultyTransition(const Consensus::Params& params, int64_t height, uint32_t old_nbits, uint32_t new_nbits)
{
    if (params.fPowAllowMinDifficultyBlocks) return true;

    // DigiByte-II uses custom per-block difficulty logic and does not follow Bitcoin's
    // periodic difficulty transition model. Bypass this Bitcoin-specific transition check
    // and rely on DigiByte-II's native difficulty validation path.
    return true;

    if (height % params.DifficultyAdjustmentInterval() == 0) {
        int64_t smallest_timespan = params.nPowTargetTimespan/4;
        int64_t largest_timespan = params.nPowTargetTimespan*4;

        const arith_uint256 pow_limit = UintToArith256(params.powLimit);
        arith_uint256 observed_new_target;
        observed_new_target.SetCompact(new_nbits);

        // Calculate the largest difficulty value possible:
        arith_uint256 largest_difficulty_target;
        largest_difficulty_target.SetCompact(old_nbits);
        largest_difficulty_target *= largest_timespan;
        largest_difficulty_target /= params.nPowTargetTimespan;

        if (largest_difficulty_target > pow_limit) {
            largest_difficulty_target = pow_limit;
        }

        // Round and then compare this new calculated value to what is
        // observed.
        arith_uint256 maximum_new_target;
        maximum_new_target.SetCompact(largest_difficulty_target.GetCompact());
        if (maximum_new_target < observed_new_target) return false;

        // Calculate the smallest difficulty value possible:
        arith_uint256 smallest_difficulty_target;
        smallest_difficulty_target.SetCompact(old_nbits);
        smallest_difficulty_target *= smallest_timespan;
        smallest_difficulty_target /= params.nPowTargetTimespan;

        if (smallest_difficulty_target > pow_limit) {
            smallest_difficulty_target = pow_limit;
        }

        // Round and then compare this new calculated value to what is
        // observed.
        arith_uint256 minimum_new_target;
        minimum_new_target.SetCompact(smallest_difficulty_target.GetCompact());
        if (minimum_new_target > observed_new_target) return false;
    } else if (old_nbits != new_nbits) {
        return false;
    }
    return true;
}

bool CheckProofOfWork(uint256 hash, unsigned int nBits, const Consensus::Params& params)
{
    bool fNegative;
    bool fOverflow;
    arith_uint256 bnTarget;

    bnTarget.SetCompact(nBits, &fNegative, &fOverflow);

    // Check range
    if (fNegative || bnTarget == 0 || fOverflow || bnTarget > UintToArith256(params.powLimit))
        return false;

    // Check proof of work matches claimed amount
    if (UintToArith256(hash) > bnTarget)
        return false;

    return true;
}

const CBlockIndex* GetLastBlockIndexForAlgo(const CBlockIndex* pindex, const Consensus::Params& params, int algo)
{
    for (; pindex; pindex = pindex->pprev)
    {
        if (pindex->GetAlgo() != algo)
            continue;
        // ignore special min-difficulty testnet blocks
        if (params.fPowAllowMinDifficultyBlocks &&
            pindex->pprev &&
            pindex->nTime > pindex->pprev->nTime + params.nTargetSpacing*2)
        {
            continue;
        }
        return pindex;
    }
    return nullptr;
}

const CBlockIndex* GetLastBlockIndexForAlgoFast(const CBlockIndex* pindex, const Consensus::Params& params, int algo)
{
    while (pindex)
    {
        if (pindex->GetAlgo() == algo) {
            if (params.fPowAllowMinDifficultyBlocks &&
                pindex->pprev &&
                pindex->nTime > pindex->pprev->nTime + params.nTargetSpacing*2)
            {
                pindex = pindex->pprev;
                continue;
            }
            return pindex;
        }
        const CBlockIndex* next = pindex->lastAlgoBlocks[algo];
        pindex = (next == pindex) ? pindex->pprev : next;
    }

    return nullptr;
}

uint256 GetPoWAlgoHash(const CBlockHeader& block)
{
    return block.GetPoWAlgoHash(Params().GetConsensus());
}
