[PYTHON]
import ctypes

class AAC_ADAPTER_Fib(ctypes.Structure):
    pass

AAC_ADAPTER_Fib._fields_ = [
    ("size", ctypes.c_int32),
    ("adapterBusNumber", ctypes.c_uint16),
    ("adapterTargeId", ctypes.c_uint16),
    ("srbType", ctypes.c_uint16),
    ("srbFlags", ctypes.c_uint16),
    ("srbDataLen", ctypes.c_uint32),
    ("srbDataBuffer", ctypes.POINTER(ctypes.c_ubyte)),
    ("srbAddress", ctypes.POINTER(ctypes.c_ubyte))
]

class AAC_ADAPTER_FibContext(ctypes.Structure):
    pass

AAC_ADAPTER_FibContext._fields_ = [
    ("aac_adapter_fib", AAC_ADAPTER_Fib),
    ("context", ctypes.c_void_p)
]

def aac_get_adapter_fib(dev, arg):
    fib_size = ctypes.sizeof(AAC_ADAPTER_FibContext)
    adapter_fib = AAC_ADAPTER_FibContext()

    if arg is None:
        return -EFAULT

    if ctypes.is_pointer(arg):
        fib = arg.contents
    else:
        fib = arg

    if not isinstance(fib, AAC_ADAPTER_FibContext):
        return -EFAULT

    adapter_fib.aac_adapter_fib = fib.aac_adapter_fib

    if adapter_fib.aac_adapter_fib.srbDataLen > 0:
        if not isinstance(adapter_fib.aac_adapter_fib.srbDataBuffer, ctypes.POINTER(ctypes.c_ubyte)):
            return -EFAULT

        data = ctypes.create_string_buffer(adapter_fib.aac_adapter_fib.srbDataLen)
        adapter_fib.aac_adapter_fib.srbDataBuffer = data

    if adapter_fib.aac_adapter_fib.srbAddress is not None:
        if not isinstance(adapter_fib.aac_adapter_fib.srbAddress, ctypes.POINTER(ctypes.c_ubyte)):
            return -EFAULT

        address = ctypes.create_string_buffer(16)
        adapter_fib.aac_adapter_fib.srbAddress = address

    fib_data = ctypes.cast(ctypes.pointer(adapter_fib), ctypes.POINTER(AAC_ADAPTER_FibContext))
    return 0, fib_size, fib_data

def aac_send_adapter_fib(dev, arg):
    if isinstance(arg, AAC_ADAPTER_FibContext):
        return 0

    if ctypes.is_pointer(arg):
        fib = arg.contents
    else:
        fib = arg

    if not isinstance(fib, AAC_ADAPTER_FibContext):
        return -EFAULT

    adapter_fib = fib.aac_adapter_fib

    status = 0
    if adapter_fib.srbType == 1:
        if adapter_fib.srbDataLen > 0:
            data = ctypes.create_string_buffer(adapter_fib.srbDataLen)
            for i in range(adapter_fib.aac_adapter_fib.srbDataLen):
                data[i] = adapter_fib.aac_adapter_fib.srbDataBuffer[i]

    if adapter_fib.srbAddress is not None:
        address = ctypes.create_string_buffer(16)
        for i in range(16):
            address[i] = adapter_fib.aac_adapter_fib.srbAddress[i]

    return status

def aac_get_pci_info(dev, arg):
    if ctypes.is_pointer(arg):
        fib = arg.contents
    else:
        fib = arg

    if not isinstance(fib, AAC_ADAPTER_FibContext):
        return -EFAULT

    adapter_fib = fib.aac_adapter_fib

    status = 0
    if adapter_fib.srbType == 1:
        data = ctypes.create_string_buffer(adapter_fib.srbDataLen)
        for i in range(adapter_fib.aac_adapter_fib.srbDataLen):
            data[i] = adapter_fib.aac_adapter_fib.srbDataBuffer[i]

    if adapter_fib.srbAddress is not None:
        address = ctypes.create_string_buffer(16)
        for i in range(16):
            address[i] = adapter_fib.aac_adapter_fib.srbAddress[i]

    return status, 0, data

def aac_send_pci_info(dev, arg):
    if isinstance(arg, AAC_ADAPTER_FibContext):
        return 0

    if ctypes.is_pointer(arg):
        fib = arg.contents
    else:
        fib = arg

    if not isinstance(fib, AAC_ADAPTER_FibContext):
        return -EFAULT

    adapter_fib = fib.aac_adapter_fib

    status = 0
    if adapter_fib.srbType == 1:
        data = ctypes.create_string_buffer(adapter_fib.srbDataLen)
        for i in range(adapter_fib.aac_adapter_fib.srbDataLen):
            data[i] = adapter_fib.aac_adapter_fib.srbDataBuffer[i]

    if adapter_fib.srbAddress is not None:
        address = ctypes.create_string_buffer(16)
        for i in range(16):
            address[i] = adapter_fib.aac_adapter_fib.srbAddress[i]

    return status
[/PYTHON]
