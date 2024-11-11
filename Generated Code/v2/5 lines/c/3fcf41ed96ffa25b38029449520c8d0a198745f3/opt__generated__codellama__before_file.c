[PYTHON]
def get_strings(bf, min=None, from_=0, to=None):
    if not bf or not bf.buf:
        return None

    plugin = bf.cur_plugin()
    if not plugin or not plugin.info:
        return None

    if not min:
        min = plugin.minstrlen

    # Some plugins return zero, fix it up
    if not min:
        min = 4

    # in case of dump ignore here
    size = to - from_
    if bf.maxstrbuf and size and size > bf.maxstrbuf:
        if bf.verbose:
            print("WARNING: bin_strings buffer is too big (0x%08" + str(size) + "). Use -zzz or set bin.maxstrbuf (RABIN2_MAXSTRBUF) in r2")
        return None

    list = RList()
    if string_scan_range(list, bf, min, from_, to_, -1) < 0:
        return None

    for ptr in list:
        s = r_bin_get_section_at (bf.o, ptr.paddr, False)
        if s:
            ptr.vaddr = s.vaddr + (ptr.paddr - s.paddr)

    return list
[PYTHON]
