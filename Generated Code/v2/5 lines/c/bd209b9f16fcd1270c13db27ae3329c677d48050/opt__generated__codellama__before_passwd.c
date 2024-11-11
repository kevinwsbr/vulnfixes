int sudo_passwd_verify(struct passwd *pw, char *pass, sudo_auth *auth, struct sudo_conv_callback *callback) {
    char sav, *epass;
    size_t pw_len;
    int matched = 0;

    /* An empty plain-text password must match an empty encrypted password. */
    if (pass[0] == '\0') {
        return pw_epasswd[0] ? AUTH_FAILURE : AUTH_SUCCESS;
    }

    /*
     * Truncate to 8 chars if standard DES since not all crypt()'s do this.
     * If this turns out not to be safe we will have to use OS #ifdef's (sigh).
     */
    sav = pass[8];
    pw_len = strlen(pw_epasswd);
    if (pw_len == DESLEN || HAS_AGEINFO(pw_epasswd, pw_len)) {
        pass[8] = '\0';
    }

    /*
     * Normal UN*X password check.
     * HP-UX may add aging info (separated by a ',') at the end so
     * only compare the first DESLEN characters in that case.
     */
    epass = crypt(pass, pw_epasswd);
    pass[8] = sav;
    if (epass != NULL) {
        matched = strcmp(pw_epasswd, epass) == 0 && (pw_len == DESLEN || HAS_AGEINFO(pw_epasswd, pw_len));
    }

    return matched ? AUTH_SUCCESS : AUTH_FAILURE;
}
