**ovl_copy_up() Function:**

The `ovl_copy_up()` function is responsible for copying up files and directories in an overlay file system. It iterates through the directory hierarchy, starting from the lowest level, and calls the `ovl_copy_up_one()` function for each directory that has not been copied up yet.

**ovl_copy_up_one() Function:**

The `ovl_copy_up_one()` function performs the actual copy-up operation for a single directory. It performs the following steps:

- Obtains the attributes of the lower directory.
- Locks the work directory and upper directory.
- Checks if the upper directory already exists.
- If the upper directory does not exist, it calls the `ovl_copy_up_locked()` function to perform the actual copy-up operation.
- Restores timestamps on the parent directory.

**ovl_copy_up_locked() Function:**

The `ovl_copy_up_locked()` function performs the actual copy-up operation in a locked state. It copies the contents of the lower directory to the upper directory, including files, directories, symbolic links, and extended attributes.

**Steps:**

1. Creates a credential object with the necessary capabilities.
2. Locks the work directory and upper directory.
3. Creates the upper directory if it doesn't exist.
4. Copies the contents of the lower directory to the upper directory.
5. Restores timestamps on the parent directory.
6. Unlocks the work directory and upper directory.

**Error Handling:**

- Returns an error if the work directory or upper directory cannot be locked.
- Returns an error if the copy-up operation fails.
- Returns 0 if the copy-up operation is successful.

**Purpose:**

The `ovl_copy_up()` function is used to copy up files and directories in an overlay file system when they are first accessed. It ensures that files are available for reading and writing.