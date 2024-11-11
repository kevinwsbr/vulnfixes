// Extract all binary strings from a file
RList *strings = r_bin_file_get_strings (binfile);

// Extract binary strings within a range
RList *strings_range = r_bin_file_get_strings_range (binfile, min, from, to);
