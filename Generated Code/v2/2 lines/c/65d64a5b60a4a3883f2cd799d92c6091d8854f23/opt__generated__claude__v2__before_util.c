/**
 * imap_get_parent - Get an IMAP folder's parent
 * @param output Buffer for the result
 * @param mbox   Mailbox whose parent is to be determined
 * @param olen   Length of the buffer
 * @param delim  Path delimiter
 */
void imap_get_parent(char *output, const char *mbox, size_t olen, char delim)
{
  int n;

  /* Make a copy of the mailbox name, but only if the pointers are different */
  if (mbox != output)
    mutt_str_strfcpy(output, mbox, olen);

  n = mutt_str_strlen(output);

  /* Let's go backwards until the next delimiter */
  for (n--; n >= 0 && output[n] != delim; n--)
    ;

  if (n > 0)
  {
    /* Strip the trailing delimiter */
    output[n] = '\0';
  }
  else if (n == 0)
  {
    /* Root folder */
    output[0] = delim;
    output[1] = '\0';
  }
  else
  {
    /* Error case or empty string */
    output[0] = '\0';
  }
}
