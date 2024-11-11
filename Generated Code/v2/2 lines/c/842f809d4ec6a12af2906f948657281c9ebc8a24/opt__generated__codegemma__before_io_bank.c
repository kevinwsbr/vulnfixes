// Create a new map in bank 0 at address 0x1000
RIOSubMap *map = r_io_bank_new_map(io, 0, 0x1000);

// Delete the map with mapid 0 from bank 0
r_io_bank_del_map(io, 0, 0);

// Delete bank 0
r_io_bank_del(io, 0);
