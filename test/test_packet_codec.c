#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "packet_codec.h"

/* ------------------------------------------------------------------ */
static int s_run    = 0;
static int s_passed = 0;

#define CHECK(cond, msg)                                                \
    do {                                                                \
        s_run++;                                                        \
        if (cond) {                                                     \
            s_passed++;                                                 \
            printf("  PASS  %s\n", (msg));                             \
        } else {                                                        \
            printf("  FAIL  %s  [line %d]\n", (msg), __LINE__);       \
        }                                                               \
    } while (0)

/* ------------------------------------------------------------------ helpers */

#define MAX_PAYLOAD  PACKET_MAX_PAYLOAD

static void fill_counter(uint8_t *buf, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        buf[i] = (uint8_t)(i & 0xFF);
    }
}

/* ------------------------------------------------------------------ tests */

static void suite_roundtrip(void)
{
    printf("\n[Round-trip]\n");

    uint8_t raw[PACKET_RAW_SIZE(MAX_PAYLOAD)];
    uint8_t out[MAX_PAYLOAD];
    uint8_t msg_id;

    /* Різні msg_id: 0x00, 0x01, 0xFF */
    {
        uint8_t d[] = {0xDE, 0xAD};
        const uint8_t ids[] = {0x00, 0x01, 0xFF};
        for (size_t k = 0; k < sizeof(ids); k++) {
            size_t n = packet_encode(ids[k], d, sizeof d, raw, sizeof raw);
            CHECK(n == PACKET_RAW_SIZE(sizeof d), "encode msg_id variant");
            size_t plen = packet_decode(raw, n, &msg_id, out, sizeof out);
            CHECK(plen == sizeof d &&
                  msg_id == ids[k] &&
                  memcmp(d, out, plen) == 0,
                  "decode msg_id variant");
        }
    }

    /* Короткий payload */
    {
        uint8_t d[5];
        fill_counter(d, sizeof d);
        size_t n = packet_encode(0x42, d, sizeof d, raw, sizeof raw);
        CHECK(n == PACKET_RAW_SIZE(sizeof d), "encode counter len=5");
        size_t plen = packet_decode(raw, n, &msg_id, out, sizeof out);
        CHECK(plen == sizeof d &&
              msg_id == 0x42 &&
              memcmp(d, out, plen) == 0,
              "decode counter len=5");
    }

    /* Середній payload */
    {
        uint8_t d[100];
        fill_counter(d, sizeof d);
        size_t n = packet_encode(0x10, d, sizeof d, raw, sizeof raw);
        CHECK(n == PACKET_RAW_SIZE(sizeof d), "encode counter len=100");
        size_t plen = packet_decode(raw, n, &msg_id, out, sizeof out);
        CHECK(plen == sizeof d && memcmp(d, out, plen) == 0,
              "decode counter len=100");
    }

    /* Максимальний payload (255 байт) */
    {
        uint8_t d[MAX_PAYLOAD];
        fill_counter(d, sizeof d);
        size_t n = packet_encode(0xAB, d, sizeof d, raw, sizeof raw);
        CHECK(n == PACKET_RAW_SIZE(MAX_PAYLOAD), "encode max payload len=255");
        size_t plen = packet_decode(raw, n, &msg_id, out, sizeof out);
        CHECK(plen == MAX_PAYLOAD &&
              msg_id == 0xAB &&
              memcmp(d, out, plen) == 0,
              "decode max payload len=255");
    }
}

