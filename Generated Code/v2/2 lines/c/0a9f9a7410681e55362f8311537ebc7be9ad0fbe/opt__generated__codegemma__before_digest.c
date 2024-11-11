// Allocate a SHA256 digest object
struct digest *d = digest_alloc_by_algo(HASH_SHA256);

// Initialize the digest
digest_init(d);

// Update the digest with data
digest_update(d, data, length);

// Finalize the digest
unsigned char hash[32];
digest_final(d, hash);

// Verify the signature
const unsigned char signature[] = "...";
int verified = digest_verify(d, signature);

// Free the digest object
digest_free(d);
