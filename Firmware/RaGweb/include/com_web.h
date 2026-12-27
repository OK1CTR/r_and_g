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

#include "eltz_com.h"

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
     * @param panel ELTZ panel link used to display the submitted text
     * @param port Web server listen port
     */
    explicit ComWeb(eltz &panel, uint16_t port = WEB_SERVER_PORT);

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
    /*! ELTZ panel link */
    eltz &panel;

    /**
     * @brief Handler function for the root URL ("/")
     */
    void handleRoot(void);

    /**
     * @brief Handler function for the submitted form ("/submit")
     */
    void handleSubmit(void);

    /**
     * @brief Handler function for unknown URLs (404)
     */
    void handleNotFound(void);

    /**
     * @brief Process the text entered on the root page
     * @param text Entered text
     * @return true if the text was sent to the panel
     */
    bool processText(const String &text);

    /**
     * @brief Send the root page
     * @param text Text to prefill in the input field
     * @param status Status message shown under the form, empty for none
     */
    void sendPage(const String &text, const String &status);

    /**
     * @brief Escape text for use inside HTML
     * @param text Raw text
     * @return Escaped text
     */
    static String htmlEscape(const String &text);
};

/* ---------------------------------------------------------------------------*/

#endif  /* _COM_WEB_H_ */

/** @} */
