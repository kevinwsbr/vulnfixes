[PYTHON]
import ctypes as ct

def get_struct(name, fields):
    struct = ct.Structure(name)
    for field in fields:
        struct.add_field(*field)
    return struct

def create_library(library_path):
    lib = ct.CDLL(library_path)
    size_t = ct.c_size_t
    ssize_t = ct.c_ssize_t
    int = ct.c_int
    char = ct.c_char
    
    lib.malloc.argtypes = [size_t]
    lib.malloc.restype = ct.POINTER(ct.c_void_p)
    
    lib.realloc.argtypes = [ct.POINTER(ct.c_void_p), size_t]
    lib.realloc.restype = ct.POINTER(ct.c_void_p)
    
    lib.free.argtypes = [ct.c_void_p]
    
    lib.memcpy.argtypes = [ct.c_void_p, ct.c_void_p, size_t]
    lib.memmove.argtypes = [ct.c_void_p, ct.c_void_p, size_t]
    
    lib.strlen.argtypes = [ct.c_char_p]
    lib.strlen.restype = size_t
    
    lib.strncpy.argtypes = [ct.c_char_p, ct.c_char_p, size_t]
    
    lib.strcat.argtypes = [ct.c_char_p, ct.c_char_p]
    lib.strncat.argtypes = [ct.c_char_p, ct.c_char_p, size_t]
    
    lib.memset.argtypes = [ct.c_void_p, int, size_t]
    
    return lib

if __name__ == "__main__":
    library_path = "/home/bsideup/repo/rapidjson/librapidjson.so"
    lib = create_library(library_path)
    json = """{"hello": "world", "list": [1, 2, 3]}"""
    
    size = len(json) + 1 # null-terminated string
    print("Size: {}".format(size))
    
    cstring = (ct.c_char * size).from_buffer(json)
    buffer = lib.malloc(size)
    lib.memcpy(buffer, cstring, size)
    
    print(lib.strlen(buffer)) # strlen does not count null-terminator
    print(ct.cast(buffer, ct.c_char_p).value[:20])
    
    new_json = lib.malloc(1024 * 10)
    result = lib.strncpy(new_json, buffer, size - 1)
    print(ct.cast(result, ct.c_char_p).value[:30]) # null-terminated string
    
    lib.free(buffer)
    lib.free(new_json)
[/PYTHON]
[TESTS]
# Test case 1:
assert get_struct("Person", [("name", ct.c_char * 20), ("age", ct.c_int)]).sizeof == 20

# Test case 2:
assert get_struct("Rectangle", [("width", ct.c_float), ("height", ct.c_float)]).sizeof == 8

# Test case 3:
assert get_struct("Point", [("x", ct.c_int), ("y", ct.c_int)]).sizeof == 8
[/TESTS]
