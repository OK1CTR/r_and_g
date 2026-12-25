/**
 * @file       com_web.h
 * @author     OK1CTR
 * @date       Dec 25, 2026
 * @brief      Web server communication driver
 *
 * @addtogroup grComWeb
 * @{
 */

#ifndef _COM_WEB_H_
#define _COM_WEB_H_

/* Includes ------------------------------------------------------------------*/

#include <stdint.h>
#include <ESP8266WebServer.h>

/* Constants -----------------------------------------------------------------*/

/*! Default web server listen port */
#define WEB_SERVER_PORT                        80

/* Classes -------------------------------------------------------------------*/

/**
 * @brief Web server communication driver
 */
class ComWeb
{
public:
    /**
     * @brief Constructor
     * @param port Web server listen port
     */
    explicit ComWeb(uint16_t port = WEB_SERVER_PORT);

    /**
     * @brief Initialize the web server module
     */
    void init(void);

    /**
     * @brief Server module regular job
     */
    void job(void);

private:
    /*! Web server object */
    ESP8266WebServer server;

    /**
     * @brief Handler function for the root URL ("/")
     */
    void handleRoot(void);

    /**
     * @brief Handler function for unknown URLs (404)
     */
    void handleNotFound(void);
};

/* ---------------------------------------------------------------------------*/

#endif  /* _COM_WEB_H_ */

/** @} */
