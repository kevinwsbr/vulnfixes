[PYTHON]
def resolve_mask(ctx: 'Context', expr: 'ExprDef', mask_rtrn: 'int') -> bool:
    """Resolves a mask expression to an integer value.

    Args:
        ctx: Context object.
        expr: ExprDef struct containing the expression to resolve.
        mask_rtrn: Pointer to an integer variable where the resolved mask
            will be stored.

    Returns:
        True if the expression was successfully resolved, False otherwise.
    """
    left = None  # type: Optional[ExprDef]
    v = 0

    # Handle a few simple cases first
    if expr.expr.op == ExprOpType.EXPR_LITERAL:
        mask = expr.literal.value
        return True
    elif expr.expr.op == ExprOpType.EXPR_NAME:
        name = xkb_atom_text(ctx, expr.ident.ident)
        if name is None:
            log_err(ctx, "Unknown symbolic modifier %s\n", name)
            return False
        mask = MOD_BITS[name]
        return True

    # Handle more complex cases by recursively evaluating the expression tree
    left = expr.expr.left  # type: ignore
    if not resolve_mask(ctx, left, &v):
        return False

    mask = v
    switch (expr.expr.op) {
        case ExprOpType.EXPR_EQUAL:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v == mask
            break
        case ExprOpType.EXPR_NOT_EQUAL:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v != mask
            break
        case ExprOpType.EXPR_GREATER:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v > mask
            break
        case ExprOpType.EXPR_LESS:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v < mask
            break
        case ExprOpType.EXPR_GREATER_EQUAL:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v >= mask
            break
        case ExprOpType.EXPR_LESS_EQUAL:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v <= mask
            break
        case ExprOpType.EXPR_AND:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v & mask
            break
        case ExprOpType.EXPR_OR:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v | mask
            break
        case ExprOpType.EXPR_XOR:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v ^ mask
            break
        case ExprOpType.EXPR_ADD:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v + mask
            break
        case ExprOpType.EXPR_SUBTRACT:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v - mask
            break
        case ExprOpType.EXPR_MULTIPLY:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v * mask
            break
        case ExprOpType.EXPR_DIVIDE:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v / mask
            break
        case ExprOpType.EXPR_REMAINDER:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v % mask
            break
        case ExprOpType.EXPR_ASSIGN:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = v
            break
        case ExprOpType.EXPR_MOD:
            right = expr.expr.right  # type: ignore
            if not resolve_mask(ctx, right, &v):
                return False
            *mask_rtrn = mask % v
            break
    }
    return True
[/PYTHON]
