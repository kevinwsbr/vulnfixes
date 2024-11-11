[PYTHON]
def generate_want_packets(refs, caps):
    want_capabilities = []
    for ref in refs:
        if not ref.local:
            yield f"want {ref.oid}\n"

    if len(want_capabilities) > 0:
        yield "want-capable\n"

    for capability in want_capabilities:
        yield f"have {capability}\n"
[/PYTHON]
[TESTS]
# Test case 1:
def test_generate_want_packets():
    refs = [
        {"oid": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "local": False},
        {"oid": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", "local": True},
        {"oid": "ccccccccccccccccccccccccccccccccccccc", "local": False}
    ]

    want_packets = list(generate_want_packets(refs, None))

    assert len(want_packets) == 2
    assert want_packets[0] == "want aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n"
    assert want_packets[1] == "want cccccccccccccccccccccccccccccccccccccc\n"

# Test case 2:
def test_generate_want_packets_with_capabilities():
    refs = [
        {"oid": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "local": False},
        {"oid": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", "local": True},
        {"oid": "ccccccccccccccccccccccccccccccccccccc", "local": False}
    ]

    want_packets = list(generate_want_packets(refs, ["1", "2"]))

    assert len(want_packets) == 3
    assert want_packets[0] == "want-capable\n"
    assert want_packets[1] == "have 1\n"
    assert want_packets[2] == "want cccccccccccccccccccccccccccccccccccccc\n"

# Test case 3:
def test_generate_want_packets_with_common():
    refs = [
        {"oid": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "local": True},
        {"oid": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", "local": False},
        {"oid": "ccccccccccccccccccccccccccccccccccccc", "local": False}
    ]

    want_packets = list(generate_want_packets(refs, ["1", "2"]))

    assert len(want_packets) == 3
    assert want_packets[0] == "want aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n"
    assert want_packets[1] == "have 1\n"
    assert want_packets[2] == "want cccccccccccccccccccccccccccccccccccccc\n"

# Test case 4:
def test_generate_want_packets_with_common_and_empty():
    refs = [
        {"oid": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "local": True},
        {"oid": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", "local": False},
        {"oid": "ccccccccccccccccccccccccccccccccccccc", "local": False}
    ]

    want_packets = list(generate_want_packets(refs, []))

    assert len(want_packets) == 2
    assert want_packets[0] == "want aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n"
    assert want_packets[1] == "want cccccccccccccccccccccccccccccccccccccc\n"

# Test case 5:
def test_generate_want_packets_with_common_and_empty_and_want_capable():
    refs = [
        {"oid": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "local": True},
        {"oid": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", "local": False},
        {"oid": "ccccccccccccccccccccccccccccccccccccc", "local": False}
    ]

    want_packets = list(generate_want_packets(refs, ["1"]))

    assert len(want_packets) == 3
    assert want_packets[0] == "want-capable\n"
    assert want_packets[1] == "have 1\n"
    assert want_packets[2] == "want cccccccccccccccccccccccccccccccccccccc\n"
[/TESTS]
