**imap_check() Function:**

- The `imap_check()` function is responsible for checking a mailbox for new or modified messages.
- It takes two arguments: `idata` (a pointer to an `ImapData` struct) and `force` (a boolean flag indicating whether to force a check even if the last check was recent).
- The function first checks the `lastread` field of `idata` to determine when the last check was performed.
- If the current time is greater than `lastread` plus `ImapKeepalive` or if `force` is set, it performs the following steps:
    - Calls `imap_mailbox()` to fetch the mailbox status.
    - Parses the mailbox status response and updates the `uidnext`, `uidvalidity`, and `messages` fields of `idata`.
    - Calls `imap_examine()` to examine the mailbox.
    - Parses the mailbox examination response and updates the `uidnext`, `uidvalidity`, `messages`, and `recent` fields of `idata`.

**imap_keepalive() Function:**

- The `imap_keepalive()` function polls the current folder to keep the IMAP connection alive.
- It iterates through all `Connection` objects in the `mutt_socket_head` queue.
- If the connection is an IMAP connection and the last read time is older than `ImapKeepalive`, it calls `imap_check()` with `force` set to 1.

**imap_wait_keepalive() Function:**

- The `imap_wait_keepalive()` function waits for a process to change state.
- It sets up a signal handler for the `SIGALRM` signal and waits for the specified process to exit.
- During the wait, it calls `imap_keepalive()` periodically to keep the IMAP connection alive.

**imap_allow_reopen() and imap_disallow_reopen() Functions:**

- These functions control whether a folder can be re-opened upon expunge.
- `imap_allow_reopen()` sets the `IMAP_REOPEN_ALLOW` flag in the `reopen` field of the `ImapData` struct for the given context.
- `imap_disallow_reopen()` clears the `IMAP_REOPEN_ALLOW` flag.

**imap_account_match() Function:**

- The `imap_account_match()` function compares two Accounts by comparing their underlying IMAP connections.
- It returns `true` if the connections match, indicating that the accounts belong to the same mailbox.