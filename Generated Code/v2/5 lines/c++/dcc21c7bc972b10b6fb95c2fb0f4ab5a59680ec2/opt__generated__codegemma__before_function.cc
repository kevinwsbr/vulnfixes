FunctionDef Define(const string& name, gtl::ArraySlice<string> arg_def,
                   gtl::ArraySlice<string> ret_def,
                   gtl::ArraySlice<string> attr_def,
                   gtl::ArraySlice<Node> node_def) {
  // ... (Code from the original problem)

  // Generate gradients in reverse topological order.
  for (int i = node_def.size() - 1; i >= 0; --i) {
    NodeDef* n = node_def[i];

    // Get the gradient creator for this operation.
    Creator creator;
    TF_CHECK_OK(gradient::GetOpGradientCreator(n->op(), &creator)) << n->op();

    // Create gradients for the inputs.
    vector<Tensor> grads;
    grads.resize(n->input().size());
    for (int j = 0; j < n->input().size(); ++j) {
      grads[j] = creator(n->input(j), n->attrs());
    }

    // ... (Code from the original problem)
  }

  // ... (Code from the original problem)
}
