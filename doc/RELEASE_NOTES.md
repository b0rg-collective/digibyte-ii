<p><img src="https://raw.githubusercontent.com/b0rg-collective/digibyte-ii/main/dgb2-logo.png" alt="DigiByte-II (DGB2) logo" width="120"></p>

## DigiByte-II Core v8.26.7 — Community SHA-256 & Scrypt AuxPoW Upgrade (Supersedes v8.26.6)

> **Important:** `v8.26.7` supersedes `v8.26.6`. **Do not run v8.26.6.** Activation has moved from block `117,900` to block **`119,500`**, with two consensus fixes before activation (reported during pre-activation review by Shears Mining):
> 1. **Realistic Scrypt starting difficulty:** Sets `consensus.initialTarget[ALGO_SCRYPT] = ~0 >> 40` (compact `0x1c00ffff`), sized for the initial merged-Scrypt hashrate. Details follow.
> 2. **Unchanged daily issuance (~150s chain blocks):** From block `119,500`, V2 per-algorithm target spacing doubles from 150s to **300s** (`nAveragingTargetTimespanAuxpow = 3000s`) so SHA-256 + Scrypt together maintain **~150s combined chain blocks** and the same daily issuance as today. SHA-256 difficulty retargets smoothly across the switch (clamped to V2's 20% max adjustment per block). If only SHA-256 is mined, the chain runs at ~300s until Scrypt hashrate joins.

### Scrypt starting difficulty

**Scrypt starting difficulty:** `consensus.initialTarget[ALGO_SCRYPT] = ArithToUint256(~arith_uint256(0) >> 40)`, compact `nBits = 0x1c00ffff`. This is about `2^40 ≈ 1.1 × 10^12` hashes per block, 2^20 = 1,048,576 times harder than `powLimit` (`~0 >> 20`), and applies to each of the first 10 Scrypt blocks.

- **Expected initial hashrate:** the pools expected to merge-mine DGB2 Scrypt at first provide about **1.2 GH/s** in total (range about 0.6–1.4 GH/s). At 1.2 GH/s, `2^40 / 1.2e9 ≈ 916 seconds`, about **15 minutes per block**. At 0.6 GH/s it is about **30 minutes per block**. The 10-block startup therefore takes about **2.5–5 hours**.
- **After the first 10 Scrypt blocks:** V2 adjusts toward the 300-second Scrypt target. The target can increase by up to 40% per adjustment (`nMaxAdjustDown = 40`), lowering difficulty by up to about 29% per adjustment (difficulty × 1/1.4).
- **Large outside pool:** if an outside pool joins with about 10–100 TH/s, V2 can raise difficulty by up to 25% per adjustment (`nMaxAdjustUp = 20`, target × 0.8). Reaching the 300-second target takes `log(H × 300 / 2^40) / log(1.25)`, about 36 adjustments at 10 TH/s and 46 at 100 TH/s, or roughly **40–50 blocks**, which limits the run of easier blocks.
- **Why not err high:** V2 holds `InitialDifficulty()` until 10 Scrypt blocks exist, so it cannot reduce a starting difficulty before then. A target that is too high can deadlock Scrypt: every one of the first 10 blocks must be found at that difficulty. The previously published value, `~0 >> 59`, was sized for 1.92 PH/s; at 1.2 GH/s it would take about 5,560 days (over 15 years) per block, so Scrypt would effectively never start. Starting closer to the actual initial hashrate avoids that deadlock.

This is a **community maintenance release** from [b0rg-collective/digibyte-ii](https://github.com/b0rg-collective/digibyte-ii), maintained by **B0RG Collective**. It builds on DigiByte-II Core `v8.26.5` (commit `974373c`) from [DigiByte-II-Dev/DigiByte-II-Core](https://github.com/DigiByte-II-Dev/DigiByte-II-Core). It is not an official release of the original DigiByte-II developer or of the DigiByte project.

Website: https://b0rgcoin.com/dgb2/
Live block explorer: https://dgb2-explorer.shed-p00l.com/

Secondary block explorer (Shears Mining): https://dgb2-explorer.shears.co.uk/

### What changed since v8.26.5

- **Scrypt added as a second mining algorithm:** From mainnet block **119,500**, DGB2 accepts both SHA-256 and Scrypt blocks. Each algorithm has its own difficulty.
- **AuxPoW merged mining for SHA-256 and Scrypt:** From the same block, pools can merge-mine DGB2 under SHA-256 parents (BTC, BCH, DGB) or Scrypt parents (LTC, DOGE, LC2). The AuxPoW implementation is ported from Namecoin Core `nc26.0`.
- **Standalone SHA-256 unchanged:** Plain SHA-256 blocks remain valid before and after activation, on their own or through `getblocktemplate` and `submitblock`.
- **New working seeds:** Replaced the old `seed01.dgb2.org` and `seed02.dgb2.org` mainnet DNS seeds with `stratum.shears.co.uk` and `dgb2-seed.shed-p00l.com`.
- **New checkpoints:** Added verified checkpoints through height 117,000.
- **Bug fix:** Fixed an infinite loop in `GetLastBlockIndexForAlgoFast()` and aligned the testnet and regtest multi-algorithm difficulty setting with mainnet.
- **New logo:** Added the new DigiByte-blue B0RG-style DGB2 logo to the desktop wallet and release packages.

### Consensus parameters

| Parameter | Value |
| --- | --- |
| Version | `v8.26.7` |
| AuxPoW chain ID | `3426` (`0x0D62`) |
| `VERSION_AUXPOW` | `0x100` (bit 8) |
| SHA-256 AuxPoW block version | `0x0D620302` |
| Scrypt AuxPoW block version | `0x0D620102` |
| Mainnet Scrypt and AuxPoW activation height | **119,500** |
| Testnet / regtest activation height | `20` |
| Target block time | 60 seconds |
| Max supply | 21,000,000,000 DGB2 |
| Mainnet P2P / RPC ports | `22024` / `24022` |

Standalone SHA-256 blocks remain valid before and after activation. Standalone Scrypt blocks are valid from **119,500**. Scrypt and AuxPoW blocks are rejected before that height. Groestl, Skein, Qubit and Odo remain disabled.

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
- **Exchanges:** Back up the wallet, stop v8.26.5, replace the binary with v8.26.7, and restart. No deposit address changes are required.

### Upgrade requirement

This release is a **hard fork at height 119,500**. Every node, pool, explorer, exchange and wallet should upgrade to `v8.26.7` before height **119,500**.

- The height is about 720 blocks after release: 12 hours at the 60-second target block time. Recent blocks have been slower than the target, so the actual time may be longer. Activation depends only on block height.
- Nodes left on `v8.26.5` or older will reject the first Scrypt or AuxPoW block after activation and split off onto a separate chain.
- Back up your wallet before upgrading. Verify the running version with `digibyte-iicli getnetworkinfo` (`/DigiByte-II:8.26.7/`).

### Tests (PASSED)

- **Live mainnet:** v8.26.7 connected to a live v8.26.5 mainnet peer, validated all 117,097 headers available at test time, passed all five checkpoints through 117,000, and synced the first 20,612 full blocks without validation errors.
- **Regtest before activation (heights 1–19):** 19 standalone SHA-256 blocks were accepted. Standalone Scrypt and AuxPoW requests for both algorithms were rejected.
- **Regtest after activation (heights 20–30):** SHA-256 AuxPoW, Scrypt AuxPoW, standalone SHA-256, standalone Scrypt and `getauxblock` blocks were accepted, including six alternating AuxPoW blocks. A corrupted merkle root, a parent with the AuxPoW bit set, and the disabled algorithms were rejected.
- **Peer sync:** A second v8.26.7 node synced all 30 blocks over P2P, including AuxPoW headers, reached the same best block, and reloaded cleanly from disk.
- **Testnet difficulty:** Mining 20 fast SHA-256 blocks raised SHA-256 difficulty 7.45×, while Scrypt started and produced a block at its own independent difficulty.
- **Wallet compatibility:** A SQLite wallet created by unmodified v8.26.5 loaded in v8.26.7 and generated valid addresses.

### Downloads

- **Linux x86_64 (Portable):** `dgb2-v8.26.7-linux-x86_64-portable.tgz` — statically linked dependencies except for the C library; requires **glibc 2.29 or newer** (for example Ubuntu 20.04+ or Debian 11+). Contains `digibyte-iid`, `digibyte-iicli`, `digibyte-iitx`, `dgb2-logo-256.png`, `README.md` and `COPYING`. No desktop wallet.
- **Windows x86_64:** `dgb2-v8.26.7-win64.zip` — contains `digibyte-ii-qt.exe` (Qt5 GUI wallet), `digibyte-iid.exe`, `digibyte-iicli.exe`, `digibyte-iitx.exe`, the DGB2 logo and icon, `README.md` and `COPYING`.

### SHA256 checksums

```
bac6efd8e8ada5fd3ae954e928da4ce92e346edd37287e8363d1ace5abd2216a  dgb2-v8.26.7-linux-x86_64-portable/digibyte-iid
38fddac1fc7373f679a9339a8c90ff8eea29e5121202eb746a10d7eaeaf084e4  dgb2-v8.26.7-linux-x86_64-portable/digibyte-iicli
1ac81fb311683b4d7a8a9f109b0b1689f7eeeebccb844a00dcc49639c334be3f  dgb2-v8.26.7-linux-x86_64-portable/digibyte-iitx
e4ef02376f44077fc14b558be7914d199d999e080553deea7b76a45db8462862  dgb2-v8.26.7-linux-x86_64-portable.tgz
b08d6b61b23dd5b5559e3d4512e33d04f4f99dda31047fcc82196a4453e73ac2  dgb2-v8.26.7-win64/digibyte-iid.exe
537f89f935d253858b94bb065095cce8e4c434207f2cfec8554c219d3f3fd81a  dgb2-v8.26.7-win64/digibyte-iicli.exe
45677d8930b054ad142f04c8ede994c036dbc24d27b6b760d9b90c43798168f2  dgb2-v8.26.7-win64/digibyte-iitx.exe
fc90dc31f53cc321ba58f4425824f1a08896ab0c298a342b32daffc01ae917ea  dgb2-v8.26.7-win64/digibyte-ii-qt.exe
4fc0c2c901b181624770baea4fb8eb354d4935fcdaf44eaa2409df252462e145  dgb2-v8.26.7-win64.zip
d67fe4a397fc8fac6c95ef067114482804f55003777e57be7284615b17a18680  dgb2-logo-256.png
83dc46ad5b1253d70b81feffa994d3e29000d17b1d3c5cada589be9eb4af776e  dgb2-logo.ico
```

### Attribution

The original DigiByte-II developer, who created DigiByte-II; DigiByte Core developers; Bitcoin Core developers; and Namecoin Core developers for the AuxPoW implementation. Community maintenance of `v8.26.7` by B0RG Collective.

Licensed under the MIT license.

