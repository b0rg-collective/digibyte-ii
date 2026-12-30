# DigiByte-II (DGB2) — Planned Merge-Mining Upgrade Cancelled

The planned SHA-256 + Scrypt AuxPoW merge-mining upgrade for DigiByte-II (formerly
scheduled for block **119,500**) has been **CANCELLED**.

## What Pools and Exchanges Should Do

- **If you are running `v8.26.6`, `v8.26.7`, or `v8.26.8`:** Upgrade to **`v8.26.9`**
  (or revert to original **`v8.26.5`**) before block **119,500** (~January 1, 2027).
  Nodes left on `v8.26.6`–`v8.26.8` will split off from the mainnet at their built-in
  activation heights.
- **If you are already running original `v8.26.5`:** No action is required to stay on
  the existing chain. Upgrading to `v8.26.9` is optional and fully compatible.
- **No reindex, no wallet changes, no address changes.**
- **Proposal archived:** The merge-mining proposal code (v8.26.8) remains preserved on
  branch `auxpow-merge-mining-proposal` in `b0rg-collective/digibyte-ii`.
