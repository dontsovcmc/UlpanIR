/* SHA-256 (FIPS 180-4), small and streaming: the OTA image is hashed in flash, block by block.
 * Pure logic, host tests in test/test_sha256.c. */
#ifndef SHA256_H
#define SHA256_H
#include <stddef.h>
#include <stdint.h>

#define SHA256_LEN 32

typedef struct {
    uint32_t h[8];
    uint64_t len;      /* bytes so far */
    uint8_t buf[64];
    uint8_t used;      /* bytes in buf */
} sha256_t;

void sha256_init(sha256_t *s);
void sha256_update(sha256_t *s, const void *data, size_t len);
void sha256_final(sha256_t *s, uint8_t out[SHA256_LEN]);
#endif
