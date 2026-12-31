// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2022 The Bitcoin Core developers
// Copyright (c) 2014-2025 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#include <chain.h>
#include <chainparams.h>
#include <node/blockstorage.h>
#include <validation.h>
#include <tinyformat.h>
#include <util/chaintype.h>
#include <util/time.h>
#include <logging.h>

/**
 * CBlockIndex default constructor
 */
CBlockIndex::CBlockIndex()
{
    for (unsigned i = 0; i < NUM_ALGOS_IMPL; i++) {
        lastAlgoBlocks[i] = nullptr;
    }
    for (unsigned i = 0; i < 4; i++) {
        lastLaneBlocks[i] = nullptr;
    }
}

/**
 * CBlockIndex constructor that copies from a block header.
 * We can safely call LogPrintf here because we are in a .cpp file that includes logging.
 */
CBlockIndex::CBlockIndex(const CBlockHeader& block)
    : nVersion(block.nVersion),
      hashMerkleRoot(block.hashMerkleRoot),
      nTime(block.nTime),
      nBits(block.nBits),
      nNonce(block.nNonce)
{
    // Initialize lastAlgoBlocks to null.
    for (unsigned i = 0; i < NUM_ALGOS_IMPL; i++) {
        lastAlgoBlocks[i] = nullptr;
    }

    // Determine raw algo index from version bits:
    int rawAlgo = block.GetAlgo(); // This returns ALGO_UNKNOWN if it doesn't match recognized bits
    for (unsigned i = 0; i < 4; i++) {
        lastLaneBlocks[i] = nullptr;
    }
    if (rawAlgo >= 0 && rawAlgo < NUM_ALGOS_IMPL) {
        lastAlgoBlocks[rawAlgo] = this;
        const int laneIdx = GetLaneIndex(rawAlgo, block.IsAuxpow());
        if (laneIdx >= 0) lastLaneBlocks[laneIdx] = this;
    } else {
        // We can log this occurrence:
        LogPrintf("CBlockIndex ctor: ALGO_UNKNOWN in block version=0x%08x\n", block.nVersion);
    }
}

CBlockHeader CBlockIndex::GetBlockHeader(const node::BlockManager& blockman) const
{
    CBlockHeader block;
    block.nVersion = nVersion;

    if (block.IsAuxpow())
    {
        blockman.ReadBlockHeaderFromDisk(block, *this);
        return block;
    }

    if (pprev)
        block.hashPrevBlock = pprev->GetBlockHash();
    block.hashMerkleRoot = hashMerkleRoot;
    block.nTime = nTime;
    block.nBits = nBits;
    block.nNonce = nNonce;
    return block;
}

std::string CBlockFileInfo::ToString() const
{
    return strprintf("CBlockFileInfo(blocks=%u, size=%u, heights=%u...%u, time=%s...%s)", nBlocks, nSize, nHeightFirst, nHeightLast, FormatISO8601Date(nTimeFirst), FormatISO8601Date(nTimeLast));
}

std::string CBlockIndex::ToString() const
{
    return strprintf("CBlockIndex(pprev=%p, nHeight=%d, merkle=%s, hashBlock=%s)",
                     pprev, nHeight, hashMerkleRoot.ToString(), GetBlockHash().ToString());
}

void CChain::SetTip(CBlockIndex& block) {
    CBlockIndex* pindex = &block;
    vChain.resize(pindex->nHeight + 1);
    while (pindex && vChain[pindex->nHeight] != pindex) {
        vChain[pindex->nHeight] = pindex;
        pindex = pindex->pprev;
    }
}

std::vector<uint256> LocatorEntries(const CBlockIndex* index)
{
    int step = 1;
    std::vector<uint256> have;
    if (index == nullptr) return have;

    have.reserve(32);
    while (index) {
        have.emplace_back(index->GetBlockHash());
        if (index->nHeight == 0) break;
        // Exponentially larger steps back, plus the genesis block.
        int height = std::max(index->nHeight - step, 0);
        // Use skiplist.
        index = index->GetAncestor(height);
        if (have.size() > 10) step *= 2;
    }
    return have;
}

CBlockLocator GetLocator(const CBlockIndex* index)
{
    return CBlockLocator{LocatorEntries(index)};
}

CBlockLocator CChain::GetLocator() const
{
    return ::GetLocator(Tip());
}

