/* radare - LGPL - Copyright 2017 - pancake, cgvwzq */

// http://webassembly.org/docs/binary-encoding/#module-structure

#include <r_asm.h>
#include <r_lib.h>
#include <string.h>

#include "../../asm/arch/wasm/wasm.h"
#include "../../bin/format/wasm/wasm.h"

static WasmOpDef opcodes[256] = {
    // ... (opcodes array remains unchanged)
};

int wasm_asm(const char *str, unsigned char *buf, int buf_len) {
    // TODO: add immediates assembly
    int i = 0, len = -1;
    char tmp[R_ASM_BUFSIZE];
    while (str[i] != ' ' && i < buf_len && i < R_ASM_BUFSIZE - 1) {
        tmp[i] = str[i];
        i++;
    }
    tmp[i] = 0;
    for (i = 0; i < 0xff; i++) {
        WasmOpDef *opdef = &opcodes[i];
        if (opdef->txt) {
            if (!strcmp(opdef->txt, tmp)) {
                buf[0] = i;
                return 1;
            }
        }
    }
    return len;
}

int wasm_dis(WasmOp *op, const unsigned char *buf, int buf_len) {
    if (!op || !buf || buf_len <= 0) {
        return -1;
    }

    op->len = 1;
    op->op = buf[0];
    if (op->op > 0xbf) {
        return 1;
    }
    // add support for extension opcodes (SIMD + atomics)
    WasmOpDef *opdef = &opcodes[op->op];
    switch (op->op) {
        // ... (cases for opcodes remain unchanged)
    case WASM_OP_BRTABLE:
        {
            ut32 count = 0, *table = NULL, def = 0;
            size_t n = read_u32_leb128(buf + 1, buf + buf_len, &count);
            if (!(n > 0 && n < buf_len)) {
                goto err;
            }
            if (count > (buf_len - n) / sizeof(ut32)) {
                goto err;
            }
            table = calloc(count, sizeof(ut32));
            if (!table) {
                goto err;
            }
            int i = 0;
            op->len += n;
            for (i = 0; i < count; i++) {
                n = read_u32_leb128(buf + op->len, buf + buf_len, &table[i]);
                if (!(op->len + n <= buf_len)) {
                    free(table);
                    goto err;
                }
                op->len += n;
            }
            n = read_u32_leb128(buf + op->len, buf + buf_len, &def);
            if (!(n > 0 && n + op->len < buf_len)) {
                free(table);
                goto err;
            }
            op->len += n;
            snprintf(op->txt, R_ASM_BUFSIZE, "%s %d ", opdef->txt, count);
            for (i = 0; i < count && strlen(op->txt) + 10 < R_ASM_BUFSIZE; i++) {
                int optxtlen = strlen(op->txt);
                snprintf(op->txt + optxtlen, R_ASM_BUFSIZE - optxtlen, "%d ", table[i]);
            }
            snprintf(op->txt + strlen(op->txt), R_ASM_BUFSIZE - strlen(op->txt), "%d", def);
            free(table);
            break;
        }
        // ... (remaining cases remain unchanged)
    default:
        goto err;
    }

    return op->len;

err:
    op->len = 1;
    snprintf(op->txt, R_ASM_BUFSIZE, "invalid");
    return op->len;
}
