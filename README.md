<p align="center"><img src="dgb2-logo.png" alt="DigiByte-II (DGB2) logo" width="160"></p>

DigiByte-II Core — Community Maintenance Fork
=============================================

> **Community maintenance fork.** This repository,
> [b0rg-collective/digibyte-ii](https://github.com/b0rg-collective/digibyte-ii),
> is a community maintenance fork maintained by **B0RG Collective**. It builds
> on the original DigiByte-II Core `v8.26.5` published by the original
> DigiByte-II developer
> ([DigiByte-II-Dev/DigiByte-II-Core](https://github.com/DigiByte-II-Dev/DigiByte-II-Core),
> tag `v8.26.5`, commit `974373c`).
> It is **not** an official release of the original DigiByte-II developer or of
> the DigiByte project, and it is not endorsed by them unless they say so.
> The latest release of this fork is **`v8.26.8`**.

## Quick links

| Category | Links |
| --- | --- |
| **Wallets** | [Windows Qt wallet v8.26.8](https://github.com/b0rg-collective/digibyte-ii/releases/download/v8.26.8/dgb2-v8.26.8-win64.zip) (`digibyte-ii-qt.exe`) · [Subspace Wallet](https://SubspaceWallet.b0rgcoin.com) (also supports DGB2) |
| **Nodes** | [Linux x86_64 portable](https://github.com/b0rg-collective/digibyte-ii/releases/download/v8.26.8/dgb2-v8.26.8-linux-x86_64-portable.tgz) (glibc 2.29+, e.g. Ubuntu 20.04+) · [Windows 64-bit](https://github.com/b0rg-collective/digibyte-ii/releases/download/v8.26.8/dgb2-v8.26.8-win64.zip) (`digibyte-iid.exe`) |
| **Verify** | [SHA256SUMS.txt](https://github.com/b0rg-collective/digibyte-ii/releases/download/v8.26.8/SHA256SUMS.txt) · [All releases](https://github.com/b0rg-collective/digibyte-ii/releases/latest) |
| **Explorer** | [dgb2-explorer.shed-p00l.com](https://dgb2-explorer.shed-p00l.com/) · Secondary explorer: [dgb2-explorer.shears.co.uk](https://dgb2-explorer.shears.co.uk/) (operated by Shears Mining) |
| **Website** | [b0rgcoin.com/dgb2](https://b0rgcoin.com/dgb2/) |
| **Mining** | [shed-p00l](https://shed-p00l.com/) (merged SHA-256 pools) |
| **Exchange** | [NestEx DGB2/USDT](https://trade.nestex.one/spot/DGB2) |
| **Socials** | [Telegram](https://t.me/+FVT3yf_9KVQ3MDcx) · [Discord](https://discord.gg/tyFcYMPSKq) · [X](https://x.com/b0rg79) · [Bitcointalk](https://bitcointalk.org/index.php?topic=5601184.0) |

All nodes must run **v8.26.8** before block **119,500**. **Do not use superseded v8.26.6** (which activated at 117,900 without the Scrypt initial difficulty and 150s chain timing fixes).

## What is DigiByte-II?

DigiByte-II (DGB2) is a peer-to-peer digital currency derived from the DigiByte
Core codebase. It has its own genesis block and is a separate chain from
DigiByte (DGB). It was originally announced on
[Bitcointalk](https://bitcointalk.org/index.php?topic=5578449.0) by
Digibyte-II Dev. The original developer has not published new code or updates
since the launch on March 27, 2026. This upgrade continues the same chain with
the same wallets and addresses.

| Parameter | Value |
| --- | --- |
| Name and ticker | DigiByte-II (DGB2) |
| Algorithms | SHA-256d; from block **119,500**, SHA-256d and Scrypt, both standalone and AuxPoW |
| Target block time | ~150 seconds combined chain blocks (~300 seconds per algorithm from block **119,500**; daily issuance unchanged) |
| Max supply | 21,000,000,000 DGB2 |
| Difficulty | DigiByte per-algorithm difficulty adjustment (DigiShield) |
| Coinbase maturity | 100 blocks |
| Addresses | Native SegWit bech32 `dgb2` (`dgb21...`); existing legacy and P2SH addresses unchanged |
| Mainnet ports | P2P `22024`, RPC `24022` |
| AuxPoW chain ID | `3426` (`0x0D62`) |
| Genesis hash | `0000020cd465d0fe0fe7eba5993b1cadfc059fb33d0dac696ca68d6d846bfee5` |

## What's new in v8.26.8

`v8.26.8` is a recommended upgrade for all node operators, pools and
exchanges before block 119,500. It improves robustness of AuxPoW block and
header relay. It is a drop-in replacement for `v8.26.7`: no consensus
change, no reindex, and the same chain, wallets and addresses.
**v8.26.6 must not be used.**

## What's new in v8.26.7

### Consensus fixes over superseded v8.26.6 (skip v8.26.6)

- **Activation moved to block 119,500** (from 117,900 in superseded v8.26.6). Nodes on v8.26.7 and v8.26.5 reject Scrypt and AuxPoW blocks before 119,500.
- **Realistic Scrypt starting difficulty:** Sets `consensus.initialTarget[ALGO_SCRYPT] = ~0 >> 40` (compact `0x1c00ffff`, about 2^40 ≈ 1.1e12 hashes per block, sized for ~1.2 GH/s) so the first 10 Scrypt blocks after activation can be mined by the initial pools, without starting at minimum difficulty.
- **Unchanged daily issuance (~150s chain blocks):** From block **119,500**, per-algorithm V2 target spacing doubles from 150s to **300s** (averaging timespan 3,000s over 10 blocks) so SHA-256 + Scrypt together maintain **~150s combined chain blocks** and the exact same daily issuance as today. SHA-256 difficulty retargets smoothly across the switch (clamped to V2's normal 20% max adjustment per block). If only SHA-256 is mined, the chain runs at ~300s until Scrypt hashrate joins.

## SHA-256 and Scrypt AuxPoW overview

### SHA-256 and Scrypt, with AuxPoW for both

- Starting at mainnet block **119,500**, Scrypt becomes a second
  mining algorithm. SHA-256 and Scrypt each have their own difficulty, so a
  change in one algorithm's difficulty does not directly change the other's.
- AuxPoW merged mining, ported from Namecoin Core `nc26.0`, activates at the
  same height for both algorithms:
  - **SHA-256:** merge-mine DGB2 under SHA-256 parent chains such as Bitcoin
    (BTC), Bitcoin Cash (BCH) and DigiByte (DGB).
  - **Scrypt:** merge-mine DGB2 under Scrypt parent chains such as Litecoin
    (LTC), Dogecoin (DOGE) and LitecoinII (LC2).
- Before block **119,500**, Scrypt blocks and AuxPoW blocks are
  rejected.
- **Standalone SHA-256 blocks remain valid before and after activation.**
  Existing Bitaxe and ASIC solo miners and pools using
  `getblocktemplate` and `submitblock` do not need to change how they mine.
- Standalone Scrypt blocks are also valid from activation.
- The other DigiByte algorithms (Groestl, Skein, Qubit and Odo) remain disabled.

### AuxPoW chain ID and block versions

- AuxPoW chain ID: `3426` (`0x0D62`) on mainnet, testnet and regtest. It
  differs from the chain IDs of 8TC (`2104`), S256 (`598`), VOID (`86`),
  LC2 (`7205`), DOGE (`98`) and the other merged coins it was checked against.
- `VERSION_AUXPOW = 0x100` (bit 8). DigiByte algorithm bits are bits 9–11.
- SHA-256 AuxPoW version: `0x0D620302`.
- Scrypt AuxPoW version: `0x0D620102`.
- Standalone blocks do not set the AuxPoW bit or require a chain ID.

### Network, checkpoints and fixes

- Replaced the old `seed01.dgb2.org` and `seed02.dgb2.org` mainnet DNS seeds
  with `stratum.shears.co.uk` and `dgb2-seed.shed-p00l.com`.
- Added verified mainnet checkpoints at heights 0, 10,000, 50,000, 100,000 and
  117,000 (listed in the [release notes](https://github.com/b0rg-collective/digibyte-ii/releases/tag/v8.26.7)).
- Fixed an infinite loop in `GetLastBlockIndexForAlgoFast()` and aligned the
  testnet and regtest multi-algorithm difficulty setting with mainnet.
- New B0RG-style DGB2 logo in the desktop wallet (application, window and tray
  icons, splash screen and about box) and in the release packages.

### Unchanged consensus and wallet rules

- The genesis block, full block history, ~150-second effective chain block rate (daily issuance unchanged), and
  21 billion DGB2 supply schedule are unchanged.
- Address formats, keys and existing `wallet.dat` files continue to work.
  A wallet created by v8.26.5 was opened successfully in v8.26.7.
- Compatible with **Subspace Wallet**.
- No reindex and no address migration are required.
- Testnet and regtest activate Scrypt and AuxPoW at height 20.

## Pool and exchange upgrade notes

- AuxPoW mining RPCs: `createauxblock`, `submitauxblock`, `getauxblock`.
- SHA-256 parent: `createauxblock "<dgb2_address>" "sha256d"`
- Scrypt parent: `createauxblock "<dgb2_address>" "scrypt"`
- Submit with `submitauxblock "<hash>" "<auxpow_hex>"`.
- One node can serve SHA-256 and Scrypt merge-mining pools at the same time.
- `createauxblock` returns `chainid` (`3426`) and `algo`.
- Verbose `getblock` adds an `auxpow` object (`chainid`, `parentblockhash`,
  `parentpowhash`) for AuxPoW blocks and reports the algorithm in `pow_algo`.
  For AuxPoW blocks, `pow_hash` is the parent proof-of-work hash.
- Pools already using standalone DGB2 SHA-256 blocks as a parent for other
  merged coins can keep doing so.
- See [doc/POOL_AND_EXCHANGE_UPGRADE_NOTE.md](doc/POOL_AND_EXCHANGE_UPGRADE_NOTE.md)
  for operator details.

### Upgrade requirement

`v8.26.7` is a **hard fork at height 119,500**. Every node, pool,
explorer, exchange and wallet should upgrade before that height. The activation height (**119,500**) is roughly 3.5 days after release at the current ~150s block pace. Activation depends only on block height.

Nodes left on `v8.26.5` or older will reject the first Scrypt or AuxPoW block
after activation and split off onto a separate chain.

### How to upgrade

1. Back up your wallet (in the Qt wallet: **File → Backup Wallet...**).
2. Download the new package and verify its checksum.
3. Close the wallet, or stop the node with `digibyte-iicli stop`.
4. Extract the new package and start the new binaries with your existing data
   directory: `%APPDATA%\DigiByte-II` on Windows or `~/.digibyte-ii` on Linux.
5. Check the version with `digibyte-iicli getnetworkinfo`
   (`/DigiByte-II:8.26.8/`).

## Testing

- **Live mainnet:** v8.26.7 validated all 117,097 live mainnet headers available
  at test time, passed all five checkpoints, and synced the first 20,612 full
  blocks without validation errors.
- **Regtest:** rejected Scrypt and AuxPoW before activation; accepted SHA-256
  AuxPoW, Scrypt AuxPoW, standalone SHA-256 and standalone Scrypt after
  activation; rejected invalid AuxPoW proofs and disabled algorithms. A second
  node synced all 30 blocks over P2P and reloaded cleanly from disk.
- **Testnet:** confirmed that SHA-256 and Scrypt difficulties adjust
  independently.
- **Wallet:** loaded a wallet created by unmodified v8.26.5.

## Downloads

The `v8.26.8` binaries are attached to the
[v8.26.8 release](https://github.com/b0rg-collective/digibyte-ii/releases/tag/v8.26.8)
together with `SHA256SUMS.txt`. Verify the checksums before running a binary.

- **Linux x86_64 (portable):** `dgb2-v8.26.8-linux-x86_64-portable.tgz`.
  Dependencies other than the C library are statically linked. Requires
  `glibc >= 2.29` (for example Ubuntu 20.04+ or Debian 11+). Does not include
  the Qt desktop wallet. Includes `digibyte-iid`, `digibyte-iicli`,
  `digibyte-iitx`, the DGB2 logo, `README.md` and `COPYING`.
- **Windows 64-bit:** `dgb2-v8.26.8-win64.zip`. Includes the desktop wallet
  `digibyte-ii-qt.exe`, plus `digibyte-iid.exe`, `digibyte-iicli.exe`,
  `digibyte-iitx.exe`, the DGB2 logo and icon, `README.md` and `COPYING`.
- **Phone and web:** [Subspace Wallet](https://SubspaceWallet.b0rgcoin.com), a free self-custody web wallet
  from the B0RG Collective that supports DGB2. Install FAQ:
  [b0rgcoin.com/#subspace-install](https://b0rgcoin.com/#subspace-install).

The SHA-256 checksums of the release archives are published in `SHA256SUMS.txt`
on the [v8.26.8 release page](https://github.com/b0rg-collective/digibyte-ii/releases/tag/v8.26.8).

## Reward schedule

| Blocks | Block reward |
| --- | --- |
| 0 – 1,439 | 72,000 DGB2 |
| 1,440 – 5,759 | 16,000 DGB2 |
| 5,760 – 67,199 | 8,000 DGB2 |
| 67,200 – 399,999 | Starts at 8,000 DGB2, reduced by 0.5% every 10,080 blocks |
| 400,000 – 1,429,999 | Starts at 2,459 DGB2, reduced by 1% every 80,160 blocks |
| 1,430,000 and later | Starts at 1,078.5 DGB2, multiplied by 0.98884 each month |

Transaction fees are paid in addition to the block reward.

## Seeds and addnodes

Add these to `digibyte-ii.conf` if your wallet or node cannot find peers:

```
seednode=dgb2-seed.shed-p00l.com
addnode=stratum.shears.co.uk:22024
```

If your existing configuration still lists `seed01.dgb2.org` or
`seed02.dgb2.org`, remove those lines.

## Building from source

See [doc/build-unix.md](doc/build-unix.md) for Linux and
[doc/build-windows.md](doc/build-windows.md) for Windows.

## Attribution

- The **original DigiByte-II developer**, who created DigiByte-II
  ([original announcement](https://bitcointalk.org/index.php?topic=5578449.0)).
- **DigiByte Core** developers, whose codebase DigiByte-II is derived from.
- **Bitcoin Core** developers, the upstream of DigiByte Core.
- **Namecoin Core** developers, whose AuxPoW implementation was ported here.
- **B0RG Collective**, community maintenance of `v8.26.7` and later in this
  repository.

## License

DigiByte-II Core is released under the terms of the MIT license. See
[COPYING](COPYING) for more information or
https://opensource.org/licenses/MIT.
