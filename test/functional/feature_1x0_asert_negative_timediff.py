#!/usr/bin/env python3
"""Regression test: legal MTP+1 backward timestamp after +7000s block must not spike ASERT solo difficulty."""
from test_framework.test_framework import DigiByteTestFramework

def bits_to_target(bhex):
    v = int(bhex, 16)
    return (v & 0x7fffff) * (1 << (8 * ((v >> 24) - 3)))

class AsertNegativeTimediffTest(DigiByteTestFramework):
    def set_test_params(self):
        self.num_nodes = 1
        self.setup_clean_chain = True
        self.extra_args = [[
            "-1x0splitheight=20",
            "-1x0testnbits=20:201fffff",
            "-1x0testauxnbits=2007ffff",
            "-1x0testscryptnbits=201fffff",
            "-1x0testscryptauxnbits=2007ffff",
        ]]

    def run_test(self):
        node = self.nodes[0]
        addr = node.getnewaddress()
        t = 1780000000
        for _ in range(25):
            t += 120
            node.setmocktime(t)
            self.generatetoaddress(node, 1, addr, 1000000, "sha256d")
        t_ahead = t + 7000
        node.setmocktime(t_ahead)
        h1 = self.generatetoaddress(node, 1, addr, 1000000, "sha256d")[0]
        mtp = node.getblockheader(h1)["mediantime"]
        node.setmocktime(mtp + 1)
        h2 = self.generatetoaddress(node, 1, addr, 1000000, "sha256d")[0]
        b2 = node.getblockheader(h2)
        node.setmocktime(t_ahead)
        gbt = node.getblocktemplate({"rules": ["segwit"]})
        ratio = bits_to_target(b2["bits"]) / bits_to_target(gbt["bits"])
        # With timediff clamped >= 0, maximum single-block climb is 2^(120/halflife) (~3.03x in regtest, ~1.20x mainnet)
        assert ratio < 4.0, f"Unexpected ASERT difficulty spike on negative timediff: {ratio:.2f}x"

if __name__ == "__main__":
    AsertNegativeTimediffTest().main()
