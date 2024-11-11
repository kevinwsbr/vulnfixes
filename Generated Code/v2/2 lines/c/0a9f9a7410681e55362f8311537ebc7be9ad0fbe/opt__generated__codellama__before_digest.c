  This is a implementation of the `digest` module in Linux kernel. It provides several functions for computing message digests using different algorithms. The functions provided by this module are:
  1. `digest_alloc`: allocates memory for a new `struct digest`.
  2. `digest_free`: frees the memory allocated by `digest_alloc`.
  3. `digest_init`: initializes the message digest computation process.
  4. `digest_update`: updates the message digest with more data.
  5. `digest_final`: finishes the message digest computation and returns the final result.
  6. `digest_verify`: verifies that a given signature is valid for a given message digest.
  7. `digest_file`: computes the message digest of a file and returns it as an array of bytes.
  8. `digest_file_by_name`: computes the message digest of a file using the specified algorithm by name, and returns it as an array of bytes.

The module also provides several utility functions for working with message digests, such as `digest_print` which prints the given message digest in hexadecimal format to the console, and `digest_compare` which compares two given message digests and returns 1 if they are equal and 0 otherwise.

The implementation of this module is based on a set of algorithm-specific functions that perform the actual computation of the message digest. The `algo` parameter in each function specifies which algorithm to use, and the module provides a set of predefined algorithms that can be used with this function. For example, the `md5_update` function computes the MD5 hash of a given input string using the MD5 algorithm.