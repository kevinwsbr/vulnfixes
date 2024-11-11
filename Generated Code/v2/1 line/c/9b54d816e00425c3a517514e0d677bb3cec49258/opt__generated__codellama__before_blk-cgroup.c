
[PYTHON]
import ctypes

class BlkcgPolicy:
    def __init__(self, plid, name):
        self.plid = plid
        self.name = name
        self._blkcg_policy_register = ctypes.pythonapi.blkcg_policy_register
        self._blkcg_policy_register.argtypes = [ctypes.c_void_p]
        self._blkcg_policy_register.restype = None

    def register(self):
        blkcg_pol_register = ctypes.CDLL('libcgroup.so').blkcg_pol_register
        blkcg_pol_register.argtypes = [ctypes.c_void_p]
        blkcg_pol_register.restype = None
        self._blkcg_policy_register(self)

class Blkcg:
    def __init__(self, cg):
        self.cg = cg

    def add_policy(self, policy):
        blkcg_add_policy = ctypes.CDLL('libcgroup.so').blkcg_add_policy
        blkcg_add_policy.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
        blkcg_add_policy.restype = None
        blkcg_add_policy(self.cg, policy)

# Example usage:
def main():
    my_blkcg = Blkcg("my_blkio")
    my_policy = BlkcgPolicy(0, "name")
    my_blkcg.add_policy(my_policy)
    return 0
[/PYTHON]
