/**
 * @file       main.cpp
 * @author     OK1CTR
 * @date       Dec 25, 2026
 * @brief      R&G Panel Web Server Top Level Module
 *
 * @addtogroup grMain
 * @{
 */

/* Includes ------------------------------------------------------------------*/

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#include "main.h"
#include "hw_defs.h"
#include "credentials.h"
#include "eltz_com.h"
#include "com_web.h"

/* Private constants ---------------------------------------------------------*/

/*! Device HostName */
const char hostname[] = "RaGweb";

/* Private variables ---------------------------------------------------------*/

/*! IP address storage */
String ipAddress = "";

/* Private class instances ---------------------------------------------------*/

/*! ELTZ panel link */
eltz panel;

/*! Web server communication driver */
ComWeb web(panel);

/* Functions -----------------------------------------------------------------*/

/*! Arduino Setup function */
void setup()
{
    // initialize the panel link first: RS-485 driver off as soon as possible
    panel.init();

    // initialize serial communication for debugging
    Serial.begin(SERIAL_BAUD);

    // disconnect previously connected Wifi
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);

    // attempt to connect to Wifi network
    Serial.print("Connecting Wifi: ");
    Serial.println(cred.wifi_ssid);
    WiFi.hostname(hostname);
    WiFi.begin(cred.wifi_ssid, cred.wifi_key);
    while (WiFi.status() != WL_CONNECTED)
    {
        Serial.print(".");
        delay(250);
    }
    Serial.println("");
    Serial.println("WiFi connected");
    Serial.println("IP address: ");
    IPAddress ip = WiFi.localIP();
    Serial.println(ip);
    ipAddress = ip.toString();

    // set up the web server
    web.init();
}


/*! Arduino Loop function */
void loop()
{
  // continuously listen for incoming client requests
  web.job();
}

/* ---------------------------------------------------------------------------*/

/** @} */
