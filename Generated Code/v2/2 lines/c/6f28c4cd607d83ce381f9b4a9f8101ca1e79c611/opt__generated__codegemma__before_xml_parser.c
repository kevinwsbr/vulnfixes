// Parse an XML node and extract its bitstream data
u8 *data;
u32 data_size;
GF_Err err = gf_xml_parse_bit_sequence(xml_node, NULL, &data, &data_size);

// Check for errors
if (err) {
    // Handle error
}

// Print the bitstream data
for (int i = 0; i < data_size; i++) {
    printf("%02x", data[i]);
}
