static int em_bsf_c(struct x86_emulate_ctxt *ctxt)
{
    /* If src is zero, do not writeback, but update flags */
    if (ctxt->src.val == 0) {
        ctxt->dst.type = OP_NONE;
        // Set ZF flag to 1
        ctxt->eflags |= X86_EFLAGS_ZF;
    } else {
        // Clear ZF flag
        ctxt->eflags &= ~X86_EFLAGS_ZF;
        // Perform BSF operation
        ctxt->dst.val = __ffs(ctxt->src.val);
    }
    return X86EMUL_CONTINUE;
}

static int em_bsr_c(struct x86_emulate_ctxt *ctxt)
{
    /* If src is zero, do not writeback, but update flags */
    if (ctxt->src.val == 0) {
        ctxt->dst.type = OP_NONE;
        // Set ZF flag to 1
        ctxt->eflags |= X86_EFLAGS_ZF;
    } else {
        // Clear ZF flag
        ctxt->eflags &= ~X86_EFLAGS_ZF;
        // Perform BSR operation
        ctxt->dst.val = __fls(ctxt->src.val);
    }
    return X86EMUL_CONTINUE;
}
