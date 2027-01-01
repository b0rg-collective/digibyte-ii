> **DigiByte-II (DGB2) was abandoned. One of None (1x0) now lives at https://github.com/b0rg-collective/one-of-none.**

<p align="center"><img src="dgb2-logo.png" alt="DigiByte-II (DGB2) logo" width="160"></p>

DigiByte-II Core — Community Maintenance Fork
=============================================

> **CANCELLED UPGRADE NOTICE:** The planned SHA-256 + Scrypt AuxPoW merge-mining
> hard fork (formerly scheduled for block **119,500**) has been **CANCELLED**.
>
> - **Upgrade to `v8.26.9`** (this release), or **fall back to original `v8.26.5`**,
>   before block **119,500** (~January 1, 2027).
> - Nodes still running **`v8.26.6`**, **`v8.26.7`**, or **`v8.26.8`** will split off
>   from the DigiByte-II network at their built-in activation height (117,900 for v8.26.6;
>   119,500 for v8.26.7–v8.26.8).
> - All proposal code from `v8.26.8` is preserved on the
>   [`auxpow-merge-mining-proposal`](https://github.com/b0rg-collective/digibyte-ii/tree/auxpow-merge-mining-proposal)
>   branch in case the DigiByte-II community ever decides to revisit it.

> **Community maintenance fork.** This repository,
> [b0rg-collective/digibyte-ii](https://github.com/b0rg-collective/digibyte-ii),
> is maintained by **B0RG Collective**. It builds on the original DigiByte-II Core
> `v8.26.5` published by the original DigiByte-II developer
> ([DigiByte-II-Dev/DigiByte-II-Core](https://github.com/DigiByte-II-Dev/DigiByte-II-Core),
> tag `v8.26.5`, commit `974373c`). It is **not** an official release of the original
> DigiByte-II developer or of the DigiByte project. The latest release is **`v8.26.9`**.

## Quick links

| Category | Links |
| --- | --- |
| **Wallets** | [Windows Qt wallet v8.26.9](https://github.com/b0rg-collective/digibyte-ii/releases/download/v8.26.9/dgb2-v8.26.9-win64.zip) (`digibyte-ii-qt.exe`) · [Subspace Wallet](https://SubspaceWallet.b0rgcoin.com) |
| **Nodes** | [Linux x86_64 portable](https://github.com/b0rg-collective/digibyte-ii/releases/download/v8.26.9/dgb2-v8.26.9-linux-x86_64-portable.tgz) (glibc 2.29+, e.g. Ubuntu 20.04+) · [Windows 64-bit](https://github.com/b0rg-collective/digibyte-ii/releases/download/v8.26.9/dgb2-v8.26.9-win64.zip) (`digibyte-iid.exe`) |
| **Verify** | [SHA256SUMS.txt](https://github.com/b0rg-collective/digibyte-ii/releases/download/v8.26.9/SHA256SUMS.txt) · [All releases](https://github.com/b0rg-collective/digibyte-ii/releases/latest) |
| **Proposal archive** | Branch [`auxpow-merge-mining-proposal`](https://github.com/b0rg-collective/digibyte-ii/tree/auxpow-merge-mining-proposal) (v8.26.8 code preserved) |
| **Explorer** | [dgb2-explorer.shed-p00l.com](https://dgb2-explorer.shed-p00l.com/) · Secondary explorer: [dgb2-explorer.shears.co.uk](https://dgb2-explorer.shears.co.uk/) |
| **Website** | [b0rgcoin.com/dgb2](https://b0rgcoin.com/dgb2/) |
| **Exchange** | [NestEx DGB2/USDT](https://trade.nestex.one/spot/DGB2) |
| **Socials** | [Telegram](https://t.me/+FVT3yf_9KVQ3MDcx) · [Discord](https://discord.gg/tyFcYMPSKq) · [X](https://x.com/b0rg79) · [Bitcointalk](https://bitcointalk.org/index.php?topic=5604572.0) |

## What is DigiByte-II?

DigiByte-II (DGB2) is a peer-to-peer digital currency derived from the DigiByte
Core codebase. It has its own genesis block and is a separate chain from
DigiByte (DGB).

| Parameter | Value |
| --- | --- |
| Name and ticker | DigiByte-II (DGB2) |
| Algorithm | SHA-256d (unchanged; planned AuxPoW/Scrypt fork cancelled) |
| Target block time | ~150 seconds |
| Max supply | 21,000,000,000 DGB2 |
| Difficulty | DigiByte difficulty adjustment (DigiShield) |
| Coinbase maturity | 100 blocks |
| Addresses | Native SegWit bech32 `dgb2` (`dgb21...`); existing legacy and P2SH addresses unchanged |
| Mainnet ports | P2P `22024`, RPC `24022` |
| Genesis hash | `0000020cd465d0fe0fe7eba5993b1cadfc059fb33d0dac696ca68d6d846bfee5` |

## What's in v8.26.9

`v8.26.9` disables the planned SHA-256 + Scrypt AuxPoW merge-mining activation
entirely so the node follows the existing DigiByte-II SHA-256d chain rules
indefinitely, with no consensus changes relative to `v8.26.5`.

- Drop-in replacement over `v8.26.5`, `v8.26.6`, `v8.26.7`, or `v8.26.8`.
- No reindex, same chain, same wallets and addresses.
- Safe fallback: original `v8.26.5` is also compatible with the existing chain.
- Earlier community releases `v8.26.6`, `v8.26.7`, and `v8.26.8` are **cancelled**
  and must not be run past their activation heights.

## Upgrade instructions

1. Back up `wallet.dat`.
2. Stop your running node or wallet.
3. Replace the binaries with `v8.26.9` (or revert to original `v8.26.5`).
4. Start the node or wallet. No reindex or address migration is needed.
5. Verify with `digibyte-iicli getnetworkinfo` (`/DigiByte-II:8.26.9/`).

## Building from source

See [doc/RELEASE_NOTES.md](doc/RELEASE_NOTES.md) for release details, and
[README-original-v8.26.5.md](README-original-v8.26.5.md) for the original v8.26.5 README.