static void suite_zeros_in_payload(void)
{
    printf("\n[Zeros in payload]\n");

    uint8_t raw[PACKET_RAW_SIZE(MAX_PAYLOAD)];
    uint8_t out[MAX_PAYLOAD];
    uint8_t msg_id;

    {
        uint8_t d[20];
        memset(d, 0x00, sizeof d);
        size_t n = packet_encode(0x01, d, sizeof d, raw, sizeof raw);
        CHECK(n == PACKET_RAW_SIZE(sizeof d), "encode all-zeros payload");
        size_t plen = packet_decode(raw, n, &msg_id, out, sizeof out);
        CHECK(plen == sizeof d && memcmp(d, out, plen) == 0,
              "decode all-zeros payload");
    }

    {
        uint8_t d[] = {0x00, 0xAA, 0x00, 0x00, 0xBB, 0x00};
        size_t n = packet_encode(0x02, d, sizeof d, raw, sizeof raw);
        CHECK(n == PACKET_RAW_SIZE(sizeof d), "encode sparse-zeros payload");
        size_t plen = packet_decode(raw, n, &msg_id, out, sizeof out);
        CHECK(plen == sizeof d && memcmp(d, out, plen) == 0,
              "decode sparse-zeros payload");
    }
}

static void suite_empty_payload(void)
{
    printf("\n[Empty payload]\n");

    uint8_t raw[PACKET_RAW_SIZE(0)];
    uint8_t out[4];
    uint8_t msg_id = 0xFF;

    size_t n = packet_encode(0x00, NULL, 0, raw, sizeof raw);
    CHECK(n == 1U, "encode empty payload → 1 byte (only msg_id)");

    size_t plen = packet_decode(raw, n, &msg_id, out, sizeof out);
    CHECK(plen == 0U && msg_id == 0x00, "decode empty payload → 0 bytes");
}

static void suite_errors(void)
{
    printf("\n[Error cases]\n");

    uint8_t d[10];
    fill_counter(d, sizeof d);

    uint8_t raw[PACKET_RAW_SIZE(MAX_PAYLOAD)];
    uint8_t out[MAX_PAYLOAD];
    uint8_t msg_id;

    size_t n = packet_encode(0x01, d, sizeof d, raw, sizeof raw);

    /* encode: NULL out */
    CHECK(packet_encode(0x01, d, sizeof d, NULL, sizeof raw) == 0,
          "encode NULL out → 0");

    /* encode: payload == NULL, len > 0 */
    CHECK(packet_encode(0x01, NULL, 1, raw, sizeof raw) == 0,
          "encode payload=NULL, len>0 → 0");

    /* encode: payload_len > PACKET_MAX_PAYLOAD */
    CHECK(packet_encode(0x01, d, PACKET_MAX_PAYLOAD + 1, raw, sizeof raw) == 0,
          "encode payload_len > MAX → 0");

    /* encode: out_size замалий */
    CHECK(packet_encode(0x01, d, sizeof d, raw,
                        PACKET_RAW_SIZE(sizeof d) - 1) == 0,
          "encode out_size too small → 0");

    /* encode: payload=NULL, len=0 — дозволено */
    CHECK(packet_encode(0x01, NULL, 0, raw, sizeof raw) == 1U,
          "encode payload=NULL, len=0 → 1 (msg_id only)");

    /* decode: NULL raw */
    CHECK(packet_decode(NULL, n, &msg_id, out, sizeof out) == 0,
          "decode NULL raw → 0");

    /* decode: NULL msg_id_out */
    CHECK(packet_decode(raw, n, NULL, out, sizeof out) == 0,
          "decode NULL msg_id_out → 0");

    /* decode: NULL payload_out */
    CHECK(packet_decode(raw, n, &msg_id, NULL, sizeof out) == 0,
          "decode NULL payload_out → 0");

    /* decode: raw_len == 0 */
    CHECK(packet_decode(raw, 0, &msg_id, out, sizeof out) == 0,
          "decode raw_len=0 → 0");

    /* decode: payload_buf_size замалий */
    CHECK(packet_decode(raw, n, &msg_id, out, sizeof d - 1) == 0,
          "decode payload_buf_size too small → 0");
}

/* ------------------------------------------------------------------ main */
int main(void)
{
    printf("=== packet_codec test suite ===\n");

    suite_roundtrip();
    suite_zeros_in_payload();
    suite_empty_payload();
    suite_errors();

    printf("\n=== %d / %d passed ===\n", s_passed, s_run);
    return (s_passed == s_run) ? 0 : 1;
}
