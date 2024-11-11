// Create a virtual I/O system.
RIO *io = r_io_new ();

// Add a virtual memory bank.
r_io_bank_add (io, 0);

// Create a new map.
RIOMap *map = r_io_bank_add_map (io, 0, 0);

// Get the map at a specific virtual address.
RIOSubMap *submap = r_io_bank_get_map_at (io, 0, 0x1000);

// Delete the map.
r_io_bank_del_map (io, 0, map->id);

// Delete the bank.
r_io_bank_del (io, 0);
