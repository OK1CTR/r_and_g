/**
 * @file       eltz_com.h
 * @author     OK1CTR
 * @date       Dec 25, 2026
 * @brief      Communication with R&G (Mielec) ELTZ / ETL LED information panels
 *
 * Transmit-only RS-485 link: data go out on Serial1 (GPIO2), a separate GPIO
 * switches the RS-485 driver on only while a frame is being sent.
 *
 * Frame format (see Commissioning/EltzCom.py):
 *
 *     STX  TYPE(2)  LEN(2)  PAYLOAD  CHK(2)  ETX
 *
 *     TYPE     "7F" = command, "7E" = text
 *     LEN      payload length, 2 ASCII hex digits
 *     PAYLOAD  command: 2 ASCII hex digits, e.g. "0A" = AddAlphaFrame
 *              text:    FIELD sep TEXT sep [FIELD sep TEXT sep ...]
 *     CHK      (sum of all bytes from TYPE to the end of PAYLOAD) & 0xFF,
 *              2 ASCII hex digits
 *
 * @addtogroup grEltzCom
 * @{
 */

#ifndef _ELTZ_COM_H_
#define _ELTZ_COM_H_

/* Includes ------------------------------------------------------------------*/

#include <stdint.h>
#include <stddef.h>

#include "hw_defs.h"

/* Constants -----------------------------------------------------------------*/

/*! Line baud rate (8N1) */
#define ELTZ_BAUDRATE                          9600

/*! Frame start */
#define ELTZ_STX                               0x02
/*! Frame end */
#define ELTZ_ETX                               0x03
/*! Carriage return - text separator captured from a real controller */
#define ELTZ_CR                                0x0D
/*! NUL - alternative text separator */
#define ELTZ_NUL                               0x00

/*! Message type: command / format */
#define ELTZ_TYPE_COMMAND                      "7F"
/*! Message type: data (text) */
#define ELTZ_TYPE_TEXT                         "7E"

/*! Command: AddAlphaFrame (clears the panel) */
#define ELTZ_CMD_ADD_ALPHA_FRAME               "0A"
/*! Command: RefreshScreen */
#define ELTZ_CMD_REFRESH_SCREEN                "08"

/*! Text field: single-line panel (centred text) */
#define ELTZ_FIELD_SINGLE                      "Kier"
/*! Text field: two-line panel, top line */
#define ELTZ_FIELD_LINE1                       "KierL1"
/*! Text field: two-line panel, bottom line */
#define ELTZ_FIELD_LINE2                       "KierL2"
/*! Text field: line number */
#define ELTZ_FIELD_LINE_NUMBER                 "Linia"

/*! Maximum payload length (LEN has 2 hex digits) */
#define ELTZ_MAX_PAYLOAD                       255
/*! Frame overhead: STX + TYPE(2) + LEN(2) + CHK(2) + ETX */
#define ELTZ_FRAME_OVERHEAD                    8
/*! Maximum frame length */
#define ELTZ_MAX_FRAME                         (ELTZ_MAX_PAYLOAD + ELTZ_FRAME_OVERHEAD)

/* Types ---------------------------------------------------------------------*/

/**
 * @brief One field / text pair of a text message
 */
struct eltz_field
{
    const char *field;  /*!< Field name, e.g. ELTZ_FIELD_LINE1 */
    const char *text;   /*!< Text in the panel code page (raw bytes, NUL terminated) */
};

/* Classes -------------------------------------------------------------------*/

/**
 * @brief Transmit-only RS-485 link to ELTZ panel(s)
 *
 * Usage:
 *     eltz panel;
 *     panel.init();
 *     panel.addAlphaFrame();
 *     eltz_field f[] = {{ELTZ_FIELD_LINE1, "LINKA 5"}, {ELTZ_FIELD_LINE2, "CENTRUM"}};
 *     panel.sendText(f, 2);
 *     panel.refreshScreen();
 */
class eltz
{
public:
    /**
     * @brief Constructor
     * @param dePin RS-485 driver enable pin (active high)
     * @param baudrate Line baud rate
     */
    explicit eltz(uint8_t dePin = ELTZ_DE_PIN, uint32_t baudrate = ELTZ_BAUDRATE);

    /**
     * @brief Initialize the driver enable pin (driver off) and Serial1
     */
    void init(void);

    /**
     * @brief Send any bytes; the RS-485 driver is enabled only for the transfer
     * @param data Bytes to send
     * @param len Number of bytes
     */
    void sendRaw(const uint8_t *data, size_t len);

    /**
     * @brief Build and send a generic frame
     * @param type Message type, ELTZ_TYPE_COMMAND or ELTZ_TYPE_TEXT
     * @param payload Payload bytes
     * @param len Payload length
     * @return true if sent, false if the payload is too long
     */
    bool sendFrame(const char *type, const uint8_t *payload, size_t len);

    /**
     * @brief Send a command frame (type 7F)
     * @param code Command code as ASCII hex digits, e.g. ELTZ_CMD_REFRESH_SCREEN
     * @return true if sent
     */
    bool sendCommand(const char *code);

    /**
     * @brief 7F 02 0A - AddAlphaFrame (clears the panel)
     * @return true if sent
     */
    bool addAlphaFrame(void);

    /**
     * @brief 7F 02 08 - RefreshScreen
     * @return true if sent
     */
    bool refreshScreen(void);

    /**
     * @brief Send a text frame (type 7E) with one or more field / text pairs
     * @param fields Array of field / text pairs
     * @param count Number of pairs
     * @param sep Separator after each field name and text
     * @return true if sent, false if the payload is too long
     */
    bool sendText(const eltz_field *fields, size_t count, uint8_t sep = ELTZ_CR);

    /**
     * @brief Send a text frame with a single field
     * @param text Text in the panel code page
     * @param field Field name, ELTZ_FIELD_SINGLE by default
     * @param sep Separator after the field name and text
     * @return true if sent, false if the payload is too long
     */
    bool sendText(const char *text, const char *field = ELTZ_FIELD_SINGLE, uint8_t sep = ELTZ_CR);

    /**
     * @brief Frame checksum: sum of the bytes, low byte
     * @param data Bytes between STX and CHK
     * @param len Number of bytes
     * @return Checksum
     */
    static uint8_t checksum(const uint8_t *data, size_t len);

    /**
     * @brief Build a frame STX TYPE LEN PAYLOAD CHK ETX
     * @param type Message type (2 characters)
     * @param payload Payload bytes
     * @param len Payload length
     * @param frame Output buffer of at least len + ELTZ_FRAME_OVERHEAD bytes
     * @return Frame length, 0 if the payload is too long
     */
    static size_t buildFrame(const char *type, const uint8_t *payload, size_t len, uint8_t *frame);

private:
    /*! RS-485 driver enable pin */
    uint8_t dePin;
    /*! Line baud rate */
    uint32_t baudrate;
    /*! Frame buffer */
    uint8_t frame[ELTZ_MAX_FRAME];
    /*! Payload buffer for text messages */
    uint8_t payload[ELTZ_MAX_PAYLOAD];

    /**
     * @brief Write a byte as 2 uppercase ASCII hex digits
     * @param value Byte value
     * @param out Output, 2 bytes
     */
    static void putHex(uint8_t value, uint8_t *out);
};

/* ---------------------------------------------------------------------------*/

#endif  /* _ELTZ_COM_H_ */

/** @} */
