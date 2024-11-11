
[PYTHON]
def slice_build_parent_slice(slice: str) -> str:
    """
    Build the parent slice of a given slice.

    :param slice: The name of the slice.
    :return: The parent slice of the given slice.
    """
    if slice == SPECIAL_ROOT_SLICE:
        return ""

    # Remove '.slice' from the end of the slice name
    return slice[:-len(SPECIAL_SUFFIX)]
[/PYTHON]

[TESTS]
# Test case 1:
assert slice_build_parent_slice("foo") == ""

# Test case 2:
assert slice_build_parent_slice("foo.slice") == "foo"

# Test case 3:
assert slice_build_parent_slice("foo-bar.slice") == "foo-bar"

# Test case 4:
assert slice_build_parent_slice(SPECIAL_ROOT_SLICE) == ""
[/TESTS]
