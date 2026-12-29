<img src="https://raw.githubusercontent.com/b0rg-collective/digibyte-ii/main/dgb2-logo.png" alt="DigiByte-II (DGB2) logo" width="120">

# DigiByte-II (DGB2) v8.26.6 — Pool & Exchange Operator Upgrade Note

**Applies to:** Shears Mining, yiimp pool operators, Vexta-pool, shed-p00l, NestEx Exchange, and solo node operators.

## What Is Changing

DigiByte-II Core **v8.26.6** is a transparent community hard-fork upgrade by **B0RG Collective**. It is not a release from the original DigiByte-II developer. It keeps the existing DGB2 chain, history, addresses (`dgb21...`), and `wallet.dat` files intact while adding:

1. **Scrypt as a second mining algorithm**, with its own independent difficulty.
2. **AuxPoW merge mining** on **both SHA-256** (under BTC/BCH/DGB parents) and **Scrypt** (under LTC/DOGE/LC2 parents), using **chain ID `3426` (`0x0D62`)**.
3. **New DNS seeds** (replacing the old `dgb2.org` seeds) and checkpoints through height 117,000.

**Standalone SHA-256 mining does not break.** Plain SHA-256 blocks mined via `getblocktemplate` + `submitblock` remain valid before and after activation.

## Activation Window

- Mainnet activation: block **117,900**, about 720 blocks after release.
- This is 12 hours at the 60-second target block time. Recent blocks have been slower than the target, so it may take longer. Activation depends only on block height.
- **Every pool, explorer, and exchange must upgrade to v8.26.6 before the activation height.** A v8.26.5 node will reject the first Scrypt or AuxPoW block after activation and end up on a separate SHA-256-only chain.

## Upgrade Instructions by Operator

### 1. NestEx Exchange

- Stop `digibyte-iid` v8.26.5, make sure you have a backup of `wallet.dat`, replace the binary with **v8.26.6**, and restart.
- No reindex, no address migration, and no breaking changes to the existing deposit and withdrawal RPCs.
- Verify with `digibyte-iicli getnetworkinfo` (confirm `/DigiByte-II:8.26.6/`).

### 2. Shears Mining, Vexta-pool, and Standalone SHA-256 Pools

- Stop v8.26.5, back up any wallets, swap in v8.26.6 `digibyte-iid`, and restart.
- Existing standalone SHA-256 Bitaxe/ASIC stratum (`getblocktemplate` / `submitblock`) continues working after activation.
- For eIquidus explorers (for example `dgb2-explorer.shears.co.uk`), v8.26.6 `getblock` adds an optional `auxpow` object (`chainid`, `parentblockhash`, `parentpowhash`) on AuxPoW blocks. `pow_algo` reports the block's algorithm. Explorers should check that they display Scrypt and AuxPoW blocks correctly.

### 3. yiimp Pool & Other Pools (Merge Mining Setup)

To merge-mine DGB2 as an **auxiliary chain** under a parent pool:

- **Chain ID:** `3426` (`0x0D62`)
- **SHA-256 parent (BTC / BCH / DGB):**
  - Call `createauxblock <dgb2_payout_address> "sha256d"` (or omit the algorithm when `-miningalgo=sha256d`).
  - Submit the solved parent proof via `submitauxblock <hash> <auxpow_hex>`.
- **Scrypt parent (LTC / DOGE / LC2):**
  - Call `createauxblock <dgb2_payout_address> "scrypt"` (or set `-miningalgo=scrypt` if using `getauxblock`).
  - Submit the solved parent proof via `submitauxblock <hash> <auxpow_hex>`.
- A single v8.26.6 daemon can serve both SHA-256 and Scrypt merge-mining pools simultaneously.
- **For yiimp using DGB2 as a parent chain:** Existing SHA-256 parent merge mining continues working unchanged. DGB2 standalone SHA-256 blocks do not set `VERSION_AUXPOW`.
