static int try_read_command_negotiate(conn *c) {
    assert(c->protocol == negotiating_prot);
    assert(c != NULL);
    assert(c->rcurr <= (c->rbuf + c->rsize));
    assert(c->rbytes > 0);

    // Add a limit to the number of protocol negotiation attempts
    const int MAX_NEGOTIATE_ATTEMPTS = 3;
    static int negotiate_attempts = 0;

    if (negotiate_attempts >= MAX_NEGOTIATE_ATTEMPTS) {
        fprintf(stderr, "Too many protocol negotiation attempts\n");
        conn_set_state(c, conn_closing);
        return 0;
    }

    negotiate_attempts++;

    if ((unsigned char)c->rbuf[0] == (unsigned char)PROTOCOL_BINARY_REQ) {
        c->protocol = binary_prot;
        c->try_read_command = try_read_command_binary;
    } else {
        // authentication doesn't work with negotiated protocol.
        c->protocol = ascii_prot;
        c->try_read_command = try_read_command_ascii;
    }

    if (settings.verbose > 1) {
        fprintf(stderr, "%d: Client using the %s protocol\n", c->sfd,
                prot_text(c->protocol));
    }

    negotiate_attempts = 0; // Reset the counter after successful negotiation

    return c->try_read_command(c);
}
