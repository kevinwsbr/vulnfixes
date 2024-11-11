// Example byte array
unsigned char data[] = {0x12, 0x34, 0x56, 0x78};

// Calculate the checksum
unsigned short checksum = crc(data, sizeof(data));

// Print the checksum
printf("Checksum: %04x\n", checksum);
