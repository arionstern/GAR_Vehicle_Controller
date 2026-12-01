#include "telemetry_msg.h"

#include "../../rc_receiver_test/src/crsf.h" /* reuse its CRC-8 */

static size_t put_int(char *out, size_t n, int v)
{
    char tmp[10];
    size_t k = 0;
    unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v;

    if (v < 0) {
        out[n++] = '-';
    }
    do {
        tmp[k++] = (char)('0' + u % 10u);
        u /= 10u;
    } while (u && k < sizeof tmp);
    while (k) {
        out[n++] = tmp[--k];
    }
    return n;
}

size_t telemetry_msg_build(char out[TELEMETRY_MSG_SIZE], const telemetry_msg_t *m)
{
    static const char hex[] = "0123456789ABCDEF";
    const int fields[] = {1, m->demo, m->link_ok, m->steering_us,
                          m->throttle_us, m->link_quality, m->rssi_dbm};
    size_t n = 0;

    out[n++] = '$';
    for (size_t i = 0; i < sizeof fields / sizeof fields[0]; i++) {
        if (i) {
            out[n++] = ',';
        }
        n = put_int(out, n, fields[i]);
    }
    const uint8_t crc = crsf_crc8((const uint8_t *)&out[1], n - 1u);
    out[n++] = '*';
    out[n++] = hex[crc >> 4];
    out[n++] = hex[crc & 0xFu];
    out[n++] = '\n';
    out[n] = '\0';
    return n;
}
