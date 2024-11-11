
[PYTHON]
import ctypes

class InetDiagSock(ctypes.Structure):
    _fields_ = [
        ("sdi_family", ctypes.c_ushort),
        ("sdi_src_len", ctypes.c_ubyte),
        ("sdi_dst_len", ctypes.c_ubyte),
        ("sdi_upper_len", ctypes.c_ubyte),
        ("sdi_lower_len", ctypes.c_ubyte),
        ("idi_retrans", ctypes.c_uint),
        ("idi_expires", ctypes.c_uint)
    ]

class InetDiagMsg(ctypes.Structure):
    _fields_ = [
        ("idiag_family", ctypes.c_ushort),
        ("idiag_state", ctypes.c_uint),
        ("idiag_src_len", ctypes.c_ubyte),
        ("idiag_dst_len", ctypes.c_ubyte),
        ("idiag_ext", InetDiagSock)
    ]

def get_socket_diagnostics(sock):
    s = socket.fromfd(sock.fileno(), socket.AF_INET, socket.SOCK_STREAM)

    msg = InetDiagMsg()
    msg.idiag_family = socket.AF_INET
    msg.idiag_state = 0xFFFF
    s.sendto(ctypes.byref(msg), ("localhost", 80))

    data = ""
    while True:
        d = s.recvfrom(4096)
        if len(d[0]) == 0:
            break
        data += d[0].decode()

    return json.loads(data)

sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
diag = get_socket_diagnostics(sock)
print(json.dumps(diag, indent=4))
[/PYTHON]
[TESTS]
# Test case 1:
import socket

def test_get_socket_diagnostics():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    diag = get_socket_diagnostics(s)
    assert isinstance(diag, dict)
    assert "sdi_family" in diag
    assert "sdi_src_len" in diag
    assert "sdi_dst_len" in diag
    assert "sdi_upper_len" in diag
    assert "idi_retrans" in diag
    assert "idi_expires" in diag
    s.close()

# Test case 2:
import socket

def test_get_socket_diagnostics():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    diag = get_socket_diagnostics(s)
    assert diag["sdi_family"] == 2
    assert diag["sdi_src_len"] == 0
    assert diag["sdi_dst_len"] == 0
    assert diag["sdi_upper_len"] == 0
    s.close()

# Test case 3:
import socket

def test_get_socket_diagnostics():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    diag = get_socket_diagnostics(s)
    assert isinstance(diag["idi_retrans"], int)
    assert isinstance(diag["idi_expires"], int)
    s.close()
[/TESTS]
