/**
 * @file       com_web.cpp
 * @author     OK1CTR
 * @date       Dec 25, 2026
 * @brief      Web server communication driver
 *
 * @addtogroup grComWeb
 * @{
 */

/* Includes ------------------------------------------------------------------*/

#include <Arduino.h>
#include <ESP8266WebServer.h>

#include "main.h"
#include "com_web.h"

/* Private constants ---------------------------------------------------------*/

/*! Web server listen port */
#define WEB_SERVER_PORT                        80

/* Private class instances ---------------------------------------------------*/

namespace web
{

/*! Web server object */
ESP8266WebServer server(WEB_SERVER_PORT);

/* Private function prototypes -----------------------------------------------*/

/*! Handler function for the root URL ("/") */
void handleRoot();
/*! Handler function for unknown URLs (404) */
void handleNotFound();

/* Functions -----------------------------------------------------------------*/

/*! Initialize the web server module */
void init(void)
{
    // define routes
    server.on("/", handleRoot);
    server.onNotFound(handleNotFound);

    // start server
    server.begin();
    Serial.println("HTTP server started");
}

/*! Server module regular job */
void job(void)
{
    server.handleClient();
}

/* Private functions ---------------------------------------------------------*/

/* Handler function for the root URL ("/") */
void handleRoot()
{
    String html = "<h1>ESP8266 Web Server</h1>";
    html += "<p>Connected via PlatformIO!</p>";
    server.send(200, "text/html", html);
}

/* Handler function for unknown URLs (404) */
void handleNotFound()
{
    server.send(404, "text/plain", "404: Not Found");
}

}  /* namespace web */

/* ---------------------------------------------------------------------------*/

/** @} */
