#ifdef HAVE_CRYPT
int
sudo_passwd_verify(struct passwd *pw, char *pass, sudo_auth *auth, struct sudo_conv_callback *callback)
{
    char sav;
    char *epass;
    const char *pw_epasswd = auth->data;
    size_t pw_len = strlen(pw_epasswd);
    int matched = 0;
    debug_decl(sudo_passwd_verify, SUDOERS_DEBUG_AUTH);

    /* An empty plain-text password must match an empty encrypted password. */
    if (pass[0] == '\0') {
        debug_return_int(pw_epasswd[0] ? AUTH_FAILURE : AUTH_SUCCESS);
    }

    /* Truncate to 8 chars if standard DES since not all crypt()'s do this. */
    sav = pass[8];
    if (pw_len == DESLEN || HAS_AGEINFO(pw_epasswd, pw_len)) {
        pass[8] = '\0';
    }

    /* Normal UN*X password check. */
    epass = (char *) crypt(pass, pw_epasswd);
    if (epass != NULL) {
        size_t epass_len = strlen(epass);
        if (epass_len > pw_len) {
            debug_return_int(AUTH_FAILURE);
        }
        if (HAS_AGEINFO(pw_epasswd, pw_len) && epass_len == DESLEN) {
            matched = !strncmp(pw_epasswd, epass, DESLEN);
        } else {
            matched = !strcmp(pw_epasswd, epass);
        }
    }

    pass[8] = sav;
    debug_return_int(matched ? AUTH_SUCCESS : AUTH_FAILURE);
}
#endif
