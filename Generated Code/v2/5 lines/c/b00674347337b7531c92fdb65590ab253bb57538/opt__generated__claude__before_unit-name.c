/* SPDX-License-Identifier: LGPL-2.1-or-later */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "alloc-util.h"
#include "glob-util.h"
#include "hexdecoct.h"
#include "path-util.h"
#include "special.h"
#include "string-util.h"
#include "strv.h"
#include "unit-name.h"

#define VALID_CHARS ":-_.\\"
#define VALID_CHARS_WITH_AT "@" VALID_CHARS
#define VALID_CHARS_GLOB VALID_CHARS_WITH_AT "[]!-*?"
#define UNIT_NAME_MAX 256

bool unit_name_is_valid(const char *n, UnitNameFlags flags) {
    const char *e, *i, *at;

    if (!n || flags == 0 || strlen(n) >= UNIT_NAME_MAX)
        return false;

    e = strrchr(n, '.');
    if (!e || e == n)
        return false;

    if (unit_type_from_string(e + 1) < 0)
        return false;

    for (i = n, at = NULL; i < e; i++) {
        if (*i == '@' && !at)
            at = i;
        if (!strchr("@" VALID_CHARS, *i))
            return false;
    }

    if (at == n)
        return false;

    if ((flags & UNIT_NAME_PLAIN) && !at)
        return true;

    if ((flags & UNIT_NAME_INSTANCE) && at && e > at + 1)
        return true;

    if ((flags & UNIT_NAME_TEMPLATE) && at && e == at + 1)
        return true;

    return false;
}

bool unit_prefix_is_valid(const char *p) {
    return p && *p && in_charset(p, VALID_CHARS);
}

bool unit_instance_is_valid(const char *i) {
    return i && *i && in_charset(i, "@" VALID_CHARS);
}

bool unit_suffix_is_valid(const char *s) {
    return s && s[0] == '.' && unit_type_from_string(s + 1) >= 0;
}

int unit_name_to_prefix(const char *n, char **ret) {
    const char *p;
    char *s;

    if (!n || !ret || !unit_name_is_valid(n, UNIT_NAME_ANY))
        return -EINVAL;

    p = strchr(n, '@');
    if (!p)
        p = strrchr(n, '.');

    if (!p)
        return -EINVAL;

    s = strndup(n, p - n);
    if (!s)
        return -ENOMEM;

    *ret = s;
    return 0;
}

int unit_name_to_instance(const char *n, char **ret) {
    const char *p, *d;

    if (!n)
        return -EINVAL;

    if (!unit_name_is_valid(n, UNIT_NAME_ANY))
        return -EINVAL;

    p = strchr(n, '@');
    if (!p) {
        if (ret)
            *ret = NULL;
        return UNIT_NAME_PLAIN;
    }

    p++;

    d = strrchr(p, '.');
    if (!d)
        return -EINVAL;

    if (ret) {
        char *i = strndup(p, d-p);
        if (!i)
            return -ENOMEM;
        *ret = i;
    }
    return d > p ? UNIT_NAME_INSTANCE : UNIT_NAME_TEMPLATE;
}

int unit_name_to_prefix_and_instance(const char *n, char **ret) {
    const char *d;
    char *s;

    if (!n || !ret || !unit_name_is_valid(n, UNIT_NAME_ANY))
        return -EINVAL;

    d = strrchr(n, '.');
    if (!d)
        return -EINVAL;

    s = strndup(n, d - n);
    if (!s)
        return -ENOMEM;

    *ret = s;
    return 0;
}

UnitType unit_name_to_type(const char *n) {
    const char *e;

    if (!n || !unit_name_is_valid(n, UNIT_NAME_ANY))
        return _UNIT_TYPE_INVALID;

    e = strrchr(n, '.');
    if (!e)
        return _UNIT_TYPE_INVALID;

    return unit_type_from_string(e + 1);
}

int unit_name_change_suffix(const char *n, const char *suffix, char **ret) {
    char *s;
    size_t a, b;
    const char *e;

    if (!n || !suffix || !ret || !unit_name_is_valid(n, UNIT_NAME_ANY) || !unit_suffix_is_valid(suffix))
        return -EINVAL;

    e = strrchr(n, '.');
    if (!e)
        return -EINVAL;

    a = e - n;
    b = strlen(suffix);

    s = malloc(a + b + 1);
    if (!s)
        return -ENOMEM;

    memcpy(s, n, a);
    memcpy(s + a, suffix, b + 1);

    if (!unit_name_is_valid(s, UNIT_NAME_ANY)) {
        free(s);
        return -EINVAL;
    }

    *ret = s;
    return 0;
}

