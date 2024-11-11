dx = ((dx >> 8) & 0xFF) ^ crctable[(*addr) ^ (dx & 0xFF)];
