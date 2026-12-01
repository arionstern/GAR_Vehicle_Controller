/* CRSF decoder. No hardware code, so it also builds and runs on a PC. */
#ifndef CRSF_H
#define CRSF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CRSF_BAUD             420000u
#define CRSF_SYNC             0xC8u
#define CRSF_MAX_FRAME        64u
#define CRSF_TYPE_LINK_STATS  0x14u
#define CRSF_TYPE_CHANNELS    0x16u
#define CRSF_NUM_CHANNELS     16u
#define CRSF_CHANNELS_FRAME   26u

typedef struct {
    uint8_t buf[CRSF_MAX_FRAME];
    uint8_t len;

    uint16_t channels[CRSF_NUM_CHANNELS]; /* raw 11-bit values */
    uint32_t last_channels_ms;
    bool channels_valid; /* false until a good frame, and after LQ = 0 */

    bool stats_seen;
    uint8_t link_quality; /* percent */
    uint8_t rssi_dbm_neg; /* 45 means -45 dBm (antenna 1) */

    uint32_t channel_frames;
    uint32_t crc_errors;
} crsf_t;

void crsf_init(crsf_t *c);
void crsf_push(crsf_t *c, uint8_t byte, uint32_t now_ms);

/* Only channel frames keep the link alive. Link-statistics frames do not,
 * because the receiver can keep sending those after it loses the remote. */
bool crsf_link_ok(const crsf_t *c, uint32_t now_ms, uint32_t timeout_ms);

/* Raw channel value to servo-style microseconds (992 -> 1500). */
int crsf_to_us(uint16_t raw);

uint8_t crsf_crc8(const uint8_t *data, size_t len);

/* Build a channels frame for tests. Returns its length. */
size_t crsf_build_channels(uint8_t out[CRSF_CHANNELS_FRAME],
                           const uint16_t channels[CRSF_NUM_CHANNELS]);

#endif
