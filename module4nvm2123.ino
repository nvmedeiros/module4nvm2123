/*
  nvm2123
*/

#include "TFT_eSPI.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>
#include <TJpg_Decoder.h>
#include <ESP32Servo.h>

// WiFi settings
const char* ssid = "Barnard Guest";
const char* password = "";

// Pin and image settings
#define MAX_IMG_BYTES 300000
#define BUTTON_RIGHT 35
#define PIN_SG90 27

TFT_eSPI tft = TFT_eSPI();
Servo tailServo;

// Track breeds encountered during this session
String seenBreeds[200];
int seenBreedCount = 0;

// Function declarations
void fetchDog();
bool showDogImage(const String& url);
void wagTail();
String extractBreed(String dogUrl);
void showNewBreedMessage(String breed);

// Draw decoded JPEG blocks onto the TFT
bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  if (y >= tft.height()) return false;

  tft.pushImage(x, y, w, h, bitmap);
  return true;
}

void setup() {
  // Initialize display
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  // Initialize servo
  tailServo.setPeriodHertz(50);
  tailServo.attach(PIN_SG90, 500, 2400);
  tailServo.write(90);

  // Initialize button
  pinMode(BUTTON_RIGHT, INPUT);

  // Initialize JPEG decoder
  TJpgDec.setSwapBytes(true);
  TJpgDec.setCallback(tft_output);

  // Connect to WiFi
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  // Fetch and display the first dog
  fetchDog();
}

void fetchDog() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.println("Fetching dog...");

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String url = "https://dog.ceo/api/breeds/image/random";

  http.begin(client, url);
  int httpCode = http.GET();

  if (httpCode == HTTP_CODE_OK) {
    String response = http.getString();
    JSONVar doc = JSON.parse(response);

    if (JSON.typeof(doc) != "undefined" &&
        doc.hasOwnProperty("message")) {

      String dogUrl = (const char*)doc["message"];
      http.end();

      // Convert the photo into a decoder-compatible JPEG
      // This is needed because TJpg_Decoder does not support
      // every JPEG format returned by the Dog CEO API.
      String imagePath = dogUrl;
      imagePath.replace("https://", "");

      String compatibleUrl = "https://images.weserv.nl/?url=" + imagePath +
                             "&w=240&h=135&fit=inside&output=jpg&q=80";

      if (showDogImage(compatibleUrl)) {
        wagTail();

        // Check whether this breed has appeared before
        String breed = extractBreed(dogUrl);
        bool alreadySeen = false;

        for (int i = 0; i < seenBreedCount; i++) {
          if (seenBreeds[i] == breed) {
            alreadySeen = true;
            break;
          }
        }

        // Announce new breeds 
        if (!alreadySeen) {
          if (seenBreedCount < 200) {
            seenBreeds[seenBreedCount] = breed;
            seenBreedCount++;
          }

          showNewBreedMessage(breed);
        }
      }

    } else {
      http.end();
    }

  } else {
    http.end();
  }
}

bool showDogImage(const String& url) {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.begin(client, url);

  int code = http.GET();

  if (code != HTTP_CODE_OK) {
    http.end();
    return false;
  }

  int len = http.getSize();

  if (len <= 0 || len > MAX_IMG_BYTES) {
    http.end();
    return false;
  }

  // Allocate memory for image
  uint8_t* buf = (uint8_t*)malloc(len);

  if (!buf) {
    http.end();
    return false;
  }

  // Download image data
  WiFiClient* stream = http.getStreamPtr();

  int got = 0;
  unsigned long lastData = millis();

  while (got < len && millis() - lastData < 15000) {
    int avail = stream->available();

    if (avail > 0) {
      got += stream->readBytes(
        buf + got,
        min(avail, len - got)
      );

      lastData = millis();
    } else {
      delay(1);
    }
  }

  http.end();

  if (got != len) {
    free(buf);
    return false;
  }

  // Read image dimensions
  uint16_t w = 0;
  uint16_t h = 0;

  if (TJpgDec.getJpgSize(&w, &h, buf, len) != JDR_OK) {
    free(buf);
    return false;
  }

  // Scale image to fit display
  int scale = 1;

  while (scale < 8 &&
         (w / scale > tft.width() ||
          h / scale > tft.height())) {
    scale *= 2;
  }

  TJpgDec.setJpgScale(scale);

  int drawW = w / scale;
  int drawH = h / scale;

  // Center image on screen
  int x = max(0, (tft.width() - drawW) / 2);
  int y = max(0, (tft.height() - drawH) / 2);

  tft.fillScreen(TFT_BLACK);

  // Decode and display JPEG
  JRESULT result = TJpgDec.drawJpg(x, y, buf, len);

  free(buf);

  return result == JDR_OK;
}

void loop() {
  if (digitalRead(BUTTON_RIGHT) == LOW) {
    delay(200);

    fetchDog();

    while (digitalRead(BUTTON_RIGHT) == LOW) {
      delay(10);
    }
  }
}

// Wag the servo horn tail
void wagTail() {
  tailServo.write(65);
  delay(200);

  tailServo.write(115);
  delay(200);

  tailServo.write(65);
  delay(200);

  tailServo.write(90);
}

// Extract breed from Dog CEO image URL
String extractBreed(String dogUrl) {
  int startIndex = dogUrl.indexOf("/breeds/") + 8;
  int endIndex = dogUrl.indexOf("/", startIndex);

  String breed = dogUrl.substring(startIndex, endIndex);

  // Make compound breed names more readable
  int hyphenIndex = breed.indexOf("-");

  if (hyphenIndex != -1) {
    String first = breed.substring(0, hyphenIndex);
    String second = breed.substring(hyphenIndex + 1);
    breed = second + " " + first;
  }

  breed.replace("-", " ");
  breed.toUpperCase();

  return breed;
}

// Display an announcement for new breeds
void showNewBreedMessage(String breed) {
  tft.fillRect(0, 0, tft.width(), 22, TFT_BLACK);

  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);

  uint16_t pink = tft.color565(255, 20, 147);
  tft.setTextColor(pink, TFT_BLACK);

  String message = "A NEW FRIEND: " + breed;

  tft.drawString(message, tft.width() / 2, 11);
}
