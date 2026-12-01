/* Builds the telemetry messages sent to the ESP32. No hardware code.
 * The format is described in telemetry_dashboard/telemetry_link.h. */
#ifndef TELEMETRY_MSG_H
#define TELEMETRY_MSG_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TELEMETRY_MSG_SIZE 64u

typedef struct {
    bool demo;
    bool link_ok;
    int steering_us;
    int throttle_us;
    int link_quality;
    int rssi_dbm;
} telemetry_msg_t;

/* Writes one message ending in '\n' and a zero byte. Returns its length
 * without the zero byte. Values must be within the ranges in the format. */
size_t telemetry_msg_build(char out[TELEMETRY_MSG_SIZE], const telemetry_msg_t *m);

#ifdef __cplusplus
}
#endif

#endif
