[PYTHON]
import sys

class Slip:
    def __init__(self):
        self.mode = 0
        self.keepalive = 0
        self.outfill = 0

    def init(self, mode):
        self.mode = mode

    def keepalive_on(self, timeout):
        self.keepalive = timeout

    def outfill_on(self, timeout):
        self.outfill = timeout

slip = Slip()
slip.init(sys.argv[1])
if slip.keepalive > 0:
    print("Keepalive on")
if slip.outfill > 0:
    print("Outfill on")
[/PYTHON]