const CBlockIndex *CChain::FindFork(const CBlockIndex *pindex) const {
    if (pindex == nullptr) {
        return nullptr;
    }
    if (pindex->nHeight > Height())
        pindex = pindex->GetAncestor(Height());
    while (pindex && !Contains(pindex))
        pindex = pindex->pprev;
    return pindex;
}

CBlockIndex* CChain::FindEarliestAtLeast(int64_t nTime, int height) const
{
    std::pair<int64_t, int> blockparams = std::make_pair(nTime, height);
    std::vector<CBlockIndex*>::const_iterator lower = std::lower_bound(vChain.begin(), vChain.end(), blockparams,
        [](CBlockIndex* pBlock, const std::pair<int64_t, int>& blockparams) -> bool { return pBlock->GetBlockTimeMax() < blockparams.first || pBlock->nHeight < blockparams.second; });
    return (lower == vChain.end() ? nullptr : *lower);
}

/**
 * Return recognized mining algo for this block.
 *
 * For chains that historically started as scrypt-only, blocks below
 * consensus.multiAlgoDiffChangeTarget are treated as ALGO_SCRYPT.
 * For launch profiles with multiAlgoDiffChangeTarget == 0, algo is read from
 * version bits from genesis onward.
 */
int CBlockIndex::GetAlgo() const
{
    const auto& consensus = Params().GetConsensus();

    // For blocks below the configured multi-algo activation height,
    // return the legacy single-algo value.
    if (nHeight < consensus.multiAlgoDiffChangeTarget) {
        return ALGO_SCRYPT;
    }

    // Otherwise, parse from version bits:
    switch (nVersion & BLOCK_VERSION_ALGO) {
        case BLOCK_VERSION_SCRYPT:   return ALGO_SCRYPT;
        case BLOCK_VERSION_SHA256D:  return ALGO_SHA256D;
        case BLOCK_VERSION_GROESTL:  return ALGO_GROESTL;
        case BLOCK_VERSION_SKEIN:    return ALGO_SKEIN;
        case BLOCK_VERSION_QUBIT:    return ALGO_QUBIT;
        case BLOCK_VERSION_ODO:      return ALGO_ODO;
    }

    // If still not recognized:
    LogPrintf("Warning: block at height=%d has unrecognized nVersion=0x%08x\n", nHeight, nVersion);
    return ALGO_UNKNOWN;
}

// Helper function that uses consensus parameters to determine algorithm correctly for any chain
int GetAlgoForBlockIndex(const CBlockIndex* blockindex, const Consensus::Params& consensus)
{
    if (!blockindex) {
        return consensus.multiAlgoDiffChangeTarget == 0 ? ALGO_SHA256D : ALGO_SCRYPT;
    }
    
    // For blocks below the multi-algo height, always return ALGO_SCRYPT
    if (blockindex->nHeight < consensus.multiAlgoDiffChangeTarget) {
        return ALGO_SCRYPT;
    }

    // Otherwise, parse from version bits:
    switch (blockindex->nVersion & BLOCK_VERSION_ALGO) {
        case BLOCK_VERSION_SCRYPT:   return ALGO_SCRYPT;
        case BLOCK_VERSION_SHA256D:  return ALGO_SHA256D;
        case BLOCK_VERSION_GROESTL:  return ALGO_GROESTL;
        case BLOCK_VERSION_SKEIN:    return ALGO_SKEIN;
        case BLOCK_VERSION_QUBIT:    return ALGO_QUBIT;
        case BLOCK_VERSION_ODO:      return ALGO_ODO;
    }
    // If still not recognized:
    LogPrintf("Warning: block at height=%d has unrecognized nVersion=0x%08x\n", blockindex->nHeight, blockindex->nVersion);
    return ALGO_UNKNOWN;
}


/** Turn the lowest '1' bit in the binary representation of a number into '0'. */
int static inline InvertLowestOne(int n) { return n & (n - 1); }

/** Compute what height to jump back to with the CBlockIndex::pskip pointer. */
int static inline GetSkipHeight(int height) {
    if (height < 2)
        return 0;

    return (height & 1)
         ? InvertLowestOne(InvertLowestOne(height - 1)) + 1
         : InvertLowestOne(height);
}

