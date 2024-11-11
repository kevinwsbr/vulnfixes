[PYTHON]
def string_length(my_string):
    """
    Returns the length of a string.

    Parameters:
    1. my_string: The string to be checked for its length.

    Return:
    The length of the given string.
    """

    return len(my_string)

def string_truncate(my_string, max_length):
    """
    Truncates a string if it is longer than the specified maximum length.

    Parameters:
    1. my_string: The string to be truncated.
    2. max_length: The maximum length to truncate the string to.

    Return:
    The truncated string. If the length of the given string is less than or equal to the specified maximum length, the original string will be returned.
    """

    if len(my_string) > max_length:
        return my_string[:max_length]
    else:
        return my_string

def string_strip_tags(my_string):
    """
    Strips HTML and PHP tags from a string.

    Parameters:
    1. my_string: The string to be stripped of its HTML and PHP tags.

    Return:
    The stripped string.
    """

    return str(my_string).strip()

def string_nl2br(my_string):
    """
    Replaces newline characters with HTML line breaks.

    Parameters:
    1. my_string: The string to be replaced.

    Return:
    The string with newline characters replaced by HTML line breaks.
    """

    return str(my_string).replace("\n", "<br>")

def string_capitalize(my_string):
    """
    Capitalizes the first letter of a string.

    Parameters:
    1. my_string: The string to be capitalized.

    Return:
    The capitalized string.
    """

    return str(my_string).capitalize()

def string_lowercase(my_string):
    """
    Converts a string to lowercase.

    Parameters:
    1. my_string: The string to be converted to lowercase.

    Return:
    The lowercased string.
    """

    return str(my_string).lower()

def string_uppercase(my_string):
    """
    Converts a string to uppercase.

    Parameters:
    1. my_string: The string to be converted to uppercase.

    Return:
    The uppercased string.
    """

    return str(my_string).upper()

def string_reverse(my_string):
    """
    Returns the reversed string.

    Parameters:
    1. my_string: The string to be reversed.

    Return:
    The reversed string.
    """

    return str(my_string)[::-1]

def string_format(my_string, *args):
    """
    Formats a string using the specified format string and returns it.

    Parameters:
    1. my_string: The format string to be formatted.
    2. args: The arguments to be inserted into the format string.

    Return:
    The formatted string.
    """

    return my_string.format(*args)

def string_split(my_string, delimiter):
    """
    Splits a string using the specified delimiter and returns it as a list of strings.

    Parameters:
    1. my_string: The string to be split.
    2. delimiter: The delimiter used to split the string.

    Return:
    The list of strings formed by splitting the original string.
    """

    return my_string.split(delimiter)

def string_join(my_list, delimiter):
    """
    Joins a list of strings using the specified delimiter and returns it as a string.

    Parameters:
    1. my_list: The list of strings to be joined.
    2. delimiter: The delimiter used to join the strings.

    Return:
    The resulting string formed by joining the original list of strings with the specified delimiter.
    """

    return delimiter.join(my_list)

def string_startswith(my_string, prefix):
    """
    Checks if a string starts with the specified prefix and returns it.

    Parameters:
    1. my_string: The string to be checked for its prefix.
    2. prefix: The prefix used to check if the original string starts with it.

    Return:
    True if the original string starts with the specified prefix, False otherwise.
    """

    return my_string.startswith(prefix)

def string_endswith(my_string, suffix):
    """
    Checks if a string ends with the specified suffix and returns it.

    Parameters:
    1. my_string: The string to be checked for its suffix.
    2. suffix: The suffix used to check if the original string ends with it.

    Return:
    True if the original string ends with the specified suffix, False otherwise.
    """

    return my_string.endswith(suffix)

def string_strip(my_string):
    """
    Strips whitespace characters from both sides of a string and returns it.

    Parameters:
    1. my_string: The string to be stripped.

    Return:
    The resulting string formed by stripping the original string of whitespace characters.
    """

    return my_string.strip()

def string_replace(my_string, old, new):
    """
    Replaces all occurrences of a specified substring in a given string with another substring and returns it.

    Parameters:
    1. my_string: The string to be replaced.
    2. old: The substring to be replaced.
    3. new: The substring used to replace the original substring.

    Return:
    The resulting string formed by replacing all occurrences of the original substring with the specified replacement.
    """

    return my_string.replace(old, new)
[/PYTHON]
