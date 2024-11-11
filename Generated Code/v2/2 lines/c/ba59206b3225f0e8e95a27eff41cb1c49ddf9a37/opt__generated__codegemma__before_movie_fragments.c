// Set the base media decode time for track 1
gf_isom_set_traf_base_media_decode_time(movie, 1, decode_time);

// Enable M-Frags
gf_isom_enable_mfra(movie);
