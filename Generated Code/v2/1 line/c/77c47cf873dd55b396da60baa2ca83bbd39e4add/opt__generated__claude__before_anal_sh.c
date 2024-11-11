#include <string.h>
#include <r_types.h>
#include <r_lib.h>
#include <r_asm.h>
#include <r_anal.h>

#define API static

#define LONG_SIZE 4
#define WORD_SIZE 2
#define BYTE_SIZE 1

// Macro definitions omitted for brevity

static ut64 disarm_12bit_offset(RAnalOp *op, unsigned int insoff) {
    ut64 off = insoff;
    if ((off & 0x0800) == 0x0800) {
        off |= ~0xFFF;
    }
    return op->addr + (off << 1) + 4;
}

static ut64 disarm_8bit_offset(ut64 pc, ut32 offs) {
    ut64 off = offs;
    if ((off & 0x80) == 0x80) {
        off |= ~0xFF;
    }
    return (off << 1) + pc + 4;
}

static char *regs[] = {"r0","r1","r2","r3","r4","r5","r6","r7","r8","r9","r10","r11","r12","r13","r14","r15","pc"};

static RAnalValue *anal_fill_ai_rg(RAnal *anal, int idx) {
    RAnalValue *ret = r_anal_value_new();
    if (ret && idx >= 0 && idx < 17) {
        ret->reg = r_reg_get(anal->reg, regs[idx], R_REG_TYPE_GPR);
    }
    return ret;
}

static RAnalValue *anal_fill_im(RAnal *anal, st32 v) {
    RAnalValue *ret = r_anal_value_new();
    if (ret) {
        ret->imm = v;
    }
    return ret;
}

static RAnalValue *anal_fill_reg_disp_mem(RAnal *anal, int reg, st64 delta, st64 size) {
    RAnalValue *ret = anal_fill_ai_rg(anal, reg);
    if (ret) {
        ret->memref = size;
        ret->delta = delta * size;
    }
    return ret;
}

static RAnalValue *anal_fill_reg_ref(RAnal *anal, int reg, st64 size){
    RAnalValue *ret = anal_fill_ai_rg(anal, reg);
    if (ret) {
        ret->memref = size;
    }
    return ret;
}

static RAnalValue *anal_fill_r0_reg_ref(RAnal *anal, int reg, st64 size){
    RAnalValue *ret = anal_fill_ai_rg(anal, 0);
    if (ret && reg >= 0 && reg < 17) {
        ret->regdelta = r_reg_get(anal->reg, regs[reg], R_REG_TYPE_GPR);
        ret->memref = size;
    }
    return ret;
}

static RAnalValue *anal_pcrel_disp_mov(RAnal* anal, RAnalOp* op, ut8 disp, int size){
    RAnalValue *ret = r_anal_value_new();
    if (ret) {
        if (size == 2) {
            ret->base = op->addr + 4;
            ret->delta = disp << 1;
        } else {
            ret->base = (op->addr + 4) & ~0x03;
            ret->delta = disp << 2;
        }
    }
    return ret;
}

static RAnalValue *anal_regrel_jump(RAnal* anal, RAnalOp* op, ut8 reg){
    RAnalValue *ret = r_anal_value_new();
    if (ret && reg < 17) {
        ret->reg = r_reg_get(anal->reg, regs[reg], R_REG_TYPE_GPR);
        ret->base = op->addr + 4;
    }
    return ret;
}

// Function implementations omitted for brevity

static int sh_op(RAnal *anal, RAnalOp *op, ut64 addr, const ut8 *data, int len) {
    if (!data || len < 2)
        return 0;
    memset(op, 0, sizeof(RAnalOp));
    op->addr = addr;
    op->type = R_ANAL_OP_TYPE_UNK;
    op->jump = op->fail = -1;
    op->ptr = op->val = -1;

    op->size = 2;

    ut8 op_MSB = anal->big_endian ? data[0] : data[1];
    ut8 op_LSB = anal->big_endian ? data[1] : data[0];
    ut16 opcode = (ut16)(op_MSB << 8 | op_LSB);
    int idx = (op_MSB >> 4) & 0x0F;
    if (idx < 16 && first_nibble_decode[idx]) {
        return first_nibble_decode[idx](anal, op, opcode);
    }
    return op->size;
}

// Rest of the code remains unchanged
