<p><img src="https://raw.githubusercontent.com/b0rg-collective/digibyte-ii/main/dgb2-logo.png" alt="DigiByte-II (DGB2) logo" width="120"></p>

## DigiByte-II Core v8.26.6 — Community SHA-256 & Scrypt AuxPoW Upgrade

This is a **community maintenance release** from [b0rg-collective/digibyte-ii](https://github.com/b0rg-collective/digibyte-ii), maintained by **B0RG Collective**. It builds on DigiByte-II Core `v8.26.5` (commit `974373c`) from [DigiByte-II-Dev/DigiByte-II-Core](https://github.com/DigiByte-II-Dev/DigiByte-II-Core). It is not an official release of the original DigiByte-II developer or of the DigiByte project.

Website: https://b0rgcoin.com/dgb2/
Live block explorer: https://dgb2-explorer.shed-p00l.com/

Secondary block explorer (Shears Mining): https://dgb2-explorer.shears.co.uk/

### What changed since v8.26.5

- **Scrypt added as a second mining algorithm:** From mainnet block **117,900**, DGB2 accepts both SHA-256 and Scrypt blocks. Each algorithm has its own difficulty.
- **AuxPoW merged mining for SHA-256 and Scrypt:** From the same block, pools can merge-mine DGB2 under SHA-256 parents (BTC, BCH, DGB) or Scrypt parents (LTC, DOGE, LC2). The AuxPoW implementation is ported from Namecoin Core `nc26.0`.
- **Standalone SHA-256 unchanged:** Plain SHA-256 blocks remain valid before and after activation, on their own or through `getblocktemplate` and `submitblock`.
- **New working seeds:** Replaced the old `seed01.dgb2.org` and `seed02.dgb2.org` mainnet DNS seeds with `stratum.shears.co.uk` and `dgb2-seed.shed-p00l.com`.
- **New checkpoints:** Added verified checkpoints through height 117,000.
- **Bug fix:** Fixed an infinite loop in `GetLastBlockIndexForAlgoFast()` and aligned the testnet and regtest multi-algorithm difficulty setting with mainnet.
- **New logo:** Added the new DigiByte-blue B0RG-style DGB2 logo to the desktop wallet and release packages.

### Consensus parameters

| Parameter | Value |
| --- | --- |
| Version | `v8.26.6` |
| AuxPoW chain ID | `3426` (`0x0D62`) |
| `VERSION_AUXPOW` | `0x100` (bit 8) |
| SHA-256 AuxPoW block version | `0x0D620302` |
| Scrypt AuxPoW block version | `0x0D620102` |
| Mainnet Scrypt and AuxPoW activation height | **117,900** |
| Testnet / regtest activation height | `20` |
| Target block time | 60 seconds |
| Max supply | 21,000,000,000 DGB2 |
| Mainnet P2P / RPC ports | `22024` / `24022` |

Standalone SHA-256 blocks remain valid before and after activation. Standalone Scrypt blocks are valid from **117,900**. Scrypt and AuxPoW blocks are rejected before that height. Groestl, Skein, Qubit and Odo remain disabled.

### Network, checkpoints and seeds

Mainnet DNS seeds: `stratum.shears.co.uk` and `dgb2-seed.shed-p00l.com`.

| Height | Checkpoint block hash |
| --- | --- |
| 0 | `0000020cd465d0fe0fe7eba5993b1cadfc059fb33d0dac696ca68d6d846bfee5` |
| 10,000 | `00000000000003bd2bf2a14d826fc8a85cef0dbabc6a1473e6f16238552b6443` |
| 50,000 | `00000000000003c6ffd8d647c02ec5e41ece36327025ed0836c0c3e26e90e959` |
| 100,000 | `000000000000043dbaec26f35b726dbe9671a9c206877ac7a461f89f89dce9d5` |
| 117,000 | `0000000000000bc72f40a3868158877adfa46a94b421353cbb64b92f012f11af` |

### Wallet compatibility

- Existing DigiByte-II addresses are unchanged, including native SegWit bech32 `dgb2` addresses (`dgb21...`).
- Keys, the genesis block, block history, the supply schedule and existing deposit and withdrawal RPCs are preserved.
- Existing `wallet.dat` files continue to work.
- No reindex and no address migration are required.
- Default data directory: `%APPDATA%\DigiByte-II` (Windows), `~/.digibyte-ii` (Linux). Configuration file: `digibyte-ii.conf`.

### Pool, explorer and exchange upgrade notes

- **Standalone SHA-256 pools:** After replacing the node binary, existing `getblocktemplate` / `submitblock` mining continues unchanged. Pools using standalone DGB2 SHA-256 blocks as a parent chain can also continue.
- **Merge-mining pools:** Use AuxPoW chain ID `3426` (`0x0D62`).
  - SHA-256 parent: `createauxblock "<dgb2_address>" "sha256d"`
  - Scrypt parent: `createauxblock "<dgb2_address>" "scrypt"`
  - Submit: `submitauxblock "<hash>" "<auxpow_hex>"`
  - `getauxblock` uses `-miningalgo` (default `sha256d`).
  - A single node can serve SHA-256 and Scrypt merge-mining pools simultaneously.
- **Explorers:** Verbose `getblock` adds an optional `auxpow` object for AuxPoW blocks with `chainid`, `parentblockhash` and `parentpowhash`. `pow_algo` names the algorithm, and `pow_hash` is the parent proof-of-work hash for AuxPoW blocks. Pools should check that their software works with this format before enabling merge mining.
- **Exchanges:** Back up the wallet, stop v8.26.5, replace the binary with v8.26.6, and restart. No deposit address changes are required.

### Upgrade requirement

This release is a **hard fork at height 117,900**. Every node, pool, explorer, exchange and wallet should upgrade to `v8.26.6` before height **117,900**.

- The height is about 720 blocks after release: 12 hours at the 60-second target block time. Recent blocks have been slower than the target, so the actual time may be longer. Activation depends only on block height.
- Nodes left on `v8.26.5` or older will reject the first Scrypt or AuxPoW block after activation and split off onto a separate chain.
- Back up your wallet before upgrading. Verify the running version with `digibyte-iicli getnetworkinfo` (`/DigiByte-II:8.26.6/`).

### Tests (PASSED)

- **Live mainnet:** v8.26.6 connected to a live v8.26.5 mainnet peer, validated all 117,097 headers available at test time, passed all five checkpoints through 117,000, and synced the first 20,612 full blocks without validation errors.
- **Regtest before activation (heights 1–19):** 19 standalone SHA-256 blocks were accepted. Standalone Scrypt and AuxPoW requests for both algorithms were rejected.
- **Regtest after activation (heights 20–30):** SHA-256 AuxPoW, Scrypt AuxPoW, standalone SHA-256, standalone Scrypt and `getauxblock` blocks were accepted, including six alternating AuxPoW blocks. A corrupted merkle root, a parent with the AuxPoW bit set, and the disabled algorithms were rejected.
- **Peer sync:** A second v8.26.6 node synced all 30 blocks over P2P, including AuxPoW headers, reached the same best block, and reloaded cleanly from disk.
- **Testnet difficulty:** Mining 20 fast SHA-256 blocks raised SHA-256 difficulty 7.45×, while Scrypt started and produced a block at its own independent difficulty.
- **Wallet compatibility:** A SQLite wallet created by unmodified v8.26.5 loaded in v8.26.6 and generated valid addresses.

### Downloads

- **Linux x86_64 (Portable):** `dgb2-v8.26.6-linux-x86_64-portable.tgz` — statically linked dependencies except for the C library; requires **glibc 2.29 or newer** (for example Ubuntu 20.04+ or Debian 11+). Contains `digibyte-iid`, `digibyte-iicli`, `digibyte-iitx`, `dgb2-logo-256.png`, `README.md` and `COPYING`. No desktop wallet.
- **Windows x86_64:** `dgb2-v8.26.6-win64.zip` — contains `digibyte-ii-qt.exe` (Qt5 GUI wallet), `digibyte-iid.exe`, `digibyte-iicli.exe`, `digibyte-iitx.exe`, the DGB2 logo and icon, `README.md` and `COPYING`.

### SHA256 checksums

```
40838f5a2cd51ac7d49ec7cce5f85e2b6900e2395c0aee8dbd045dc53f67f644  dgb2-v8.26.6-linux-x86_64-portable/digibyte-iid
3e83fa5253501e8a1c9f9c45eb2f424a75849c173ed1a7745168133b89da5732  dgb2-v8.26.6-linux-x86_64-portable/digibyte-iicli
a255d22476266e965ac66e03fb3152a5e499c3982e2b93f9fa7d683b40670b5f  dgb2-v8.26.6-linux-x86_64-portable/digibyte-iitx
c3e51be6ec24664b3c295ca3378661594a17bc05cb32458ad3c2c719693cc9db  dgb2-v8.26.6-linux-x86_64-portable.tgz
8ab95bad725ab9db0bf87a5545e5b549a17971c74e7505edb5c25ce585a88a50  dgb2-v8.26.6-win64/digibyte-iid.exe
ab9b41ffe4abab29d34301171c7be95886ba14205c9004624b96decec0c10cc9  dgb2-v8.26.6-win64/digibyte-iicli.exe
02cbf14dec2f0da1e574fbf99e149eb5cd70676a4f63cc8bc11c2afa5998f138  dgb2-v8.26.6-win64/digibyte-iitx.exe
19e63c64577c195018317f680efad0bf2ae9051f7b8ee0f299a84d70e4b88ae8  dgb2-v8.26.6-win64/digibyte-ii-qt.exe
0f3884b2329235acc414b3e0768be270ec02169c60effd9b743faa7b5901fc28  dgb2-v8.26.6-win64.zip
d67fe4a397fc8fac6c95ef067114482804f55003777e57be7284615b17a18680  dgb2-logo-256.png
83dc46ad5b1253d70b81feffa994d3e29000d17b1d3c5cada589be9eb4af776e  dgb2-logo.ico
```

### Attribution

The original DigiByte-II developer, who created DigiByte-II; DigiByte Core developers; Bitcoin Core developers; and Namecoin Core developers for the AuxPoW implementation. Community maintenance of `v8.26.6` by B0RG Collective.

Licensed under the MIT license.