const CBlockIndex* CBlockIndex::GetAncestor(int height) const
{
    if (height > nHeight || height < 0) {
        return nullptr;
    }

    const CBlockIndex* pindexWalk = this;
    int heightWalk = nHeight;
    while (heightWalk > height) {
        int heightSkip = GetSkipHeight(heightWalk);
        int heightSkipPrev = GetSkipHeight(heightWalk - 1);
        if (pindexWalk->pskip != nullptr &&
            (heightSkip == height ||
             (heightSkip > height && !(heightSkipPrev < heightSkip - 2 &&
                                       heightSkipPrev >= height)))) {
            // Only follow pskip if pprev->pskip isn't better than pskip->pprev.
            pindexWalk = pindexWalk->pskip;
            heightWalk = heightSkip;
        } else {
            assert(pindexWalk->pprev);
            pindexWalk = pindexWalk->pprev;
            heightWalk--;
        }
    }
    return pindexWalk;
}

CBlockIndex* CBlockIndex::GetAncestor(int height)
{
    return const_cast<CBlockIndex*>(static_cast<const CBlockIndex*>(this)->GetAncestor(height));
}

void CBlockIndex::BuildSkip()
{
    if (pprev)
        pskip = pprev->GetAncestor(GetSkipHeight(nHeight));
}

int GetAlgoWorkFactor(int nHeight, int algo) 
{
    if (nHeight < Params().GetConsensus().multiAlgoDiffChangeTarget) {
        return 1;
    }

    switch (algo)
    {
        case ALGO_SHA256D:
            return 1;
        case ALGO_SCRYPT:
            return 1024 * 4; // etc...
        case ALGO_GROESTL:
            return 64 * 8;
        case ALGO_SKEIN:
            return 4 * 6;
        case ALGO_QUBIT:
            return 128 * 8;
        default:
            return 1;
    }
}

arith_uint256 GetBlockProofBase(const CBlockIndex& block)
{
    arith_uint256 bnTarget;
    bool fNegative;
    bool fOverflow;
    bnTarget.SetCompact(block.nBits, &fNegative, &fOverflow);
    if (fNegative || fOverflow || bnTarget == 0)
        return 0;

    // 2**256 / (bnTarget+1)
    return (~bnTarget / (bnTarget + 1)) + 1;
}

// Shears 2 Lanes (CLC2 32.0.1 cap fix, MIT license, credited to Shears Mining):
// Helper returning the solo-lane floor nBits used to cap merge-mined chainwork for SHA-256D & Scrypt.
static uint32_t GetSoloLaneCapBits(const Consensus::Params& params, int nHeight, int algo)
{
    if (!params.IsLanesActive(nHeight)) return 0;
    if (algo == ALGO_SHA256D) {
        if (params.fPowAllowMinDifficultyBlocks && params.nTestNBits != 0 && nHeight >= params.nTestNBitsHeight) {
            return params.nTestNBits;
        }
        return params.nSoloFloorBits;
    }
    if (algo == ALGO_SCRYPT) {
        if (params.fPowAllowMinDifficultyBlocks && params.nTestNBits != 0 && nHeight >= params.nTestNBitsHeight) {
            return params.nTestScryptNBits != 0 ? params.nTestScryptNBits : params.nTestNBits;
        }
        return params.nScryptSoloFloorBits;
    }
    return 0;
}

