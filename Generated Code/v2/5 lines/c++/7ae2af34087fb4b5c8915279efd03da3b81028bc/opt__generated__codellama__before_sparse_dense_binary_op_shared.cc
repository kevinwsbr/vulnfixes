const Tensor* indices_t = nullptr;
const Tensor* values_t = nullptr;
const Tensor* dense_t = nullptr;
OP_REQUIRES_OK(ctx, ctx->input("dense", &dense_t));
OP_REQUIRES_OK(ctx, ctx->input("indices", &indices_t));
OP_REQUIRES_OK(ctx, ctx->input("values", &values_t));
