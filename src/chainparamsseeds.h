#ifndef DIGIBYTE_CHAINPARAMSSEEDS_H
#define DIGIBYTE_CHAINPARAMSSEEDS_H
/**
 * List of fixed seed nodes for the One of None (1x0) network.
 * Each entry is a BIP155 serialized (networkID, addr, port) tuple.
 */
static const uint8_t chainparams_seed_main[] = {
    0x01,0x04,0xae,0x8a,0x47,0xcd,0x56,0x6c, // pool.shed-p00l.com:22124 (174.138.71.205, resolved 2026-12-30)
};
static const uint8_t chainparams_seed_test[] = {};

#endif // DIGIBYTE_CHAINPARAMSSEEDS_H
