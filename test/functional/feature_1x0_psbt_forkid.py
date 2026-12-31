#!/usr/bin/env python3
"""Regression test: walletprocesspsbt + finalizepsbt must succeed for post-split 1x0 SIGHASH_FORKID inputs."""
from test_framework.test_framework import DigiByteTestFramework

class PsbtForkidTest(DigiByteTestFramework):
    def set_test_params(self):
        self.num_nodes = 1
        self.setup_clean_chain = True
        self.extra_args = [["-1x0splitheight=20", "-fallbackfee=0.0001"]]

    def run_test(self):
        node = self.nodes[0]
        addr = node.getnewaddress()
        self.generatetoaddress(node, 121, addr)
        psbt = node.walletcreatefundedpsbt([], [{addr: 10.0}])["psbt"]
        signed = node.walletprocesspsbt(psbt, True, "DEFAULT", True, False)["psbt"]
        fin = node.finalizepsbt(signed)
        assert fin["complete"] is True and "hex" in fin, f"finalizepsbt failed on 1x0 FORKID PSBT: {fin}"
        txid = node.sendrawtransaction(fin["hex"])
        assert len(txid) == 64

if __name__ == "__main__":
    PsbtForkidTest().main()
