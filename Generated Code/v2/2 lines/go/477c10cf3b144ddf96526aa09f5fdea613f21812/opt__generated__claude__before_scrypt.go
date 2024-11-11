package scrypt

import (
	"bytes"
	"crypto/rand"
	"crypto/sha256"
	"crypto/subtle"
	"encoding/binary"
	"errors"
	"fmt"

	"golang.org/x/crypto/scrypt"
)

func EncryptPassphrase(passphrase string, keylenBytes int) ([]byte, error) {
	salt, err := generateSalt()
	if err != nil {
		return nil, fmt.Errorf("failed to generate salt: %w", err)
	}

	N := int32(16384)
	r := int32(8)
	p := int32(1)

	key, err := scrypt.Key([]byte(passphrase), salt, int(N), int(r), int(p), keylenBytes)
	if err != nil {
		return nil, fmt.Errorf("failed to encrypt passphrase: %w", err)
	}

	key = append(key, salt...)

	buf := new(bytes.Buffer)
	for _, elem := range [3]int32{N, r, p} {
		if err := binary.Write(buf, binary.LittleEndian, elem); err != nil {
			return nil, fmt.Errorf("failed to write binary: %w", err)
		}
		key = append(key, buf.Bytes()...)
		buf.Reset()
	}

	hashDigest := sha256.New()
	if _, err := hashDigest.Write(key); err != nil {
		return nil, fmt.Errorf("failed to write hash: %w", err)
	}
	hash := hashDigest.Sum(nil)
	key = append(key, hash...)

	return key, nil
}

func VerifyPassphrase(passphrase string, keylenBytes int, targetKey []byte) (bool, error) {
	if len(targetKey) < 60+keylenBytes {
		return false, errors.New("invalid target key length")
	}

	targetMasterKey := targetKey[:keylenBytes]
	salt := targetKey[keylenBytes : keylenBytes+16]

	var N, r, p int32
	if err := binary.Read(bytes.NewReader(targetKey[keylenBytes+16:keylenBytes+20]), binary.LittleEndian, &N); err != nil {
		return false, fmt.Errorf("failed to read N: %w", err)
	}
	if err := binary.Read(bytes.NewReader(targetKey[keylenBytes+20:keylenBytes+24]), binary.LittleEndian, &r); err != nil {
		return false, fmt.Errorf("failed to read r: %w", err)
	}
	if err := binary.Read(bytes.NewReader(targetKey[keylenBytes+24:keylenBytes+28]), binary.LittleEndian, &p); err != nil {
		return false, fmt.Errorf("failed to read p: %w", err)
	}

	sourceMasterKey, err := scrypt.Key([]byte(passphrase), salt, int(N), int(r), int(p), keylenBytes)
	if err != nil {
		return false, fmt.Errorf("failed to encrypt passphrase: %w", err)
	}

	targetHash := targetKey[len(targetKey)-32:]
	hashDigest := sha256.New()
	if _, err := hashDigest.Write(targetKey[:len(targetKey)-32]); err != nil {
		return false, fmt.Errorf("failed to write hash: %w", err)
	}
	sourceHash := hashDigest.Sum(nil)

	return subtle.ConstantTimeCompare(sourceMasterKey, targetMasterKey) == 1 &&
		subtle.ConstantTimeCompare(targetHash, sourceHash) == 1, nil
}

func generateSalt() ([]byte, error) {
	salt := make([]byte, 16)
	_, err := rand.Read(salt)
	if err != nil {
		return nil, fmt.Errorf("failed to generate salt: %w", err)
	}
	return salt, nil
}
