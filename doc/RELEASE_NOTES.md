# DigiByte-II Core v8.26.9 Release Notes

## Planned Merge-Mining Upgrade Cancelled

The planned SHA-256 + Scrypt AuxPoW merge-mining upgrade (formerly scheduled for
block **119,500**) has been **CANCELLED**.

- **Action required before block 119,500 (~January 1, 2027):** Upgrade to **v8.26.9**,
  or return to original **v8.26.5**.
- Nodes still running **v8.26.6**, **v8.26.7**, or **v8.26.8** will split off from the
  DigiByte-II network at their built-in activation heights (block 117,900 for v8.26.6;
  block 119,500 for v8.26.7 and v8.26.8).
- **Drop-in upgrade:** No reindex, no wallet or address changes. Same chain as v8.26.5.
- **Proposal preserved:** All code from the cancelled merge-mining proposal (v8.26.8)
  is preserved on the `auxpow-merge-mining-proposal` branch in
  [b0rg-collective/digibyte-ii](https://github.com/b0rg-collective/digibyte-ii/tree/auxpow-merge-mining-proposal).

## Changes in v8.26.9

- Disabled AuxPoW and Scrypt activation permanently (`nAuxpowStartHeight = INT_MAX`)
  on mainnet, testnet, signet, and regtest.
- Kept the existing SHA-256d difficulty target timespan unchanged at all heights.
- Retained general node stability and robustness improvements from v8.26.8.
- Updated unit tests and documentation to reflect the cancelled upgrade.

## Upgrade Instructions

1. Back up `wallet.dat`.
2. Stop your existing node or wallet.
3. Replace the binaries with `v8.26.9` (or revert to original `v8.26.5`).
4. Restart. No reindex is required.
5. Verify with `digibyte-iicli getnetworkinfo` (`/DigiByte-II:8.26.9/`).
