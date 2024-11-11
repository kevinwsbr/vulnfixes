unsigned char data[] = { /* your data here */ };
int len = sizeof(data);
unsigned int crc32 = calculate_crc32(data, len);
printf("CRC32: %08x\n", crc32);
