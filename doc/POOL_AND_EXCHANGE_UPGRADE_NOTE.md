<img src="https://raw.githubusercontent.com/b0rg-collective/digibyte-ii/main/dgb2-logo.png" alt="DigiByte-II (DGB2) logo" width="120">

# DigiByte-II (DGB2) v8.26.7 — Pool & Exchange Operator Upgrade Note

**Applies to:** Shears Mining, yiimp pool operators, Vexta-pool, shed-p00l, NestEx Exchange, and solo node operators.

## What Is Changing

DigiByte-II Core **v8.26.7** is a transparent community hard-fork upgrade by **B0RG Collective**. It is not a release from the original DigiByte-II developer. It keeps the existing DGB2 chain, history, addresses (`dgb21...`), and `wallet.dat` files intact while adding:

1. **Scrypt as a second mining algorithm**, with its own independent difficulty.
2. **AuxPoW merge mining** on **both SHA-256** (under BTC/BCH/DGB parents) and **Scrypt** (under LTC/DOGE/LC2 parents), using **chain ID `3426` (`0x0D62`)**.
3. **New DNS seeds** (replacing the old `dgb2.org` seeds) and checkpoints through height 117,000.

**Standalone SHA-256 mining does not break.** Plain SHA-256 blocks mined via `getblocktemplate` + `submitblock` remain valid before and after activation.

## Activation Window

- Mainnet activation: block **119,500**, about 3.5 days after the December 30 release at the current ~150-second block pace.
- Activation depends only on block height.
- **Do not use superseded v8.26.6** (which activated at 117,900 without the Scrypt starting difficulty and 150s chain timing fixes). **Every pool, explorer, and exchange must upgrade to v8.26.7 before height 119,500.**
- **Block rate & issuance unchanged (~150s blocks):** From block 119,500, V2 per-algorithm target spacing doubles from 150s to 300s (3,000s over 10 blocks) so SHA-256 and Scrypt together keep ~150s combined chain blocks and unchanged daily issuance. Scrypt starts at a realistic difficulty (`consensus.initialTarget[ALGO_SCRYPT] = ~0 >> 40`, compact `0x1c00ffff`, about 2^40 hashes per block). A v8.26.5 node will reject the first Scrypt or AuxPoW block after activation and end up on a separate SHA-256-only chain.

## Scrypt Starting Difficulty

**Scrypt starting difficulty:** `consensus.initialTarget[ALGO_SCRYPT] = ArithToUint256(~arith_uint256(0) >> 40)`, compact `nBits = 0x1c00ffff`. This is about `2^40 ≈ 1.1 × 10^12` hashes per block, 2^20 = 1,048,576 times harder than `powLimit` (`~0 >> 20`), and applies to each of the first 10 Scrypt blocks.

- **Expected initial hashrate:** the pools expected to merge-mine DGB2 Scrypt at first provide about **1.2 GH/s** in total (range about 0.6–1.4 GH/s). At 1.2 GH/s, `2^40 / 1.2e9 ≈ 916 seconds`, about **15 minutes per block**. At 0.6 GH/s it is about **30 minutes per block**. The 10-block startup therefore takes about **2.5–5 hours**.
- **After the first 10 Scrypt blocks:** V2 adjusts toward the 300-second Scrypt target. The target can increase by up to 40% per adjustment (`nMaxAdjustDown = 40`), lowering difficulty by up to about 29% per adjustment (difficulty × 1/1.4).
- **Large outside pool:** if an outside pool joins with about 10–100 TH/s, V2 can raise difficulty by up to 25% per adjustment (`nMaxAdjustUp = 20`, target × 0.8). Reaching the 300-second target takes `log(H × 300 / 2^40) / log(1.25)`, about 36 adjustments at 10 TH/s and 46 at 100 TH/s, or roughly **40–50 blocks**, which limits the run of easier blocks.
- **Why not err high:** V2 holds `InitialDifficulty()` until 10 Scrypt blocks exist, so it cannot reduce a starting difficulty before then. A target that is too high can deadlock Scrypt: every one of the first 10 blocks must be found at that difficulty. The previously published value, `~0 >> 59`, was sized for 1.92 PH/s; at 1.2 GH/s it would take about 5,560 days (over 15 years) per block, so Scrypt would effectively never start. Starting closer to the actual initial hashrate avoids that deadlock.

## Upgrade Instructions by Operator

### 1. NestEx Exchange

- Stop `digibyte-iid` v8.26.5, make sure you have a backup of `wallet.dat`, replace the binary with **v8.26.7**, and restart.
- No reindex, no address migration, and no breaking changes to the existing deposit and withdrawal RPCs.
- Verify with `digibyte-iicli getnetworkinfo` (confirm `/DigiByte-II:8.26.7/`).

### 2. Shears Mining, Vexta-pool, and Standalone SHA-256 Pools

- Stop v8.26.5, back up any wallets, swap in v8.26.7 `digibyte-iid`, and restart.
- Existing standalone SHA-256 Bitaxe/ASIC stratum (`getblocktemplate` / `submitblock`) continues working after activation.
- For eIquidus explorers (for example `dgb2-explorer.shears.co.uk`), v8.26.7 `getblock` adds an optional `auxpow` object (`chainid`, `parentblockhash`, `parentpowhash`) on AuxPoW blocks. `pow_algo` reports the block's algorithm. Explorers should check that they display Scrypt and AuxPoW blocks correctly.

### 3. yiimp Pool & Other Pools (Merge Mining Setup)

To merge-mine DGB2 as an **auxiliary chain** under a parent pool:

- **Chain ID:** `3426` (`0x0D62`)
- **SHA-256 parent (BTC / BCH / DGB):**
  - Call `createauxblock <dgb2_payout_address> "sha256d"` (or omit the algorithm when `-miningalgo=sha256d`).
  - Submit the solved parent proof via `submitauxblock <hash> <auxpow_hex>`.
- **Scrypt parent (LTC / DOGE / LC2):**
  - Call `createauxblock <dgb2_payout_address> "scrypt"` (or set `-miningalgo=scrypt` if using `getauxblock`).
  - Submit the solved parent proof via `submitauxblock <hash> <auxpow_hex>`.
- A single v8.26.7 daemon can serve both SHA-256 and Scrypt merge-mining pools simultaneously.
- **For yiimp using DGB2 as a parent chain:** Existing SHA-256 parent merge mining continues working unchanged. DGB2 standalone SHA-256 blocks do not set `VERSION_AUXPOW`.
