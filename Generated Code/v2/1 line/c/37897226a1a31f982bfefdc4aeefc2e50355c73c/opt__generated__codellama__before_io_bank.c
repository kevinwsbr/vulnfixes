  This looks like a collection of functions for managing the submaps of a bank in R2. Here's a breakdown of what each function does:
  
* `r_io_bank_add_map` Adds a map to a bank and returns its ID.
* `r_io_bank_get_map` Returns a pointer to the map with the given ID, if any.
* `r_io_bank_has_map` Returns whether the bank has a map with the given ID.
* `r_io_bank_del_map` Deletes a map from a bank.
* `r_io_bank_drain` Merges nearby submaps and frees unneeded tree nodes.
* `r_io_bank_del` Deletes a bank.
* `r_io_bank_first` Returns the ID of the first bank in the list.
* `r_io_bank_last` Returns the ID of the last bank in the list.
* `r_io_bank_next` Returns the ID of the next bank after the given one.
* `r_io_bank_prev` Returns the ID of the previous bank before the given one.

The functions that start with `r_io_bank_get` take a `ut32` parameter for the bank's ID and return a pointer to the corresponding `RIOBank` struct if found, or NULL otherwise.

The functions that start with `r_io_bank_has` take a `ut32` parameter for the map's ID and return whether the bank has a map with that ID or not.

The `r_io_bank_add_map` function takes a `RIOMap *` pointer as an argument and returns its new ID if successful, or -1 on error. It also adds the given map to the bank's list of maps.

The `r_io_bank_del_map` function takes a `ut32` parameter for the map's ID and deletes it from the bank. It returns nothing.

The `r_io_bank_drain` function merges nearby submaps that have a map ref to the same map, and frees unneeded tree nodes. It takes no arguments.

The `r_io_bank_del` function deletes a bank. It takes a `ut32` parameter for the bank's ID.

The functions that start with `r_io_bank_first`, `r_io_bank_last`, and `r_io_bank_next` return the IDs of the first, last, and next banks in the list, respectively. They take no arguments and return `ut32`.