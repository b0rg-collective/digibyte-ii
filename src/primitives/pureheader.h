// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2022 The Bitcoin Core developers
// Copyright (c) 2014-2026 The DigiByte-II Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef DIGIBYTE_PRIMITIVES_PUREHEADER_H
#define DIGIBYTE_PRIMITIVES_PUREHEADER_H

#include <serialize.h>
#include <uint256.h>
#include <util/time.h>

#include <cassert>
#include <string>

namespace Consensus { struct Params; }

enum {
    ALGO_UNKNOWN = -1,
    ALGO_SHA256D  = 0,
    ALGO_SCRYPT   = 1,
    ALGO_GROESTL  = 2,
    ALGO_SKEIN    = 3,
    ALGO_QUBIT    = 4,
    //ALGO_EQUIHASH = 5,
    //ALGO_ETHASH   = 6,
    ALGO_ODO      = 7,
    NUM_ALGOS_IMPL
};

const int NUM_ALGOS = 5;

enum {
    // primary version
    BLOCK_VERSION_DEFAULT        = 2,

    // auxpow flag (bit 8, 0x0100)
    BLOCK_VERSION_AUXPOW         = (1 << 8),

    // algo (bits 9..11, 0x0E00; bit 8 is reserved for AuxPoW)
    BLOCK_VERSION_ALGO           = (14 << 8),
    BLOCK_VERSION_SCRYPT         = (0 << 8),
    BLOCK_VERSION_SHA256D        = (2 << 8),
    BLOCK_VERSION_GROESTL        = (4 << 8),
    BLOCK_VERSION_SKEIN          = (6 << 8),
    BLOCK_VERSION_QUBIT          = (8 << 8),
    //BLOCK_VERSION_EQUIHASH       = (10 << 8),
    //BLOCK_VERSION_ETHASH         = (12 << 8),
    BLOCK_VERSION_ODO            = (14 << 8),
};

std::string GetAlgoName(int Algo);

int GetAlgoByName(std::string strAlgo, int fallback);

inline int GetVersionForAlgo(int algo)
{
    switch(algo)
    {
        case ALGO_SHA256D:
            return BLOCK_VERSION_SHA256D;
        case ALGO_SCRYPT:
            return BLOCK_VERSION_SCRYPT;
        case ALGO_GROESTL:
            return BLOCK_VERSION_GROESTL;
        case ALGO_SKEIN:
            return BLOCK_VERSION_SKEIN;
        case ALGO_QUBIT:
            return BLOCK_VERSION_QUBIT;
        case ALGO_ODO:
            return BLOCK_VERSION_ODO;
        default:
            assert(false);
            return 0;
    }
}

uint32_t OdoKey(const Consensus::Params& params, uint32_t nTime);

/**
 * A block header without auxpow information (the pure 80-byte header).
 * Breaks the cyclic dependency between CAuxPow and CBlockHeader.
 */
class CPureBlockHeader
{
public:
    /* Modifiers to the version. */
    static constexpr int32_t VERSION_AUXPOW = BLOCK_VERSION_AUXPOW;

    /** Bits above are reserved for the auxpow chain ID. */
    static constexpr int32_t VERSION_CHAIN_START = (1 << 16);

    // header
    int32_t nVersion;
    uint256 hashPrevBlock;
    uint256 hashMerkleRoot;
    uint32_t nTime;
    uint32_t nBits;
    uint32_t nNonce;

    CPureBlockHeader()
    {
        SetNull();
    }

    SERIALIZE_METHODS(CPureBlockHeader, obj) { READWRITE(obj.nVersion, obj.hashPrevBlock, obj.hashMerkleRoot, obj.nTime, obj.nBits, obj.nNonce); }

    void SetNull()
    {
        nVersion = 0;
        hashPrevBlock.SetNull();
        hashMerkleRoot.SetNull();
        nTime = 0;
        nBits = 0;
        nNonce = 0;
    }

    bool IsNull() const
    {
        return (nBits == 0);
    }

    // Set Algo to use (preserving AuxPoW and ChainID bits)
    inline void SetAlgo(int algo)
    {
        nVersion = (nVersion & ~BLOCK_VERSION_ALGO) | GetVersionForAlgo(algo);
    }

    int GetAlgo() const;

    uint256 GetHash() const;

    uint256 GetScryptHash() const;

    uint256 GetPoWAlgoHash(const Consensus::Params& params) const;

    NodeSeconds Time() const
    {
        return NodeSeconds{std::chrono::seconds{nTime}};
    }

    int64_t GetBlockTime() const
    {
        return (int64_t)nTime;
    }

    inline int32_t GetBaseVersion() const
    {
        return GetBaseVersion(nVersion);
    }
    static inline int32_t GetBaseVersion(int32_t ver)
    {
        return ver % VERSION_AUXPOW;
    }

    void SetBaseVersion(int32_t nBaseVersion, int32_t nChainId);

    inline int32_t GetChainId() const
    {
        return nVersion / VERSION_CHAIN_START;
    }

    inline void SetChainId(int32_t chainId)
    {
        nVersion %= VERSION_CHAIN_START;
        nVersion |= chainId * VERSION_CHAIN_START;
    }

    inline bool IsAuxpow() const
    {
        return (nVersion & VERSION_AUXPOW) != 0;
    }

    inline void SetAuxpowVersion(bool auxpow)
    {
        if (auxpow)
            nVersion |= VERSION_AUXPOW;
        else
            nVersion &= ~VERSION_AUXPOW;
    }

    inline bool IsLegacy() const
    {
        return nVersion == 1;
    }
};

#endif // DIGIBYTE_PRIMITIVES_PUREHEADER_H
