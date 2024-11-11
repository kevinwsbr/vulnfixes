 These functions are part of a larger C library for handling I/O operations in radare2. The code defines several API functions to manage banks and maps within those banks, including adding, deleting, and checking for map presence. Below is a detailed explanation of each function:

1. **get_map_at(RIO *io, const ut32 bankid, ut64 addr)**:
   - This function retrieves the map at a specific address within a given bank.
   - It first checks if the `io` is valid and then gets the specified bank using `r_io_bank_get`.
   - It searches for the submap that contains the provided address using `r_crbtree_find_node`.
   - If found, it returns the corresponding map; otherwise, it returns `NULL`.

2. **r_io_bank_del_map(RIO *io, const ut32 bankid, const ut32 mapid)**:
   - This function deletes a map with a given ID from a specified bank.
   - It first ensures the `io` is valid and then retrieves both the bank and the map using `r_io_bank_get` and `r_io_map_get`.
   - It iterates through the list of map references in the bank to find the one with the given ID, deletes the associated submaps from the C-RBTREE, removes the map reference from the list, and finally breaks out of the loop.

3. **r_io_bank_del(RIO *io, const ut32 bankid)**:
   - This function deletes a bank with a given ID.
   - It ensures `io` is valid and then uses `r_id_storage_delete` to remove the bank from the bank storage.
   - If the deleted bank was the current bank (`io->bank`), it sets the new current bank to the first available bank using `r_io_bank_first`.

4. **r_io_bank_drain(RIO *io, const ut32 bankid)**:
   - This function merges nearby submaps that reference the same map and frees unnecessary tree nodes.
   - It starts by ensuring `io` is valid and retrieves the specified bank.
   - It iterates through the C-RBTREE of submaps in the bank, merging adjacent submaps if they have the same map reference and deleting them from the tree.
   - Finally, it marks the bank as not needing further draining.

5. **io_bank_has_map(RIO *io, const ut32 bankid, const ut32 mapid)**:
   - This function checks if a bank contains a specific map.
   - It first ensures `io` is valid and then retrieves the specified bank.
   - It iterates through the list of map references in the bank to check if any reference has the given map ID, returning `true` if found and `false` otherwise.

These functions collectively manage the storage and retrieval of maps within banks, allowing for efficient manipulation and querying of map data.