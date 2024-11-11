// Example usage to get the offset of sample number 123
u64 offset;
GF_Err err = stbl_GetSampleOffset(stbl, 123, &offset);

// Example usage to get the shadow sample number for sample number 456
u32 syncNum;
err = stbl_GetSampleShadow(stbl, 456, &syncNum);
