#include "ota.h"
#include <string.h>

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

void ota_init(ota_t *o, const ota_flash_t *fl, uint8_t running) {
    memset(o, 0, sizeof(*o));
    o->fl = fl;
    o->running = running;
}

static const char *begin(ota_t *o, const uint8_t *buf, size_t len) {
    if (len != OTA_BEGIN_LEN) return "begin: length is not 38";
    if (buf[1] != slot_other(o->running)) return "begin: not the inactive slot";
    uint32_t size = le32(buf + 2);
    if (size < OTA_SIZE_MIN || size > SLOT_SIZE) return "begin: size below 8 or larger than the slot";
    o->open = true;
    o->slot = buf[1];
    o->size = size;
    o->received = 0;
    o->erased = 0;
    memcpy(o->want, buf + 6, SHA256_LEN);
    sha256_init(&o->sha);
    return NULL;
}

static const char *data(ota_t *o, const uint8_t *buf, size_t len) {
    if (!o->open) return "data: no begin";
    if (len <= OTA_DATA_HDR) return "data: no bytes";
    uint32_t n = (uint32_t)(len - OTA_DATA_HDR);
    if (n > OTA_DATA_MAX) return "data: more than 240 bytes";
    if (le32(buf + 1) != o->received) return "data: offset out of order";
    if (n > o->size - o->received) return "data: past the image size";
    bool last = o->received + n == o->size;
    if (n % 4 && !last) return "data: length not a multiple of 4";
    if (o->received == 0 && n < 4) return "data: first chunk shorter than 4 bytes";

    uint32_t base = slot_addr(o->slot);
    while (o->erased < o->received + n) { /* erase blocks as the data reaches them */
        if (o->fl->erase(base + o->erased, OTA_BLOCK) != 0) {
            o->open = false;
            return "data: flash erase failed";
        }
        o->erased += OTA_BLOCK;
    }
    uint32_t *w = o->buf;
    uint32_t padded = (n + 3) & ~3u;
    memset(w, 0xFF, sizeof(o->buf));
    memcpy(w, buf + OTA_DATA_HDR, n);
    bool head = o->received == 0;
    /* The first word is kept for `end` and not programmed here at all: in flash it stays erased (0xFFFFFFFF).
     * Writing 0xFFFFFFFF now and the value at `end` programs the word twice, and CH592 flash does not take that:
     * a bit stayed unprogrammed (board v0.1, 15.12.2026). Every word is programmed once after its erase. */
    uint32_t skip = head ? 4 : 0;
    if (head) o->first = w[0];
    if (padded > skip && o->fl->write(base + o->received + skip, w + skip / 4, padded - skip) != 0) {
        o->open = false;
        return "data: flash write failed";
    }
    o->fl->read(base + o->received, w, padded); /* hash what is really in flash */
    if (head) w[0] = o->first;
    sha256_update(&o->sha, w, n);
    o->received += n;
    return NULL;
}

static const char *end(ota_t *o, size_t len, uint8_t rec[SLOT_RECORD_LEN], bool *staged) {
    if (len != 1) return "end: length is not 1";
    if (!o->open) return "end: no begin";
    if (o->received != o->size) return "end: image not complete";
    o->open = false;
    uint8_t got[SHA256_LEN];
    sha256_final(&o->sha, got);
    if (memcmp(got, o->want, SHA256_LEN) != 0) {
        /* Leave the slot unrunnable: its first word erased, so even a damaged slot record never picks it. */
        o->fl->erase(slot_addr(o->slot), OTA_BLOCK);
        return "end: SHA-256 mismatch";
    }
    /* Only now the slot gets its first word and becomes runnable. */
    uint32_t base = slot_addr(o->slot), check = 0;
    o->buf[0] = o->first;
    if (o->fl->write(base, o->buf, 4) != 0) return "end: flash write of the first word failed";
    o->fl->read(base, &check, 4);
    if (check != o->first) {
        o->fl->erase(base, OTA_BLOCK); /* a wrong `j` must never run: the slot goes back to empty */
        return "end: first word reads back wrong";
    }
    slot_record_pack(o->running, o->slot, rec);
    *staged = true;
    return NULL;
}

const char *ota_write(ota_t *o, const uint8_t *buf, size_t len, uint8_t rec[SLOT_RECORD_LEN], bool *staged) {
    *staged = false;
    if (len == 0) return "ota: empty write";
    switch (buf[0]) {
    case OTA_CMD_BEGIN: return begin(o, buf, len);
    case OTA_CMD_DATA: return data(o, buf, len);
    case OTA_CMD_END: return end(o, len, rec, staged);
    default: return "ota: unknown command";
    }
}
