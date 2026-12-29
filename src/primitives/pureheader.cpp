// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2022 The Bitcoin Core developers
// Copyright (c) 2014-2026 The DigiByte-II Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <primitives/pureheader.h>

#include <arith_uint256.h>
#include <consensus/params.h>
#include <crypto/common.h>
#include <crypto/hashgroestl.h>
#include <crypto/hashodo.h>
#include <crypto/hashqubit.h>
#include <crypto/hashskein.h>
#include <crypto/scrypt.h>
#include <hash.h>
#include <streams.h>
#include <algorithm>
#include <cctype>

uint256 CPureBlockHeader::GetHash() const
{
    return (CHashWriter{PROTOCOL_VERSION} << *this).GetHash();
}

uint256 CPureBlockHeader::GetScryptHash() const
{
    uint256 thash;
    DataStream ss{};
    ss << *this;
    scrypt_1024_1_1_256(reinterpret_cast<const char*>(ss.data()), reinterpret_cast<char*>(thash.data()));
    return thash;
}

int CPureBlockHeader::GetAlgo() const
{
    switch (nVersion & BLOCK_VERSION_ALGO)
    {
        case BLOCK_VERSION_SCRYPT:
            return ALGO_SCRYPT;
        case BLOCK_VERSION_SHA256D:
            return ALGO_SHA256D;
        case BLOCK_VERSION_GROESTL:
            return ALGO_GROESTL;
        case BLOCK_VERSION_SKEIN:
            return ALGO_SKEIN;
        case BLOCK_VERSION_QUBIT:
            return ALGO_QUBIT;
        case BLOCK_VERSION_ODO:
            return ALGO_ODO;
    }
    return ALGO_UNKNOWN;
}

uint32_t OdoKey(const Consensus::Params& params, uint32_t nTime)
{
    uint32_t nShapechangeInterval = params.nOdoShapechangeInterval;
    return nTime - nTime % nShapechangeInterval;
}

uint256 CPureBlockHeader::GetPoWAlgoHash(const Consensus::Params& params) const
{
    switch (GetAlgo())
    {
        case ALGO_SHA256D:
            return GetHash();
        case ALGO_SCRYPT:
            return GetScryptHash();
        case ALGO_GROESTL:
        {
            DataStream ss{};
            ss << *this;
            return HashGroestl(ss.begin(), ss.end());
        }
        case ALGO_SKEIN:
        {
            DataStream ss{};
            ss << *this;
            return HashSkein(ss.begin(), ss.end());
        }
        case ALGO_QUBIT:
        {
            DataStream ss{};
            ss << *this;
            return HashQubit(ss.begin(), ss.end());
        }
        case ALGO_ODO:
        {
            uint32_t key = OdoKey(params, nTime);
            DataStream ss{};
            ss << *this;
            return HashOdo(ss.begin(), ss.end(), key);
        }
        case ALGO_UNKNOWN:
            return ArithToUint256(~arith_uint256(0));
    }
    assert(false);
    return GetHash();
}

void CPureBlockHeader::SetBaseVersion(int32_t nBaseVersion, int32_t nChainId)
{
    assert(nBaseVersion >= 1 && nBaseVersion < VERSION_AUXPOW);
    assert(!IsAuxpow());
    nVersion = nBaseVersion | (nChainId * VERSION_CHAIN_START);
}

std::string GetAlgoName(int Algo)
{
    switch (Algo)
    {
        case ALGO_SHA256D:
            return std::string("sha256d");
        case ALGO_SCRYPT:
            return std::string("scrypt");
        case ALGO_GROESTL:
            return std::string("groestl");
        case ALGO_SKEIN:
            return std::string("skein");
        case ALGO_QUBIT:
            return std::string("qubit");
        case ALGO_ODO:
            return std::string("odo");
    }
    return std::string("unknown");
}

int GetAlgoByName(std::string strAlgo, int fallback)
{
    std::transform(strAlgo.begin(), strAlgo.end(), strAlgo.begin(), ::tolower);
    if (strAlgo == "sha" || strAlgo == "sha256" || strAlgo == "sha256d")
        return ALGO_SHA256D;
    else if (strAlgo == "scrypt")
        return ALGO_SCRYPT;
    else if (strAlgo == "groestl" || strAlgo == "groestlsha2")
        return ALGO_GROESTL;
    else if (strAlgo == "skein" || strAlgo == "skeinsha2")
        return ALGO_SKEIN;
    else if (strAlgo == "q2c" || strAlgo == "qubit")
        return ALGO_QUBIT;
    else if (strAlgo == "odo" || strAlgo == "odosha3")
        return ALGO_ODO;
    else
        return fallback;
}
