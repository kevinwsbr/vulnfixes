 /* Read in a 32-bit integer. */
    xcf_read_int32(info, value, number) {
      if (!xcf_readn(info, (unsigned char *)value, sizeof(*value)*number))
        return 0;
#ifdef WORDS_BIGENDIAN
      {
        size_t i;

        for (i = 0; i < number; i++)
          value[i] = ntohl(value[i]);
      }
#endif
      return sizeof(*value)*number;
    }