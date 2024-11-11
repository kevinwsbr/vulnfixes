[PYTHON]
def generate_code(mrb, parser, val):
    scope = Scope()
    prev_jmp = mrb.jmp
    jmpbuf = struct_mrb_jmpbuf()
    mrb.jmp = &jmpbuf

    scope.mrb = mrb
    scope.parser = parser
    scope.filename_sym = parser.filename_sym
    scope.filename_index = parser.current_filename_index

    MRB_TRY(mrb.jmp) {
        # Prepare irep
        codegen(scope, parser.tree, val)
        proc = mrb_proc_new(mrb, scope.irep)
        mrb_irep_decref(mrb, scope.irep)
        mrb_pool_close(scope.mpool)
        proc.c = None
        if mrb.c.cibase and mrb.c.cibase.proc == proc.upper:
            proc.upper = None
        mrb.jmp = prev_jmp
        return proc
    }
    MRB_CATCH(mrb.jmp) {
        mrb_irep_decref(mrb, scope.irep)
        mrb_pool_close(scope.mpool)
        mrb.jmp = prev_jmp
        return None
    }
    MRB_END_EXC(mrb.jmp)
[/PYTHON]
