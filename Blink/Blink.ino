/*
  Blink

  Turns an LED on for one second, then off for one second, repeatedly.

  Most Arduinos have an on-board LED you can control. On the UNO, MEGA and ZERO
  it is attached to digital pin 13, on MKR1000 on pin 6. LED_BUILTIN is set to
  the correct LED pin independent of which board is used.
  If you want to know what pin the on-board LED is connected to on your Arduino
  model, check the Technical Specs of your board at:
  https://docs.arduino.cc/hardware/

  modified 8 May 2014
  by Scott Fitzgerald
  modified 2 Sep 2016
  by Arturo Guadalupi
  modified 8 Sep 2016
  by Colby Newman

  This example code is in the public domain.

  https://docs.arduino.cc/built-in-examples/basics/Blink/
*/

// Arduino core includes
#include <Serial.h>
#include <WiFiS3.h>
#include <WiFiSSLClient.h>

// Arduino library includes
#include <ArduinoHttpClient.h>
#include <ArduinoJson.h>

// Project includes
#include "Blink.h"
#include "BuildInfo.h"
#include "Secrets.h"



void connectWiFi() {
  Serial.println();
  Serial.print("Connecting to WiFi ");

  while (WiFi.begin(ssid, password) != WL_CONNECTED) {
    Serial.print(".");
    delay(100);
  }

  delay(1000);
  Serial.println();
  Serial.print("   IP Address: ");
  Serial.println(WiFi.localIP());
}



bool isUpdateAvailable() {
  WiFiSSLClient sslClient;
  String updateServer = "github.com";
  String updatePath = "/mast-eu/ArduinoCOTA/releases/latest/download/metadata.json";
  String body;

  Serial.println();
  Serial.println("Checking for updates");
  lastUpdateCheck = millis();

  // Follow a limited number of redirects
  const int maxRedirects = 5;
  for (int hop = 0; hop < maxRedirects; hop++) {
    Serial.print("   GET https://");
    Serial.print(updateServer);
    Serial.println(updatePath);

    HttpClient httpClient(sslClient, updateServer, 443);
    httpClient.get(updatePath);

    int statusCode = httpClient.responseStatusCode();
    Serial.print("   Status: ");
    Serial.println(statusCode);

    if (statusCode == Http::MovedPermanently
        || statusCode == Http::Found
        || statusCode == Http::TemporaryRedirect
        || statusCode == Http::PermanentRedirect) {
      String location;
      while (httpClient.headerAvailable()) {
        String name = httpClient.readHeaderName();
        String value = httpClient.readHeaderValue();
        if (name.equalsIgnoreCase("Location")) {
          location = value;
        }
      }
      httpClient.stop();

      if (location.length() == 0) {
        return false;
      }

      // Parse "https://host/path" into updateServer + updatePath
      if (!location.startsWith("https://")) {
        return false;
      }
      location.remove(0, 8);
      int slash = location.indexOf('/');
      if (slash < 0) {
        return false;  // no path in the Location header
      }
      updateServer = location.substring(0, slash);
      updatePath = location.substring(slash);
      continue;
    }

    if (statusCode != Http::OK) {
      httpClient.stop();
      return false;
    }

    httpClient.skipResponseHeaders();
    body = httpClient.responseBody();
    httpClient.stop();
    break;
  }

  if (body.length() == 0) {
    return false;
  }

  // Parse the retrieved JSON
  Serial.println();
  Serial.println("Parsing JSON:");
  Serial.println(body);
  JsonDocument json;
  DeserializationError error = deserializeJson(json, body);
  if (error) {
    Serial.print("JSON parsing failed: ");
    Serial.println(error.c_str());
    return false;
  }

  int updateBuildNumber = json["build"];
  const char* updateUrl = json["url"];

  Serial.print("   Update build number: ");
  Serial.println(updateBuildNumber);
  Serial.print("   Update URL: ");
  Serial.println(updateUrl);

  if (currentBuildNumber >= updateBuildNumber) {
    Serial.println("-> No update available.");
    return false;
  }

  Serial.println("-> Update available!");
  return true;
}



// the setup function runs once when you press reset or power the board
void setup() {
  Serial.begin(9600);
  delay(1000);  // Wait for Serial to initialize

  Serial.print("Running build number: ");
  Serial.println(currentBuildNumber);

  connectWiFi();

  // initialize digital pin LED_BUILTIN as an output.
  pinMode(LED_BUILTIN, OUTPUT);
}



// the loop function runs over and over again forever
void loop() {
  digitalWrite(LED_BUILTIN, HIGH);  // change state of the LED by setting the pin to the HIGH voltage level
  delay(1000);                      // wait for a second
  digitalWrite(LED_BUILTIN, LOW);   // change state of the LED by setting the pin to the LOW voltage level
  delay(1000);                      // wait for a second

  if (millis() - lastUpdateCheck > 60 * 1000) {
    isUpdateAvailable();
  }
}
