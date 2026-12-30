<p><img src="https://raw.githubusercontent.com/b0rg-collective/digibyte-ii/main/dgb2-logo.png" alt="DigiByte-II (DGB2) logo" width="120"></p>

## DigiByte-II Core v8.26.7 — Community SHA-256 & Scrypt AuxPoW Upgrade (Supersedes v8.26.6)

> **Important:** `v8.26.7` supersedes `v8.26.6`. **Do not run v8.26.6.** Activation has moved from block `117,900` to block **`119,500`**, with two consensus fixes before activation (reported during pre-activation review by Shears Mining):
> 1. **Realistic Scrypt starting difficulty:** Sets `consensus.initialTarget[ALGO_SCRYPT] = ~0 >> 59` (compact `0x191fffff`, expected hashes/block `2^59 ≈ 5.765e17`, ~134.2M diff, sized for ~1.92 PH/s at 300s/block) so the first 10 Scrypt blocks cannot be mined at minimum difficulty.
> 2. **Unchanged daily issuance (~150s chain blocks):** From block `119,500`, V2 per-algorithm target spacing doubles from 150s to **300s** (`nAveragingTargetTimespanAuxpow = 3000s`) so SHA-256 + Scrypt together maintain **~150s combined chain blocks** and the same daily issuance as today. SHA-256 difficulty retargets smoothly across the switch (clamped to V2's 20% max adjustment per block). If only SHA-256 is mined, the chain runs at ~300s until Scrypt hashrate joins.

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
48b57692fda4b562e1e9c7ba54d1a3222248b83e2523ad23668a0ac2f5c70a7a  dgb2-v8.26.7-linux-x86_64-portable/digibyte-iid
38fddac1fc7373f679a9339a8c90ff8eea29e5121202eb746a10d7eaeaf084e4  dgb2-v8.26.7-linux-x86_64-portable/digibyte-iicli
ffc4c968b9075e5056c995359e9bf9a66e01714d8a94503205b49c43d3965f27  dgb2-v8.26.7-linux-x86_64-portable/digibyte-iitx
a57e4550063cfd7d2156860791a4c9e0bc19dcd8918c374786bb32c1328bc0f9  dgb2-v8.26.7-linux-x86_64-portable.tgz
1a4b1fb7f5076c6a15e1f95a8f99b5998b8ddb8767f5258b8a6f0d22458a5941  dgb2-v8.26.7-win64/digibyte-iid.exe
1ad17d6fa63e8a14a415c38deeb401c29cf7bef44cb114df4e9871222c74bd2a  dgb2-v8.26.7-win64/digibyte-iicli.exe
7a8fbc411b3c86b823c192f510d1403d7c6cb1dabb16765c7fca9731a57f3330  dgb2-v8.26.7-win64/digibyte-iitx.exe
48f9aff84533532c02edf981bc37d10cfedca7abe317d5bbe5122393f709dc94  dgb2-v8.26.7-win64/digibyte-ii-qt.exe
19fb4900478246a60eb1adf94617927bb4363fee9f107977dbfd463b71cca1e5  dgb2-v8.26.7-win64.zip
d67fe4a397fc8fac6c95ef067114482804f55003777e57be7284615b17a18680  dgb2-logo-256.png
83dc46ad5b1253d70b81feffa994d3e29000d17b1d3c5cada589be9eb4af776e  dgb2-logo.ico
```

### Attribution

The original DigiByte-II developer, who created DigiByte-II; DigiByte Core developers; Bitcoin Core developers; and Namecoin Core developers for the AuxPoW implementation. Community maintenance of `v8.26.7` by B0RG Collective.

Licensed under the MIT license.