int unit_name_build(const char *prefix, const char *instance, const char *suffix, char **ret) {
    UnitType type;

    if (!prefix || !suffix || !ret || suffix[0] != '.')
        return -EINVAL;

    type = unit_type_from_string(suffix + 1);
    if (type < 0)
        return -EINVAL;

    return unit_name_build_from_type(prefix, instance, type, ret);
}

int unit_name_build_from_type(const char *prefix, const char *instance, UnitType type, char **ret) {
    char *s;
    const char *ut;

    if (!prefix || type < 0 || type >= _UNIT_TYPE_MAX || !ret || !unit_prefix_is_valid(prefix))
        return -EINVAL;

    ut = unit_type_to_string(type);

    if (instance) {
        if (!unit_instance_is_valid(instance))
            return -EINVAL;

        s = malloc(strlen(prefix) + 1 + strlen(instance) + 1 + strlen(ut) + 1);
        if (!s)
            return -ENOMEM;

        sprintf(s, "%s@%s.%s", prefix, instance, ut);
    } else {
        s = malloc(strlen(prefix) + 1 + strlen(ut) + 1);
        if (!s)
            return -ENOMEM;

        sprintf(s, "%s.%s", prefix, ut);
    }

    if (!unit_name_is_valid(s, instance ? UNIT_NAME_INSTANCE : UNIT_NAME_PLAIN)) {
        free(s);
        return -EINVAL;
    }

    *ret = s;
    return 0;
}

char *unit_name_escape(const char *f) {
    char *r, *t;

    if (!f)
        return NULL;

    r = malloc(strlen(f) * 4 + 1);
    if (!r)
        return NULL;

    t = r;

    if (*f == '.') {
        t = do_escape_char(*f, t);
        f++;
    }

    for (; *f; f++) {
        if (*f == '/')
            *(t++) = '-';
        else if (*f == '-' || *f == '\\' || !strchr(VALID_CHARS, *f))
            t = do_escape_char(*f, t);
        else
            *(t++) = *f;
    }

    *t = 0;
    return r;
}

int unit_name_unescape(const char *f, char **ret) {
    char *r, *t;
    const char *orig_f;

    if (!f || !ret)
        return -EINVAL;

    r = malloc(strlen(f) + 1);
    if (!r)
        return -ENOMEM;

    t = r;
    orig_f = f;

    while (*f) {
        if (*f == '-')
            *(t++) = '/';
        else if (*f == '\\') {
            if (f[1] != 'x' || !isxdigit((unsigned char)f[2]) || !isxdigit((unsigned char)f[3])) {
                free(r);
                return -EINVAL;
            }
            *(t++) = (char) ((unhexchar(f[2]) << 4) | unhexchar(f[3]));
            f += 3;
        } else
            *(t++) = *f;
        f++;
    }

    *t = 0;
    *ret = r;
    return 0;
}

int unit_name_path_escape(const char *f, char **ret) {
    char *p, *s;

    if (!f || !ret)
        return -EINVAL;

    p = strdup(f);
    if (!p)
        return -ENOMEM;

    path_simplify(p, false);

    if (!*p || streq(p, "/"))
        s = strdup("-");
    else {
        if (!path_is_normalized(p)) {
            free(p);
            return -EINVAL;
        }

        s = unit_name_escape(skip_leading_chars(p, "/"));
    }

    free(p);

    if (!s)
        return -ENOMEM;

    *ret = s;
    return 0;
}

int unit_name_path_unescape(const char *f, char **ret) {
    char *s;
    int r;

    if (!f || !*f)
        return -EINVAL;

    if (streq(f, "-")) {
        s = strdup("/");
        if (!s)
            return -ENOMEM;
    } else {
        char *w;

        r = unit_name_unescape(f, &w);
        if (r < 0)
            return r;

        if (w[0] == '/' || strchr(w, '/')) {
            free(w);
            return -EINVAL;
        }

        s = malloc(strlen(w) + 2);
        if (!s) {
            free(w);
            return -ENOMEM;
        }

        s[0] = '/';
        strcpy(s + 1, w);
        free(w);

        if (!path_is_normalized(s)) {
            free(s);
            return -EINVAL;
        }
    }

    if (ret)
        *ret = s;
    else
        free(s);

    return 0;
}

