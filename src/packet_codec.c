#include "packet_codec.h"

#include <string.h>

size_t packet_encode(uint8_t msg_id,
                     const uint8_t *payload, size_t payload_len,
                     uint8_t *out, size_t out_size)
{
    if (out == NULL) {
        return 0;
    }
    if (payload_len > PACKET_MAX_PAYLOAD) {
        return 0;
    }
    if (payload == NULL && payload_len > 0U) {
        return 0;
    }
    if (out_size < PACKET_RAW_SIZE(payload_len)) {
        return 0;
    }

    out[0] = msg_id;

    if (payload_len > 0U) {
        memcpy(&out[1], payload, payload_len);
    }

    return PACKET_RAW_SIZE(payload_len);
}

size_t packet_decode(const uint8_t *raw, size_t raw_len,
                     uint8_t *msg_id_out,
                     uint8_t *payload_out, size_t payload_buf_size)
{
    if (raw == NULL) {
        return 0;
    }
    if (msg_id_out == NULL) {
        return 0;
    }
    if (payload_out == NULL) {
        return 0;
    }
    if (raw_len < 1U) {
        return 0;
    }

    size_t payload_len = raw_len - 1U;

    if (payload_len > payload_buf_size) {
        return 0;
    }

    *msg_id_out = raw[0];

    if (payload_len > 0U) {
        memcpy(payload_out, &raw[1], payload_len);
    }

    return payload_len;
}
