[PYTHON]
def onig_parse_make_tree(pattern: str, reg: Any) -> tuple[int, Any]:
    """Oniguruma's `onig_parse_make_tree` function.

    Parameters:
        pattern (str): The regular expression to parse.
        reg (Any): The regex object from Oniguruma.

    Returns:
        tuple[int, Any]: A tuple containing the result code and the root node of
            the parsed tree.
    """
    # Get the encoding and syntax options from the regex object.
    encoding = reg.enc
    syntax = reg.syntax

    # Create a scan environment to hold information about the parsing process.
    env = ScanEnv()

    # Initialize the scan environment with the given options.
    onig_scan_env_init(env, encoding, 0)

    # Set the syntax options in the scan environment.
    onig_set_syntax(env, syntax)

    # Parse the regular expression and create a tree from it.
    root = None
    returncode, error = onig_parse_make_tree(pattern, reg, env)

    # If an error occurred during parsing, set the error message in the regex object.
    if returncode < 0:
        onig_scan_env_set_error_string(env, returncode, error, None)

    # Return a tuple containing the result code and the root node of the parsed tree.
    return (returncode, root)
[/PYTHON]
