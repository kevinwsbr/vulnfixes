FunctionDef func = FunctionDefHelper::Define({"x", "y"}, {"z"}, {"T"}, {
  Node{"Add", "add1", {{"T", DT_FLOAT}}},
  Node{"Mul", "mul1", {{"T", DT_FLOAT}}, {"add1:z", "x"}, {"z"}
});
