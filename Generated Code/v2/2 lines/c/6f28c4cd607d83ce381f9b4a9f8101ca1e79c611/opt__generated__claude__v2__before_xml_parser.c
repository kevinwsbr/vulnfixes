static char *xml_translate_xml_string(char *str)
{
    char *value;
    u32 size, i, j;
    if (!str || !strlen(str)) return NULL;
    size = 500;
    value = (char *)gf_malloc(sizeof(char) * size);
    if (!value) return NULL;
    i = j = 0;
    while (str[i]) {
        if (j+20 >= size) {
            size += 500;
            char *new_value = (char *)gf_realloc(value, sizeof(char)*size);
            if (!new_value) {
                gf_free(value);
                return NULL;
            }
            value = new_value;
        }
        if (str[i] == '&') {
            if (str[i+1]=='#') {
                char szChar[20], *end;
                u16 wchar[2];
                u32 val, _len;
                const unsigned short *srcp;
                strncpy(szChar, str+i, 19);
                szChar[19] = 0;
                end = strchr(szChar, ';');
                if (!end) break;
                end[1] = 0;
                i += (u32) strlen(szChar);
                wchar[1] = 0;
                if (szChar[2]=='x')
                    sscanf(szChar, "&#x%x;", &val);
                else
                    sscanf(szChar, "&#%u;", &val);
                wchar[0] = val;
                srcp = wchar;
                _len = gf_utf8_wcstombs(&value[j], size - j, &srcp);
                if (_len == GF_UTF8_FAIL) _len = 0;
                j += _len;
            }
            else if (!strnicmp(&str[i], "&amp;", sizeof(char)*5)) {
                if (j + 1 < size) {
                    value[j] = '&';
                    j++;
                }
                i+= 5;
            }
            else if (!strnicmp(&str[i], "&lt;", sizeof(char)*4)) {
                if (j + 1 < size) {
                    value[j] = '<';
                    j++;
                }
                i+= 4;
            }
            else if (!strnicmp(&str[i], "&gt;", sizeof(char)*4)) {
                if (j + 1 < size) {
                    value[j] = '>';
                    j++;
                }
                i+= 4;
            }
            else if (!strnicmp(&str[i], "&apos;", sizeof(char)*6)) {
                if (j + 1 < size) {
                    value[j] = '\'';
                    j++;
                }
                i+= 6;
            }
            else if (!strnicmp(&str[i], "&quot;", sizeof(char)*6)) {
                if (j + 1 < size) {
                    value[j] = '\"';
                    j++;
                }
                i+= 6;
            } else {
                if (j + 1 < size) {
                    value[j] = str[i];
                    j++;
                }
                i++;
            }
        } else {
            if (j + 1 < size) {
                value[j] = str[i];
                j++;
            }
            i++;
        }
    }
    if (j < size) {
        value[j] = 0;
    } else {
        value[size - 1] = 0;
    }
    return value;
}
