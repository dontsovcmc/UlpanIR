/* Host tests for src/sha256.c: NIST FIPS 180-4 example vectors, a million 'a', streaming in odd pieces. */
#include "sha256.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c)                                                    \
    do {                                                            \
        if (!(c)) {                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);    \
            fails++;                                                \
        }                                                           \
    } while (0)

static void hex(const uint8_t d[SHA256_LEN], char out[65]) {
    for (int i = 0; i < SHA256_LEN; i++) snprintf(out + 2 * i, 3, "%02x", d[i]);
}

static int digest_is(const void *msg, size_t len, const char *want) {
    sha256_t s;
    uint8_t d[SHA256_LEN];
    char h[65];
    sha256_init(&s);
    sha256_update(&s, msg, len);
    sha256_final(&s, d);
    hex(d, h);
    return strcmp(h, want) == 0;
}

static void test_nist(void) {
    CHECK(digest_is("", 0, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    CHECK(digest_is("abc", 3, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    const char *m = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"; /* 448 bits: padding spills */
    CHECK(digest_is(m, strlen(m), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
}

static void test_million_a(void) {
    static uint8_t chunk[1000];
    memset(chunk, 'a', sizeof(chunk));
    sha256_t s;
    uint8_t d[SHA256_LEN];
    char h[65];
    sha256_init(&s);
    for (int i = 0; i < 1000; i++) sha256_update(&s, chunk, sizeof(chunk));
    sha256_final(&s, d);
    hex(d, h);
    CHECK(strcmp(h, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0") == 0);
}

/* Same result whatever the pieces (OTA hashes flash in blocks of any size). */
static void test_streaming(void) {
    uint8_t msg[1000];
    for (size_t i = 0; i < sizeof(msg); i++) msg[i] = (uint8_t)(i * 7 + 3);
    sha256_t one, many;
    uint8_t d1[SHA256_LEN], d2[SHA256_LEN];
    sha256_init(&one);
    sha256_update(&one, msg, sizeof(msg));
    sha256_final(&one, d1);
    sha256_init(&many);
    size_t pos = 0, step = 1;
    while (pos < sizeof(msg)) {
        size_t n = step < sizeof(msg) - pos ? step : sizeof(msg) - pos;
        sha256_update(&many, msg + pos, n);
        pos += n;
        step = step * 3 % 97 + 1;
    }
    sha256_final(&many, d2);
    CHECK(memcmp(d1, d2, SHA256_LEN) == 0);
}

int main(void) {
    test_nist();
    test_million_a();
    test_streaming();
    printf("test_sha256: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
