  This code defines several functions for managing a bank of RIO maps in a RIO object. Here's a brief overview of what each function does:
  
* `r_io_bank_new`: Creates a new bank with the given name and returns its ID.
* `r_io_bank_get`: Retrieves an existing bank by its ID or creates a new one if it doesn't exist. Returns NULL if the input ID is invalid.
* `r_io_bank_first`: Returns the ID of the first bank in the RIO object.
* `r_io_bank_next`: Returns the ID of the next bank after the given bank ID. If no such bank exists, returns 0.
* `r_io_bank_last_used`: Returns the ID of the last bank that was accessed.
* `r_io_bank_last_used_by_mapref`: Returns the ID of the last bank that contained a map with the given map reference. If no such bank exists, returns 0.
* `r_io_bank_add_map`: Adds a map to a bank by its ID and returns its new map ID. The map should be created using `r_io_map_new` beforehand.
* `r_io_bank_del_map`: Deletes a map from a bank by its ID. If the given bank ID does not exist or the map ID does not exist in that bank, this function does nothing.
* `r_io_bank_del`: Deletes a bank with the given ID. If no such bank exists, this function does nothing.
* `r_io_bank_drain`: Merges nearby submaps of the same map and frees unneeded tree nodes in the given bank. The bank is marked for future drainage by setting its `drain_me` flag to true. If no such bank exists, this function does nothing.
* `io_bank_has_map`: Returns whether a bank with the given ID contains a map with the given map ID. Returns false if either input ID is invalid or if the given bank does not exist.