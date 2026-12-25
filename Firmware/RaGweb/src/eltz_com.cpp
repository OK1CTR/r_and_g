/**
 * @file       eltz_com.cpp
 * @author     OK1CTR
 * @date       Dec 25, 2026
 * @brief      Communication with R&G (Mielec) ELTZ / ETL LED information panels
 *
 * @addtogroup grEltzCom
 * @{
 */

/* Includes ------------------------------------------------------------------*/

#include <Arduino.h>
#include <string.h>

#include "main.h"
#include "eltz_com.h"

/* Private constants ---------------------------------------------------------*/

/*! Delay after enabling the RS-485 driver before the first bit [us] */
#define ELTZ_DE_SETUP_US                       10

/* Functions -----------------------------------------------------------------*/

/*! Constructor */
eltz::eltz(uint8_t dePin, uint32_t baudrate) : dePin(dePin), baudrate(baudrate)
{
}

/*! Initialize the driver enable pin (driver off) and Serial1 */
void eltz::init(void)
{
    // driver off first, then start the TX-only UART on GPIO2
    digitalWrite(dePin, LOW);
    pinMode(dePin, OUTPUT);
    Serial1.begin(baudrate, SERIAL_8N1);
}

/*! Send any bytes; the RS-485 driver is enabled only for the transfer */
void eltz::sendRaw(const uint8_t *data, size_t len)
{
    digitalWrite(dePin, HIGH);
    delayMicroseconds(ELTZ_DE_SETUP_US);

    Serial1.write(data, len);
    Serial1.flush();
    // flush() returns when the TX FIFO is empty, the last character
    // may still be in the shift register: wait one character time (10 bits)
    delayMicroseconds((10UL * 1000000UL + baudrate - 1) / baudrate);

    digitalWrite(dePin, LOW);
}

/*! Build and send a generic frame */
bool eltz::sendFrame(const char *type, const uint8_t *payload, size_t len)
{
    size_t n = buildFrame(type, payload, len, frame);
    if (n == 0)
    {
        return false;
    }
    sendRaw(frame, n);
    return true;
}

/*! Send a command frame (type 7F) */
bool eltz::sendCommand(const char *code)
{
    return sendFrame(ELTZ_TYPE_COMMAND, (const uint8_t *)code, strlen(code));
}

/*! 7F 02 0A - AddAlphaFrame (clears the panel) */
bool eltz::addAlphaFrame(void)
{
    return sendCommand(ELTZ_CMD_ADD_ALPHA_FRAME);
}

/*! 7F 02 08 - RefreshScreen */
bool eltz::refreshScreen(void)
{
    return sendCommand(ELTZ_CMD_REFRESH_SCREEN);
}

/*! Send a text frame (type 7E) with one or more field / text pairs */
bool eltz::sendText(const eltz_field *fields, size_t count, uint8_t sep)
{
    size_t len = 0;
    for (size_t i = 0; i < count; i++)
    {
        size_t fl = strlen(fields[i].field);
        size_t tl = strlen(fields[i].text);
        if (len + fl + tl + 2 > ELTZ_MAX_PAYLOAD)
        {
            return false;
        }
        memcpy(&payload[len], fields[i].field, fl);
        len += fl;
        payload[len++] = sep;
        memcpy(&payload[len], fields[i].text, tl);
        len += tl;
        payload[len++] = sep;
    }
    return sendFrame(ELTZ_TYPE_TEXT, payload, len);
}

/*! Send a text frame with a single field */
bool eltz::sendText(const char *text, const char *field, uint8_t sep)
{
    eltz_field f = {field, text};
    return sendText(&f, 1, sep);
}

/*! Frame checksum: sum of the bytes, low byte */
uint8_t eltz::checksum(const uint8_t *data, size_t len)
{
    uint8_t sum = 0;
    for (size_t i = 0; i < len; i++)
    {
        sum += data[i];
    }
    return sum;
}

/*! Build a frame STX TYPE LEN PAYLOAD CHK ETX */
size_t eltz::buildFrame(const char *type, const uint8_t *payload, size_t len, uint8_t *frame)
{
    if (len > ELTZ_MAX_PAYLOAD)
    {
        return 0;
    }
    frame[0] = ELTZ_STX;
    frame[1] = type[0];
    frame[2] = type[1];
    putHex((uint8_t)len, &frame[3]);
    memcpy(&frame[5], payload, len);
    // checksum covers TYPE, LEN and PAYLOAD
    putHex(checksum(&frame[1], len + 4), &frame[5 + len]);
    frame[7 + len] = ELTZ_ETX;
    return len + ELTZ_FRAME_OVERHEAD;
}

/* Private functions ---------------------------------------------------------*/

/* Write a byte as 2 uppercase ASCII hex digits */
void eltz::putHex(uint8_t value, uint8_t *out)
{
    static const char digits[] = "0123456789ABCDEF";
    out[0] = digits[value >> 4];
    out[1] = digits[value & 0x0F];
}

/* ---------------------------------------------------------------------------*/

/** @} */
