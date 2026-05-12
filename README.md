# packet_codec

Легка бібліотека мовою C для формування та розбирання протокольних пакетів з ідентифікатором повідомлення.

## Відповідальність

| Виконує | Не виконує |
|---------|------------|
| Додає `msg_id` до payload при кодуванні | COBS кодування |
| Витягує `msg_id` та payload при декодуванні | Обчислення CRC |
| Валідація вхідних параметрів | Передача даних (UART / SPI / I2C) |

## Формат пакету

```
Вихід packet_encode:  [ msg_id : 1 байт ][ payload : N байт ]
```

Фреймінг (COBS + CRC) делегується окремій бібліотеці, наприклад [frame_codec](https://github.com/your-org/frame_codec).

## Використання

```c
#include "packet_codec.h"
#include "frame_codec.h"   /* окрема бібліотека */

/* --- Передача --- */
uint8_t raw[PACKET_RAW_SIZE(sizeof(my_data))];
size_t  raw_len = packet_encode(MSG_ID, (uint8_t *)&my_data, sizeof(my_data),
                                raw, sizeof(raw));

uint8_t frame[FRAME_ENCODED_SIZE(raw_len)];
size_t  frame_len = frame_encode(raw, raw_len, frame, sizeof(frame));

uart_send(frame, frame_len);

/* --- Прийом --- */
uint8_t raw[PACKET_RAW_SIZE(PACKET_MAX_PAYLOAD)];
size_t  raw_len = frame_decode(frame, frame_len, raw, sizeof(raw));

uint8_t msg_id;
uint8_t payload[PACKET_MAX_PAYLOAD];
size_t  payload_len = packet_decode(raw, raw_len,
                                    &msg_id, payload, sizeof(payload));
if (payload_len > 0) {
    /* обробка за msg_id */
}
```

## API

```c
/* Кодування: записує [msg_id | payload] у out.
 * Повертає кількість записаних байт, або 0 при помилці. */
size_t packet_encode(uint8_t msg_id,
                     const uint8_t *payload, size_t payload_len,
                     uint8_t *out, size_t out_size);

/* Декодування: витягує msg_id та payload із сирих байт.
 * Повертає довжину payload, або 0 при помилці. */
size_t packet_decode(const uint8_t *raw, size_t raw_len,
                     uint8_t *msg_id_out,
                     uint8_t *payload_out, size_t payload_buf_size);
```

### Макроси

| Макрос | Опис |
|--------|------|
| `PACKET_MAX_PAYLOAD` | Максимальний розмір payload: 255 байт |
| `PACKET_RAW_SIZE(n)` | Розмір вихідного буфера для `packet_encode`: `1 + n` |

### Обробка помилок

`packet_encode` повертає `0` якщо:
- `out == NULL`
- `payload == NULL` та `payload_len > 0`
- `payload_len > PACKET_MAX_PAYLOAD`
- `out_size < PACKET_RAW_SIZE(payload_len)`

`packet_decode` повертає `0` якщо:
- `raw == NULL`
- `msg_id_out == NULL`
- `payload_out == NULL`
- `raw_len < 1`
- `payload_len > payload_buf_size`

## Підключення через CMake

```cmake
add_subdirectory(libs/frame_codec)
add_subdirectory(libs/packet_codec)

target_link_libraries(my_app PRIVATE frame_codec packet_codec)
```

## Вимоги

| Параметр | Значення |
|----------|----------|
| Стандарт | C18 (`-std=c18`) |
| Динамічна пам'ять | Заборонена |
| Глобальний стан | Заборонений |
| Залежності | відсутні |
| Платформи | Cortex-M, Linux, Windows |
| Toolchain | arm-none-eabi-gcc 8+, gcc 8+, clang 7+ |

## Тести

```sh
make test
make clean
```
