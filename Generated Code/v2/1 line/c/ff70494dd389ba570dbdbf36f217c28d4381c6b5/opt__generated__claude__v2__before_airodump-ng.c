char * sanitize_xml(unsigned char * text, int length)
{
    int i;
    size_t len;
    unsigned char * pos;
    char * newpos;
    char * newtext = NULL;
    if (text != NULL && length > 0) {
        len = 6 * length;
        newtext = (char *)calloc(1, (len + 1) * sizeof(char)); // Make sure we have enough space
        if (newtext == NULL) {
            return NULL; // Handle allocation failure
        }
        pos = text;
        for (i = 0; i < length && strlen(newtext) < len; ++i, ++pos) {
            switch (*pos) {
                case '&':
                    strncat(newtext, "&amp;", len - strlen(newtext));
                    break;
                case '<':
                    strncat(newtext, "&lt;", len - strlen(newtext));
                    break;
                case '>':
                    strncat(newtext, "&gt;", len - strlen(newtext));
                    break;
                case '\'':
                    strncat(newtext, "&apos;", len - strlen(newtext));
                    break;
                case '"':
                    strncat(newtext, "&quot;", len - strlen(newtext));
                    break;
                default:
                    if ( isprint((int)(*pos)) || (*pos)>127 ) {
                        newtext[strlen(newtext)] = *pos;
                    } else {
                        newtext[strlen(newtext)] = '\\';
                        newpos = newtext + strlen(newtext);
                        snprintf(newpos, len - strlen(newtext), "%3u", *pos);
                    }
                    break;
            }
        }
        newtext[len] = '\0'; // Ensure null-termination
    }

    return newtext;
}
