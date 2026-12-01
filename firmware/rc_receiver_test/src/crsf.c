#include "crsf.h"

/* Frame: [sync] [length] [type] [payload...] [crc]
 * "length" counts type + payload + crc. The CRC covers type + payload. */
#define CRSF_MIN_LENGTH       2u
#define CHANNELS_LENGTH       24u
#define LINK_STATS_LENGTH     12u

void crsf_init(crsf_t *c)
{
    *c = (crsf_t){0};
}

uint8_t crsf_crc8(const uint8_t *data, size_t len)
{
    uint8_t crc = 0;
    while (len--) {
        crc ^= *data++;
        for (int i = 0; i < 8; i++) {
            crc = (uint8_t)((crc << 1) ^ ((crc & 0x80u) ? 0xD5 : 0));
        }
    }
    return crc;
}

static void drop(crsf_t *c, uint8_t n)
{
    for (uint8_t i = n; i < c->len; i++) {
        c->buf[i - n] = c->buf[i];
    }
    c->len = (uint8_t)(c->len - n);
}

static void handle_frame(crsf_t *c, uint32_t now_ms)
{
    const uint8_t length = c->buf[1];
    const uint8_t type = c->buf[2];
    const uint8_t *p = &c->buf[3];

    if (type == CRSF_TYPE_CHANNELS && length == CHANNELS_LENGTH) {
        /* 16 channels of 11 bits each, lowest bit first. */
        uint32_t bits = 0;
        unsigned nbits = 0;
        for (unsigned ch = 0; ch < CRSF_NUM_CHANNELS; ch++) {
            while (nbits < 11u) {
                bits |= (uint32_t)*p++ << nbits;
                nbits += 8u;
            }
            c->channels[ch] = (uint16_t)(bits & 0x7FFu);
            bits >>= 11;
            nbits -= 11u;
        }
        c->last_channels_ms = now_ms;
        c->channels_valid = true;
        c->channel_frames++;
    } else if (type == CRSF_TYPE_LINK_STATS && length == LINK_STATS_LENGTH) {
        c->rssi_dbm_neg = p[0];
        c->link_quality = p[2];
        c->stats_seen = true;
        if (c->link_quality == 0) {
            c->channels_valid = false; /* the next channels frame restores it */
        }
    }
}

void crsf_push(crsf_t *c, uint8_t byte, uint32_t now_ms)
{
    c->buf[c->len++] = byte;

    /* On any bad frame, drop one byte and look again. That way a real frame
     * hidden behind a false start is still found. */
    while (c->len > 0) {
        if (c->buf[0] != CRSF_SYNC) {
            drop(c, 1);
            continue;
        }
        if (c->len < 2) {
            return;
        }
        const uint8_t length = c->buf[1];
        if (length < CRSF_MIN_LENGTH || length > CRSF_MAX_FRAME - 2u) {
            drop(c, 1);
            continue;
        }
        const uint8_t total = (uint8_t)(length + 2u);
        if (c->len < total) {
            return;
        }
        if (crsf_crc8(&c->buf[2], length - 1u) != c->buf[total - 1u]) {
            c->crc_errors++;
            drop(c, 1);
            continue;
        }
        handle_frame(c, now_ms);
        drop(c, total);
    }
}

bool crsf_link_ok(const crsf_t *c, uint32_t now_ms, uint32_t timeout_ms)
{
    /* Unsigned subtraction stays correct when the millisecond counter wraps. */
    return c->channels_valid && (now_ms - c->last_channels_ms) < timeout_ms;
}

int crsf_to_us(uint16_t raw)
{
    return ((int)raw - 992) * 5 / 8 + 1500;
}

size_t crsf_build_channels(uint8_t out[CRSF_CHANNELS_FRAME],
                           const uint16_t channels[CRSF_NUM_CHANNELS])
{
    size_t n = 0;
    uint32_t bits = 0;
    unsigned nbits = 0;

    out[n++] = CRSF_SYNC;
    out[n++] = CHANNELS_LENGTH;
    out[n++] = CRSF_TYPE_CHANNELS;
    for (unsigned ch = 0; ch < CRSF_NUM_CHANNELS; ch++) {
        bits |= (uint32_t)(channels[ch] & 0x7FFu) << nbits;
        nbits += 11u;
        while (nbits >= 8u) {
            out[n++] = (uint8_t)bits;
            bits >>= 8;
            nbits -= 8u;
        }
    }
    out[n] = crsf_crc8(&out[2], n - 2u);
    return n + 1u;
}
