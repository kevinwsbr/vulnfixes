func VerifyPassphrase(passphrase string, keylen_bytes int, target_key []byte) (result bool, err error) {
    // Get the master_key
    target_master_key := target_key[:keylen_bytes]
    // Get the salt
    salt := target_key[keylen_bytes:48]
    // Get the params
    var N, r, p int32

    err = binary.Read(bytes.NewReader(target_key[48:52]), // byte 48:52 for N
        binary.LittleEndian,
        &N)
    if err != nil {
        log.Fatalf("binary.Read failed for N: %s\n", err)
        return
    }

    err = binary.Read(bytes.NewReader(target_key[52:56]), // byte 52:56 for r
        binary.LittleEndian,
        &r)
    if err != nil {
        log.Fatalf("binary.Read failed for r: %s\n", err)
        return
    }

    err = binary.Read(bytes.NewReader(target_key[56:60]), // byte 56:60 for p
        binary.LittleEndian,
        &p)
    if err != nil {
        log.Fatalf("binary.Read failed for p: %s\n", err)
        return
    }
    var source_master_key []byte
    source_master_key, err = scrypt.Key([]byte(passphrase),
        salt,
        int(N), // Must be a power of 2 greater than 1
        int(r),
        int(p), // r*p must be < 2^30
        keylen_bytes)
    if err != nil {
        log.Fatalf("Error in encrypting passphrase: %s\n", err)
        return
    }

    target_hash := target_key[60:]
    // Calculate the hash first to ensure that time spent is consistent regardless of whether the comparison fails or not.
    hash_digest := sha256.New()
    _, err = hash_digest.Write(target_key[:60])
    if err != nil {
        log.Fatalf("hash_digest.Write failed: %s\n", err)
        return
    }
    source_hash := hash_digest.Sum(nil)

    // Now compare the hashes and the master keys.
    result = bytes.Equal(source_master_key, target_master_key) &&
        bytes.Equal(target_hash, source_hash)
    return
}
