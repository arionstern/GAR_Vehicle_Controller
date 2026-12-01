/* PC tests for the CRSF decoder, using made-up frames. Run: make test */
#include "../src/crsf.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            printf("FAIL line %d: %s\n", __LINE__, #cond);             \
            failures++;                                                \
        }                                                              \
    } while (0)

static void push_all(crsf_t *c, const uint8_t *d, size_t n, uint32_t now)
{
    for (size_t i = 0; i < n; i++) {
        crsf_push(c, d[i], now);
    }
}

static void push_stats(crsf_t *c, uint8_t lq, uint32_t now)
{
    uint8_t f[14] = {CRSF_SYNC, 12, CRSF_TYPE_LINK_STATS, 45, 50, lq};
    f[13] = crsf_crc8(&f[2], 11);
    push_all(c, f, sizeof f, now);
}

int main(void)
{
    uint16_t ch[CRSF_NUM_CHANNELS];
    uint8_t f[CRSF_CHANNELS_FRAME];
    crsf_t c;

    /* Standard check value for CRC-8 with polynomial 0xD5. */
    CHECK(crsf_crc8((const uint8_t *)"123456789", 9) == 0xBC);

    /* Independent bit-order check: only channel 2 = 1 sets bit 11. */
    memset(ch, 0, sizeof ch);
    ch[1] = 1;
    CHECK(crsf_build_channels(f, ch) == CRSF_CHANNELS_FRAME);
    CHECK(f[0] == 0xC8 && f[1] == 24 && f[2] == 0x16);
    CHECK(f[3] == 0x00 && f[4] == 0x08 && f[5] == 0x00);

    /* Every channel survives, including the extremes. */
    for (unsigned i = 0; i < CRSF_NUM_CHANNELS; i++) {
        ch[i] = (uint16_t)((i * 137u + 172u) & 0x7FFu);
    }
    ch[0] = 0;
    ch[15] = 2047;
    crsf_build_channels(f, ch);
    crsf_init(&c);
    CHECK(!crsf_link_ok(&c, 0, 250)); /* not OK before any frame */
    push_all(&c, f, sizeof f, 1000);
    CHECK(c.channel_frames == 1 && memcmp(c.channels, ch, sizeof ch) == 0);

    /* Timeout, including when the millisecond counter wraps. */
    CHECK(crsf_link_ok(&c, 1249, 250));
    CHECK(!crsf_link_ok(&c, 1250, 250));
    push_all(&c, f, sizeof f, 0xFFFFFFF0u);
    CHECK(crsf_link_ok(&c, 0x10u, 250));
    CHECK(!crsf_link_ok(&c, 0x100u, 250));

    /* Any single flipped bit is rejected and never changes the channels. */
    for (size_t bit = 0; bit < sizeof f * 8; bit++) {
        uint8_t bad[CRSF_CHANNELS_FRAME];
        memcpy(bad, f, sizeof f);
        bad[bit / 8] ^= (uint8_t)(1u << (bit % 8));
        crsf_init(&c);
        push_all(&c, bad, sizeof bad, 1);
        CHECK(c.channel_frames == 0 && !crsf_link_ok(&c, 1, 250));
    }

    /* Recovers after junk, a bad length, and a cut-off frame. */
    const uint8_t junk[] = {0x00, 0xFF, 0xC8, 0xFF, 0xC8, 0x00, 0xC8, 0xC8};
    crsf_init(&c);
    push_all(&c, junk, sizeof junk, 1);
    push_all(&c, f, 10, 1);
    for (int i = 0; i < 4; i++) {
        push_all(&c, f, sizeof f, 2);
    }
    CHECK(c.channel_frames >= 3 && memcmp(c.channels, ch, sizeof ch) == 0);

    /* Random noise must not overrun the buffer, and frames still decode after. */
    uint32_t r = 1;
    crsf_init(&c);
    for (int i = 0; i < 200000; i++) {
        r = r * 1664525u + 1013904223u;
        crsf_push(&c, (uint8_t)(r >> 24), 1);
        CHECK(c.len < CRSF_MAX_FRAME);
    }
    uint32_t before = c.channel_frames;
    for (int i = 0; i < 4; i++) {
        push_all(&c, f, sizeof f, 5);
    }
    CHECK(c.channel_frames > before && memcmp(c.channels, ch, sizeof ch) == 0);

    /* Link statistics alone never make the link OK. */
    crsf_init(&c);
    push_stats(&c, 100, 10);
    CHECK(c.stats_seen && c.link_quality == 100 && c.rssi_dbm_neg == 45);
    CHECK(!crsf_link_ok(&c, 10, 250));

    /* They do not extend the timeout either. */
    push_all(&c, f, sizeof f, 100);
    push_stats(&c, 100, 340);
    CHECK(!crsf_link_ok(&c, 350, 250));

    /* Link quality 0 drops the link at once. New channel data restores it. */
    push_all(&c, f, sizeof f, 400);
    push_stats(&c, 0, 401);
    CHECK(!crsf_link_ok(&c, 401, 250));
    push_all(&c, f, sizeof f, 402);
    CHECK(crsf_link_ok(&c, 402, 250));

    /* A valid frame of an unknown type is ignored. */
    uint8_t other[] = {CRSF_SYNC, 3, 0x29, 0x55, 0};
    other[4] = crsf_crc8(&other[2], 2);
    crsf_init(&c);
    push_all(&c, other, sizeof other, 1);
    CHECK(c.len == 0 && c.crc_errors == 0 && !crsf_link_ok(&c, 1, 250));

    CHECK(crsf_to_us(172) == 988);
    CHECK(crsf_to_us(992) == 1500);
    CHECK(crsf_to_us(1811) == 2011);

    if (failures == 0) {
        printf("All CRSF tests passed\n");
    }
    return failures != 0;
}
