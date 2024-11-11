if (!access_ok(VERIFY_WRITE, uattr, PERF_ATTR_SIZE_VER0))
    return -EFAULT;
