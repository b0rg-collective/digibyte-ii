// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2014 The Bitcoin developers
// Copyright (c) 2014-2021 Daniel Kraft
// Copyright (c) 2026 The DigiByte-II Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef DIGIBYTE_AUXPOW_H
#define DIGIBYTE_AUXPOW_H

#include <consensus/params.h>
#include <primitives/pureheader.h>
#include <primitives/transaction.h>
#include <serialize.h>
#include <uint256.h>

#include <cassert>
#include <memory>
#include <vector>

class CBlock;
class CBlockHeader;
class CBlockIndex;
class Chainstate;
class UniValue;

/** Header for merge-mining data in the coinbase. */
static const unsigned char pchMergedMiningHeader[] = { 0xfa, 0xbe, 'm', 'm' };

/**
 * Data for merge-mining AuxPoW. Links the child DGB2 block header to a parent
 * block header (SHA-256 or Scrypt) whose PoW satisfies DGB2's per-algo target.
 */
class CAuxPow
{
private:
    /** The parent block's coinbase transaction. */
    CTransactionRef coinbaseTx;

    /** The Merkle branch of the coinbase tx to the parent block's root. */
    std::vector<uint256> vMerkleBranch;

    /** The merkle branch connecting the aux block to our coinbase. */
    std::vector<uint256> vChainMerkleBranch;

    /** Merkle tree index of the aux block header in the coinbase. */
    int nChainIndex{0};

    /** Parent block header (on which the real PoW is done). */
    CPureBlockHeader parentBlock;

    static uint256 CheckMerkleBranch(uint256 hash,
                                     const std::vector<uint256>& vMerkleBranch,
                                     int nIndex);

    friend UniValue AuxpowToJSON(const CAuxPow& auxpow, bool verbose,
                                 Chainstate& active_chainstate);

public:
    inline explicit CAuxPow(CTransactionRef&& txIn)
        : coinbaseTx(std::move(txIn))
    {}

    CAuxPow() = default;

    CAuxPow(CAuxPow&&) = default;
    CAuxPow& operator=(CAuxPow&&) = default;

    CAuxPow(const CAuxPow&) = delete;
    void operator=(const CAuxPow&) = delete;

    SERIALIZE_METHODS(CAuxPow, obj)
    {
        uint256 hashBlock;
        int nIndex = 0;

        READWRITE(obj.coinbaseTx, hashBlock, obj.vMerkleBranch, nIndex);
        READWRITE(obj.vChainMerkleBranch, obj.nChainIndex, obj.parentBlock);
    }

    bool check(const uint256& hashAuxBlock, int nChainId,
               const Consensus::Params& params) const;

    inline uint256 getParentBlockHash() const
    {
        return parentBlock.GetHash();
    }

    /**
     * Returns the parent block's PoW hash using the child block's algorithm
     * (SHA-256d for ALGO_SHA256D, Scrypt for ALGO_SCRYPT).
     */
    uint256 getParentBlockPoWHash(int algo) const;

    inline const CPureBlockHeader& getParentBlock() const
    {
        return parentBlock;
    }

    static int getExpectedIndex(uint32_t nNonce, int nChainId, unsigned h);

    static std::unique_ptr<CAuxPow> createAuxPow(const CPureBlockHeader& header);

    static CPureBlockHeader& initAuxPow(CBlockHeader& header);
};

#endif // DIGIBYTE_AUXPOW_H
