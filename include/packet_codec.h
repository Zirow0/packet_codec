#ifndef PACKET_CODEC_H
#define PACKET_CODEC_H

#include <stdint.h>
#include <stddef.h>

/* Максимальний розмір payload (байт) */
#define PACKET_MAX_PAYLOAD  255U

/* Розмір вихідного буфера для packet_encode: msg_id(1) + payload */
#define PACKET_RAW_SIZE(payload_len)  (1U + (payload_len))

/* ----------------------------------------------------------------
 * packet_encode
 *   msg_id      — ідентифікатор повідомлення (0x00..0xFF)
 *   payload     — дані payload (може бути NULL якщо payload_len == 0)
 *   payload_len — кількість байт payload (0..PACKET_MAX_PAYLOAD)
 *   out         — вихідний буфер (мінімум PACKET_RAW_SIZE(payload_len))
 *   out_size    — розмір вихідного буфера
 *
 *   Повертає: кількість байт у out
 *             0 — помилка
 * ---------------------------------------------------------------- */
size_t packet_encode(uint8_t msg_id,
                     const uint8_t *payload, size_t payload_len,
                     uint8_t *out, size_t out_size);

/* ----------------------------------------------------------------
 * packet_decode
 *   raw              — сирі байти [msg_id | payload] (вихід frame_decode)
 *   raw_len          — довжина raw
 *   msg_id_out       — вихідний параметр: msg_id
 *   payload_out      — вихідний буфер для payload
 *   payload_buf_size — розмір payload_out
 *
 *   Повертає: кількість байт у payload_out
 *             0 — помилка або NULL
 * ---------------------------------------------------------------- */
size_t packet_decode(const uint8_t *raw, size_t raw_len,
                     uint8_t *msg_id_out,
                     uint8_t *payload_out, size_t payload_buf_size);

#endif /* PACKET_CODEC_H */
