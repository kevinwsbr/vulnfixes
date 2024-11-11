if (map_addr >= EFUSE_MAP_LEN) {
  dev_warn(dev, "Invalid EFUSE map address %04x\n", map_addr);
  return -EINVAL;
}
