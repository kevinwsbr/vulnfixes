package scrypt

import (
	"bytes"
	"crypto/rand"
	"crypto/sha256"
	"encoding/binary"
	"log"

	"code.google.com/p/go.crypto/scrypt"
)

// EncryptPassphrase returns a keylen_bytes+60 bytes of encrypted text
// from the input passphrase.
// It runs the scrypt function for this.
func EncryptPassphrase(passphrase string, keylen_bytes int) (key []byte, err error) {
	// Generate salt
	salt := generateSalt()
	// Set params
	var N int32 = 16384
	var r int32 = 8
	var p int32 = 1

	// Generate key
	key, err = scrypt.Key([]byte(passphrase),
		salt,
		int(N), // Must be a power of 2 greater than 1
		int(r),
		int(p), // r*p must be < 2^30
		keylen_bytes)
	if err != nil {
		log.Fatalf("Error in encrypting passphrase: %s\n", err)
		return
	}

	// Appending the salt
	key = append(key, salt...)

	// Encoding the params to be stored
	buf := new(bytes.Buffer)
	for _, elem := range [3]int32{N, r, p} {
		err = binary.Write(buf, binary.LittleEndian, elem)
		if err != nil {
			log.Fatalf("binary.Write failed: %s\n", err)
			return
		}
		key = append(key, buf.Bytes()...)
		buf.Reset()
	}

	// appending the sha-256 of the entire header at the end
	hash_digest := sha256.New()
	hash_digest.Write(key)
	if err != nil {
		log.Fatalf("hash_digest.Write failed: %s\n", err)
		return
	}
	source_hash := hash_digest.Sum(nil)
	key = append(key, source_hash...)

	return
}

func generateSalt() (salt []byte) {
	salt = make([]byte, 16)
	_, err := rand.Read(salt)
	if err != nil {
		log.Fatalf("Error in generating salt: %s\n", err)
		return
	}
	return
}
