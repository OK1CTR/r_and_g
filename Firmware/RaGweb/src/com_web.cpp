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

/* Functions -----------------------------------------------------------------*/

/*! Constructor */
ComWeb::ComWeb(uint16_t port) : server(port)
{
}

/*! Initialize the web server module */
void ComWeb::init(void)
{
    // define routes
    server.on("/", [this]() { handleRoot(); });
    server.onNotFound([this]() { handleNotFound(); });

    // start server
    server.begin();
    Serial.println("HTTP server started");
}

/*! Server module regular job */
void ComWeb::job(void)
{
    server.handleClient();
}

/* Private functions ---------------------------------------------------------*/

/* Handler function for the root URL ("/") */
void ComWeb::handleRoot(void)
{
    String html = "<h1>ESP8266 Web Server</h1>";
    html += "<p>Connected via PlatformIO!</p>";
    server.send(200, "text/html", html);
}

/* Handler function for unknown URLs (404) */
void ComWeb::handleNotFound(void)
{
    server.send(404, "text/plain", "404: Not Found");
}

/* ---------------------------------------------------------------------------*/

/** @} */
