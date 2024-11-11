int main() {
    char *escaped_name;
    char *parent_slice;
    char *subslice;

    // Escape an invalid unit name
    int r = do_escape_mangle("invalid-name", 0, &escaped_name);

    // Build the parent slice name
    r = slice_build_parent_slice("example.slice", &parent_slice);

    // Create a subslice name
    r = slice_build_subslice("example.slice", "my-unit", &subslice);

    // Validate a slice name
    bool is_valid = slice_name_is_valid("valid-slice");

    // Free allocated memory
    // ...

    return 0;
}
