 These functions are part of a larger library or application that manages I/O operations and memory maps. They deal with managing banks of memory maps (`RIOBank`), individual submaps (`RIOSubMap`), and map references (`RIOMapRef`). Here's an overview of what each function does, along with some explanations:

1. **r_io_bank_get_map_at**: This function retrieves the map associated with a given address in a specified bank. It first finds the submap that contains the given address and then returns the corresponding map reference.

2. **r_io_bank_del_map**: Deletes a specific map from a bank. It locates the map by its ID, removes it from the list of map references in the bank, and optionally deletes related submaps if they exist.

3. **r_io_bank_del**: Deletes an entire bank by its ID. This involves removing the bank from the internal storage and updating the current bank reference if necessary.

4. **r_io_bank_drain**: Merges adjacent or nearby submaps that share the same map reference, optimizing memory usage by reducing redundant nodes in a red-black tree structure.

5. **io_bank_has_map**: Checks if a specific map is part of a given bank's map references list. This function returns `true` if the map exists in the bank and `false` otherwise.

These functions are crucial for maintaining and managing memory maps within an I/O system, ensuring that operations can be performed efficiently with correct address mappings to their respective resources. They handle both creation, deletion, and querying of these maps and banks, which is essential for applications where multiple memory spaces need to be accessed or emulated in a controlled manner.