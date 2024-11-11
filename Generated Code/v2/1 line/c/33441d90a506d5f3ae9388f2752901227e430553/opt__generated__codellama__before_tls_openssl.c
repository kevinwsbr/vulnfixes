
[PYTHON]
def get_tls_cipher_bits(client: rfbClient) -> int:
    """
    Get the number of bits used by the current TLS cipher.

    :param client: The rfbClient object.
    :return: The number of bits used by the current TLS cipher.
    """
    ssl = cast(SSL, client.tlsSession)
    cipher = SSL_get_current_cipher(ssl)
    return SSL_CIPHER_get_bits(cipher, None)
[/PYTHON]
