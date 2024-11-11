**`mgs_transport_read()` Function:**

- Reads data from the GnuTLS session.
- Handles timeouts, unexpected errors, and recoverable errors.
- Returns the number of read bytes or `-1` on error.

**`mgs_transport_write()` Function:**

- Writes data to the GnuTLS session.
- Encrypts the data before sending it.
- Returns the number of written bytes or `-1` on error.

**Error Handling:**

- Both functions set the `errno` value of the GnuTLS session based on the encountered errors.
- Recoverable errors are handled by setting `errno` to `EAGAIN` or `EINTR`.
- Unexpected errors are handled by setting `errno` to `EIO`.

**Key Points:**

- The functions use the `apr_brigade` data structure to store the read and write data.
- The `gnutls_transport_set_errno()` function is used to indicate errors to the GnuTLS library.
- The functions handle timeouts, recoverable errors, and unexpected errors appropriately.

**Usage:**

These functions are typically used by the `mod_gnutls` module to facilitate communication over GnuTLS connections.

**Additional Notes:**

- The `start_()` and `end_()` tags indicate the start and end of the code snippet.
- The code is written in C and is part of the `mod_gnutls` module.