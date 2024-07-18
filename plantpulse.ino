#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <WiFiUdp.h>
#include <ArduinoJson.h>
#include <NTPClient.h>

#define DO_PIN 13
#define DHT_SENSOR_PIN 26
#define DHT_SENSOR_TYPE DHT11
const int ledPin = 2;
const int moisturePin = A0;


void setup() {
}
void loop() {
}
