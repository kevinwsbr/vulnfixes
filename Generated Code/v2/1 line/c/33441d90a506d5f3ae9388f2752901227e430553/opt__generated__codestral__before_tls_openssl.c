 The given code is a part of the TigerVNC server library. It contains functions for setting up Transport Layer Security (TLS) connections between the server and clients, as well as functions for reading from and writing to these TLS connections. The functions handle various aspects of the TLS handshake, such as determining whether anonymous or X509 credentials are needed based on the authentication scheme used, and setting up and freeing TLS sessions.

   Here's a breakdown of what each function does:

* `SetupTLS` initializes the TLS session for a client by determining whether anonymous or X509 credentials are needed, setting up the SSL context, and performing the TLS handshake. It returns TRUE if the handshake was successful, and FALSE otherwise.

* `ReadFromTLS` reads data from an existing TLS connection into a buffer provided by the caller. If there is no data available to be read, it sets the `errno` variable to indicate this and returns -1. Otherwise, it returns the number of bytes that were successfully read.

* `WriteToTLS` writes data to an existing TLS connection from a buffer provided by the caller. It continues writing until all of the data has been sent or an error occurs. If an error occurs, it sets the `errno` variable and returns -1. Otherwise, it returns the number of bytes that were successfully written.

* `FreeTLS` cleans up resources associated with a TLS connection by freeing any allocated memory for OpenSSL locking callbacks and closing the SSL session.

* `GetTLSCipherBits` retrieves information about the cipher used in an existing TLS connection, such as the number of bits in the key used to encrypt the data. This function is only available if the server was compiled with SASL support.