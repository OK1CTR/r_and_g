/**
 * @file       hw_defs.h
 * @author     OK1CTR
 * @date       Dec 25, 2026
 * @brief      Hardware definitions
 *
 * @addtogroup grHwDefs
 * @{
 */

#ifndef _HW_DEFS_H_
#define _HW_DEFS_H_

/* Defines -------------------------------------------------------------------*/

/*! Serial baud rate */
#define SERIAL_BAUD  115200

/*! ELTZ panel RS-485 data output: Serial1 TX, fixed to GPIO2 (D4) by the ESP8266 */
#define ELTZ_TX_PIN  2
/*! ELTZ panel RS-485 driver enable (DE + /RE), active high: GPIO14 (D5).
    Keeps a stable low level at boot, so the boot log on GPIO2 does not reach the bus. */
#define ELTZ_DE_PIN  14

/* Macros --------------------------------------------------------------------*/

/*! Check software timer for 32-bit unsigned timeout constant */
#define timer_expired(a) (millis() - (a) < 0x7fffffff)
/*! Set the software timer */
#define timer_set(a,b) (a) = millis() + (b)
/*! Find if software timer is running */
#define is_timer_running(a) ((a) != 0)

/* ---------------------------------------------------------------------------*/

#endif

/** @} */