int unit_name_replace_instance(const char *f, const char *i, char **ret) {
    char *s;
    const char *p, *e;
    size_t a, b;

    if (!f || !i || !ret || !unit_name_is_valid(f, UNIT_NAME_INSTANCE|UNIT_NAME_TEMPLATE) || !unit_instance_is_valid(i))
        return -EINVAL;

    p = strchr(f, '@');
    e = strrchr(f, '.');

    if (!p || !e)
        return -EINVAL;

    a = p - f;
    b = strlen(i);

    s = malloc(a + 1 + b + strlen(e) + 1);
    if (!s)
        return -ENOMEM;

    memcpy(s, f, a + 1);
    memcpy(s + a + 1, i, b);
    strcpy(s + a + 1 + b, e);

    if (!unit_name_is_valid(s, UNIT_NAME_INSTANCE)) {
        free(s);
        return -EINVAL;
    }

    *ret = s;
    return 0;
}

int unit_name_template(const char *f, char **ret) {
    const char *p, *e;
    char *s;
    size_t a;

    if (!f || !ret || !unit_name_is_valid(f, UNIT_NAME_INSTANCE|UNIT_NAME_TEMPLATE))
        return -EINVAL;

    p = strchr(f, '@');
    e = strrchr(f, '.');

    if (!p || !e)
        return -EINVAL;

    a = p - f;

    s = malloc(a + 1 + strlen(e) + 1);
    if (!s)
        return -ENOMEM;

    memcpy(s, f, a + 1);
    strcpy(s + a + 1, e);

    *ret = s;
    return 0;
}

int unit_name_from_path(const char *path, const char *suffix, char **ret) {
    char *p, *s;
    int r;

    if (!path || !suffix || !ret || !unit_suffix_is_valid(suffix))
        return -EINVAL;

    r = unit_name_path_escape(path, &p);
    if (r < 0)
        return r;

    s = malloc(strlen(p) + strlen(suffix) + 1);
    if (!s) {
        free(p);
        return -ENOMEM;
    }

    strcpy(s, p);
    strcat(s, suffix);
    free(p);

    if (strlen(s) >= UNIT_NAME_MAX) {
        free(s);
        return -ENAMETOOLONG;
    }

    if (!unit_name_is_valid(s, UNIT_NAME_PLAIN)) {
        free(s);
        return -EINVAL;
    }

    *ret = s;
    return 0;
}

int unit_name_from_path_instance(const char *prefix, const char *path, const char *suffix, char **ret) {
    char *p, *s;
    int r;

    if (!prefix || !path || !suffix || !ret || !unit_prefix_is_valid(prefix) || !unit_suffix_is_valid(suffix))
        return -EINVAL;

    r = unit_name_path_escape(path, &p);
    if (r < 0)
        return r;

    s = malloc(strlen(prefix) + 1 + strlen(p) + strlen(suffix) + 1);
    if (!s) {
        free(p);
        return -ENOMEM;
    }

    sprintf(s, "%s@%s%s", prefix, p, suffix);
    free(p);

    if (strlen(s) >= UNIT_NAME_MAX) {
        free(s);
        return -ENAMETOOLONG;
    }

    if (!unit_name_is_valid(s, UNIT_NAME_INSTANCE)) {
        free(s);
        return -EINVAL;
    }

    *ret = s;
    return 0;
}

int unit_name_to_path(const char *name, char **ret) {
    char *prefix;
    int r;

    if (!name)
        return -EINVAL;

    r = unit_name_to_prefix(name, &prefix);
    if (r < 0)
        return r;

    r = unit_name_path_unescape(prefix, ret);
    free(prefix);
    return r;
}

