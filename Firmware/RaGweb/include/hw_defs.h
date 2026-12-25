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
