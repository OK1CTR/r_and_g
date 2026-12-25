/**
 * @file       credentials.h
 * @author     OK1CTR
 * @date       Mar 06, 2025
 * @brief      Network and service credentials definitions
 *
 * @addtogroup grCredentials
 * @{
 */

#ifndef _CREDENTIALS_H_
#define _CREDENTIALS_H_

/* Typedefs ------------------------------------------------------------------*/

/*! Credentials structure */
typedef struct credentials
{
    const char *wifi_ssid;    ///< Wifi network SSID
    const char *wifi_key;     ///< Wifi network key
} credentials_t;

/* Constants -----------------------------------------------------------------*/

credentials_t cred = {\
    .wifi_ssid = "",\
    .wifi_key =  "",\
};

/* ---------------------------------------------------------------------------*/

#endif

/** @} */