static bool do_escape_mangle(const char *f, bool allow_globs, char *t) {
    const char *valid_chars;
    bool mangled = false;

    if (!f || !t)
        return false;

    valid_chars = allow_globs ? VALID_CHARS_GLOB : VALID_CHARS_WITH_AT;

    for (; *f; f++)
        if (*f == '/') {
            *(t++) = '-';
            mangled = true;
        } else if (!strchr(valid_chars, *f)) {
            t = do_escape_char(*f, t);
            mangled = true;
        } else
            *(t++) = *f;
    *t = 0;

    return mangled;
}

int unit_name_mangle_with_suffix(const char *name, const char *operation, UnitNameMangle flags, const char *suffix, char **ret) {
    char *s;
    bool mangled;

    if (!name || !suffix || !ret || !unit_suffix_is_valid(suffix))
        return -EINVAL;

    if (isempty(name))
        return -EINVAL;

    if (unit_name_is_valid(name, UNIT_NAME_ANY))
        goto good;

    if (string_is_glob(name) && in_charset(name, VALID_CHARS_GLOB)) {
        if (flags & UNIT_NAME_MANGLE_GLOB)
            goto good;
    }

    if (is_device_path(name)) {
        int r = unit_name_from_path(name, ".device", ret);
        if (r >= 0)
            return 1;
        if (r != -EINVAL)
            return r;
    }

    if (path_is_absolute(name)) {
        int r = unit_name_from_path(name, ".mount", ret);
        if (r >= 0)
            return 1;
        if (r != -EINVAL)
            return r;
    }

    s = malloc(strlen(name) * 4 + strlen(suffix) + 1);
    if (!s)
        return -ENOMEM;

    mangled = do_escape_mangle(name, flags & UNIT_NAME_MANGLE_GLOB, s);

    if ((!(flags & UNIT_NAME_MANGLE_GLOB) || !string_is_glob(s)) && unit_name_to_type(s) < 0)
        strcat(s, suffix);

    if (!FLAGS_SET(flags, UNIT_NAME_MANGLE_GLOB) && !unit_name_is_valid(s, UNIT_NAME_ANY)) {
        free(s);
        return -EINVAL;
    }

    *ret = s;
    return mangled ? 1 : 0;

good:
    s = strdup(name);
    if (!s)
        return -ENOMEM;

    *ret = s;
    return 0;
}

int slice_build_parent_slice(const char *slice, char **ret) {
    char *s, *dash;
    int r;

    if (!slice || !ret)
        return -EINVAL;

    if (!slice_name_is_valid(slice))
        return -EINVAL;

    if (streq(slice, SPECIAL_ROOT_SLICE)) {
        *ret = NULL;
        return 0;
    }

    s = strdup(slice);
    if (!s)
        return -ENOMEM;

    dash = strrchr(s, '-');
    if (dash)
        strcpy(dash, ".slice");
    else {
        free(s);
        r = strdup_to(&s, SPECIAL_ROOT_SLICE);
        if (r < 0)
            return r;
    }

    *ret = s;
    return 1;
}

int slice_build_subslice(const char *slice, const char *name, char **ret) {
    char *subslice;

    if (!slice || !name || !ret)
        return -EINVAL;

    if (!slice_name_is_valid(slice))
        return -EINVAL;

    if (!unit_prefix_is_valid(name))
        return -EINVAL;

    if (streq(slice, SPECIAL_ROOT_SLICE)) {
        subslice = malloc(strlen(name) + 7);
        if (!subslice)
            return -ENOMEM;
        sprintf(subslice, "%s.slice", name);
    } else {
        const char *e;

        e = endswith(slice, ".slice");
        if (!e)
            return -EINVAL;

        subslice = malloc((e - slice) + 1 + strlen(name) + 7);
        if (!subslice)
            return -ENOMEM;

        sprintf(subslice, "%.*s-%s.slice", (int)(e - slice), slice, name);
    }

    *ret = subslice;
    return 0;
}

bool slice_name_is_valid(const char *name) {
    const char *p, *e;
    bool dash = false;

    if (!name)
        return false;

    if (!unit_name_is_valid(name, UNIT_NAME_PLAIN))
        return false;

    if (streq(name, SPECIAL_ROOT_SLICE))
        return true;

    e = endswith(name, ".slice");
    if (!e)
        return false;

    for (p = name; p < e; p++) {
        if (*p == '-') {
            if (p == name)
                return false;
            if (dash)
                return false;
            dash = true;
        } else
            dash = false;
    }

    return !dash;
}
