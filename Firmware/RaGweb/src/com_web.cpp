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
#include "eltz_com.h"

/* Private constants ---------------------------------------------------------*/

/*! Panel field the entered text is sent to */
#define WEB_PANEL_FIELD                        ELTZ_FIELD_LINE_NUMBER
/*! Maximum text length: payload is FIELD sep TEXT sep */
#define WEB_TEXT_MAX_LEN                       (ELTZ_MAX_PAYLOAD - (sizeof(WEB_PANEL_FIELD) - 1) - 2)

/*! Root page, part before the text in the input field */
static const char pageHead[] PROGMEM =
    "<!DOCTYPE html><html><head>"
    "<meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
    "<title>RaGweb</title>"
    "<style>"
    "body{font-family:sans-serif;margin:0;padding:1em;}"
    "form{display:flex;flex-direction:column;gap:0.5em;}"
    "textarea{width:100%;box-sizing:border-box;font-family:monospace;font-size:1.2em;resize:vertical;}"
    "button{align-self:flex-start;padding:0.4em 1.5em;font-size:1em;}"
    "</style></head><body>"
    "<h1>Linia</h1>"
    "<form method=\"POST\" action=\"/submit\">"
    "<textarea name=\"text\" rows=\"4\" maxlength=\"" ;

/*! Root page, part between maxlength and the text */
static const char pageMid[] PROGMEM = "\">";

/*! Root page, part after the text in the input field */
static const char pageTail[] PROGMEM =
    "</textarea>"
    "<button type=\"submit\">Submit</button>"
    "</form>";

/*! Root page, end */
static const char pageEnd[] PROGMEM = "</body></html>";

/* Functions -----------------------------------------------------------------*/

/*! Constructor */
ComWeb::ComWeb(eltz &panel, uint16_t port) : server(port), panel(panel)
{
}

/*! Initialize the web server module */
void ComWeb::init(void)
{
    // define routes
    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/submit", HTTP_POST, [this]() { handleSubmit(); });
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
    sendPage("", "");
}

/* Handler function for the submitted form ("/submit") */
void ComWeb::handleSubmit(void)
{
    String text = server.arg("text");
    bool ok = processText(text);
    sendPage(text, ok ? "Sent to the panel." : "Text too long, not sent.");
}

/* Handler function for unknown URLs (404) */
void ComWeb::handleNotFound(void)
{
    server.send(404, "text/plain", "404: Not Found");
}

/* Process the text entered on the root page */
bool ComWeb::processText(const String &text)
{
    // CR is the frame separator: turn any line break (CRLF, CR) into LF
    String panelText = text;
    panelText.replace("\r\n", "\n");
    panelText.replace("\r", "\n");

    if (panelText.length() > WEB_TEXT_MAX_LEN)
    {
        return false;
    }

    Serial.print("Panel text: ");
    Serial.println(panelText);

    panel.addAlphaFrame();
    bool ok = panel.sendText(panelText.c_str(), WEB_PANEL_FIELD);
    panel.refreshScreen();
    return ok;
}

/* Send the root page */
void ComWeb::sendPage(const String &text, const String &status)
{
    String html = FPSTR(pageHead);
    html += WEB_TEXT_MAX_LEN;
    html += FPSTR(pageMid);
    html += htmlEscape(text);
    html += FPSTR(pageTail);
    if (status.length() > 0)
    {
        html += "<p>";
        html += htmlEscape(status);
        html += "</p>";
    }
    html += FPSTR(pageEnd);
    server.send(200, "text/html", html);
}

/* Escape text for use inside HTML */
String ComWeb::htmlEscape(const String &text)
{
    String out;
    out.reserve(text.length() + 16);
    for (size_t i = 0; i < text.length(); i++)
    {
        char c = text[i];
        switch (c)
        {
            case '&': out += "&amp;";  break;
            case '<': out += "&lt;";   break;
            case '>': out += "&gt;";   break;
            case '"': out += "&quot;"; break;
            default:  out += c;        break;
        }
    }
    return out;
}

/* ---------------------------------------------------------------------------*/

/** @} */