arith_uint256 GetBlockProof(const CBlockIndex& block)
{
    CBlockHeader header(block.GetPureHeader());
    int nHeight = block.nHeight;
    const Consensus::Params& params = Params().GetConsensus();
    const int blockAlgo = header.GetAlgo();

    if (nHeight < params.workComputationChangeTarget) {
        arith_uint256 bnBlockWork = GetBlockProofBase(block);
        // Shears 2 Lanes (CLC2 32.0.1): a merge-mined block (SHA-256D or Scrypt) never counts for
        // more chainwork than one block at its algo's solo-lane floor difficulty, so a high-difficulty
        // merge-mined block built on an older tip cannot wipe out a run of solo blocks.
        const uint32_t capBits = GetSoloLaneCapBits(params, nHeight, blockAlgo);
        if (capBits != 0 && block.IsAuxpow() && nHeight < params.nV82612ForkHeight) {
            arith_uint256 bnCapTarget;
            bool fNeg{false}, fOvf{false};
            bnCapTarget.SetCompact(capBits, &fNeg, &fOvf);
            if (!fNeg && !fOvf && bnCapTarget > 0) {
                const arith_uint256 bnCapWork = (~bnCapTarget / (bnCapTarget + 1)) + 1;
                if (bnBlockWork > bnCapWork) bnBlockWork = bnCapWork;
            }
        }
        uint32_t nAlgoWork = GetAlgoWorkFactor(nHeight, blockAlgo);
        return bnBlockWork * nAlgoWork;
    } else {
        // Compute the geometric mean across all active algos
        arith_uint256 bnAvgTarget(1);
        int nActiveAlgos = 0;
        if (nHeight >= params.nV82612ForkHeight) {
            for (int a = 0; a < NUM_ALGOS_IMPL; ++a) {
                if (IsAlgoActive(block.pprev, params, a)) ++nActiveAlgos;
            }
        }
        const int nRootAlgos = (nHeight >= params.nV82612ForkHeight && nActiveAlgos > 0) ? nActiveAlgos : NUM_ALGOS;

        for (int i = 0; i < NUM_ALGOS_IMPL; i++) {
            if (!IsAlgoActive(block.pprev, params, i))
                continue;
            unsigned int nBits = GetNextWorkRequired(block.pprev, &header, params, i);
            arith_uint256 bnTarget;
            bool fNegative;
            bool fOverflow;
            bnTarget.SetCompact(nBits, &fNegative, &fOverflow);
            if (fNegative || fOverflow || bnTarget == 0)
                return 0;
            // Shears 2 Lanes (CLC2 32.0.1 cap fix for DigiByte V4 geometric-mean work):
            // prevent a high-difficulty merge-mined block from inflating geometric-mean work.
            const uint32_t capBits = GetSoloLaneCapBits(params, nHeight, i);
            if (capBits != 0 && header.IsAuxpow() && nHeight < params.nV82612ForkHeight) {
                arith_uint256 bnCapTarget;
                bool fNeg{false}, fOvf{false};
                bnCapTarget.SetCompact(capBits, &fNeg, &fOvf);
                if (!fNeg && !fOvf && bnCapTarget > 0 && bnTarget < bnCapTarget) {
                    bnTarget = bnCapTarget;
                }
            }
            // Instead of multiplying them all together and then taking the
            // nth root at the end, take the roots individually then multiply so
            // that all intermediate values fit in 256-bit integers.
            bnAvgTarget *= bnTarget.ApproxNthRoot(nRootAlgos);
        }
        arith_uint256 bnRes = (~bnAvgTarget / (bnAvgTarget + 1)) + 1;
        // scale
        bnRes <<= 7;
        return bnRes;
    }
}

arith_uint256 GetBlockProof(const CBlockIndex& block, int algo)
{
    CBlockHeader header(block.GetPureHeader());
    int nHeight = block.nHeight;
    const Consensus::Params& params = Params().GetConsensus();

    if (nHeight < params.workComputationChangeTarget) {
        arith_uint256 bnBlockWork = GetBlockProofBase(block);
        uint32_t nAlgoWork = GetAlgoWorkFactor(nHeight, header.GetAlgo());
        return bnBlockWork * nAlgoWork;
    } else {
        if (!IsAlgoActive(block.pprev, params, algo))
            return 0;
        unsigned int nBits = GetNextWorkRequired(block.pprev, &header, params, algo);
        arith_uint256 bnTarget;
        bool fNegative;
        bool fOverflow;
        bnTarget.SetCompact(nBits, &fNegative, &fOverflow);
        if (fNegative || fOverflow || bnTarget == 0)
            return 0;
        return (~bnTarget / (bnTarget + 1)) + 1;
    }
}

int64_t GetBlockProofEquivalentTime(const CBlockIndex& to, const CBlockIndex& from,
                                    const CBlockIndex& tip, const Consensus::Params& params)
{
    arith_uint256 r;
    int sign = 1;
    if (to.nChainWork > from.nChainWork) {
        r = to.nChainWork - from.nChainWork;
    } else {
        r = from.nChainWork - to.nChainWork;
        sign = -1;
    }
    r = r * arith_uint256(params.nPowTargetSpacing) / GetBlockProof(tip);
    if (r.bits() > 63) {
        return sign * std::numeric_limits<int64_t>::max();
    }
    return sign * int64_t(r.GetLow64());
}

const CBlockIndex* LastCommonAncestor(const CBlockIndex* pa, const CBlockIndex* pb)
{
    if (pa->nHeight > pb->nHeight) {
        pa = pa->GetAncestor(pb->nHeight);
    } else if (pb->nHeight > pa->nHeight) {
        pb = pb->GetAncestor(pa->nHeight);
    }

    while (pa != pb && pa && pb) {
        pa = pa->pprev;
        pb = pb->pprev;
    }

    // Eventually all chain branches meet at the genesis block.
    assert(pa == pb);
    return pa;
}
