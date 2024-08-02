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

// Define relay pins
const int relay1Pin = 17;
const int relay2Pin = 5;
const int relay3Pin = 18;
const int relay4Pin = 19;
const int relay5Pin = 16;
const int relay6Pin = 4;

// Define servo pin
int servopin = 12;

DHT dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);
Servo myservo;

#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

#include "secrets.h"

WiFiClient client;
HTTPClient http;

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0;
unsigned long lcdPrevMillis = 0;
const unsigned long lcdInterval = 1000;
LiquidCrystal_I2C lcd(0x27, 16, 2);

String ldrgo = "";
String servoangle = "";
float tempUp;
float tempDown;
int humidUp;
int humidDown;
int moistureUp;
int moistureDown;

// NTP Client to get time
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 0, 60000); // Update every minute

void connectToWiFi() {
  int attempt = 0;
  bool connected = false;

  while (attempt < 3 && !connected) {
    Serial.print("Connecting to Wi-Fi");
    digitalWrite(ledPin, LOW); // Turn on blue LED when attempting to connect

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
      lcd.clear();
      lcd.setCursor(2, 0);
      lcd.print("PLANT PULSE");
    }

    if (WiFi.status() == WL_CONNECTED) {
      connected = true;
    } else {
      attempt++;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Failed to connect");
      lcd.setCursor(0, 1);
      lcd.print("Retrying...");
      delay(2000); // Delay before retrying
    }
  }

  if (connected) {
    digitalWrite(ledPin, HIGH); // Turn off blue LED when connected
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Connected to");
    lcd.setCursor(0, 1);
    lcd.print("Wi-Fi");
    Serial.print("Connected with IP: ");
    Serial.println(WiFi.localIP());
    // Set Firebase config
    config.api_key = API_KEY;
    auth.user.email = USER_EMAIL;
    auth.user.password = USER_PASSWORD;
    config.database_url = DATABASE_URL;
    config.token_status_callback = tokenStatusCallback; // Set up a token
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);

  } else {
    Serial.println("Failed to connect to Wi-Fi after 3 attempts");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Wi-Fi failed");
    lcd.setCursor(0, 1);
    lcd.print("Check connection");
  }
}

void sendDataToFirebase(float temperature, float humidity, int ldrValue, int moistureValue, int targetAngle) {
  if (Firebase.ready()) {
    // Temperature
    if (Firebase.RTDB.setFloat(&fbdo, "DHT_11/Temperature", temperature))
      Serial.println("Temperature sent to Firebase");
    else {
      Serial.println("Failed to send Temperature to Firebase");
      Serial.println("REASON: " + fbdo.errorReason());
    }

    // Humidity
    if (Firebase.RTDB.setFloat(&fbdo, "DHT_11/Humidity", humidity))
      Serial.println("Humidity sent to Firebase");
    else {
      Serial.println("Failed to send Humidity to Firebase");
      Serial.println("REASON: " + fbdo.errorReason());
    }

    // LDR
    if (Firebase.RTDB.setString(&fbdo, "LDR", ldrValue == HIGH ? "dark" : "light"))
      Serial.println("LDR Value sent to Firebase");
    else {
      Serial.println("Failed to send LDR Value to Firebase");
      Serial.println("REASON: " + fbdo.errorReason());
    }

    // Moisture
    if (Firebase.RTDB.setInt(&fbdo, "Moisture", moistureValue))
      Serial.println("Moisture Value sent to Firebase");
    else {
      Serial.println("Failed to send Moisture Value to Firebase");
      Serial.println("REASON: " + fbdo.errorReason());
    }

    // Servo
    if (Firebase.RTDB.setInt(&fbdo, "ServoAngle", targetAngle))
      Serial.println("Servo Angle sent to Firebase");
    else {
      Serial.println("Failed to send Servo Angle to Firebase");
      Serial.println("REASON: " + fbdo.errorReason());
    }
  }
}

void sendDataToGoogleSheets(float temperature, float humidity, int ldrValue, int moistureValue, String currentTime, String currentDate) {
  // Prepare data to send
  String ldrStatus = (ldrValue == HIGH ? "dark" : "light");
  String data = "{\"values\": [[\"" +
                currentDate + "\",\"" + // Add current date to the data
                currentTime + "\"," + // Add current time to the data
                String(temperature) + "," +
                String(humidity) + ",\"" +
                ldrStatus + "\"," +
                String(moistureValue) + "]]}";

  Serial.println("Data to send to Google Sheets:");
  Serial.println(data);

  // Send HTTP POST requesthttps://script.google.com/macros/s/AKfycbycC5VIBrR9B1PB5DcKRV-dITsII0Wkhe3XJsuquw/dev

  http.begin("https://script.google.com/macros/s/AKfycbyiennQmeTVUfRpn4wpcM-jc8cVfgNMs0s74LA3H4vEoeYouNs2EUMXakhR0NjJi4Y/exec");
  http.addHeader("Content-Type", "application/json");

  int httpResponseCode = http.POST(data);

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.print("Google Sheets HTTP Response code: ");
    Serial.println(httpResponseCode);
    Serial.print("Response: ");
    Serial.println(response);
  } else {
    Serial.print("Error sending data to Google Sheets. HTTP Error code: ");
    Serial.println(httpResponseCode);
  }

  http.end();
}






void setup() {
  dht_sensor.begin();
  myservo.attach(servopin);

  Serial.begin(115200);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(2, 0);
  lcd.print("PLANT PULSE"); // Initial display on LCD

  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW); // Initialize blue LED off

  pinMode(relay1Pin, OUTPUT);
  pinMode(relay2Pin, OUTPUT);
  pinMode(relay3Pin, OUTPUT);
  pinMode(relay4Pin, OUTPUT);
  pinMode(relay5Pin, OUTPUT);
  pinMode(relay6Pin, OUTPUT);

  digitalWrite(relay1Pin, HIGH);
  digitalWrite(relay2Pin, HIGH);
  digitalWrite(relay3Pin, HIGH);
  digitalWrite(relay5Pin, HIGH);
  digitalWrite(relay6Pin, HIGH);

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS initialization failed!");
    return;
  }

  connectToWiFi();



  // Initialize NTP client
  timeClient.begin();
  timeClient.setTimeOffset(5 * 3600); // Set offset for Pakistan Standard Time (UTC+5)
}

String getFormattedDate() {
  // Get the epoch time from the NTP client
  unsigned long epochTime = timeClient.getEpochTime();



  // Convert epoch time to tm structure
  struct tm *ptm = gmtime((time_t *)&epochTime);

  // Format date as YYYY-MM-DD
  char dateBuffer[11];
  sprintf(dateBuffer, "%04d-%02d-%02d", ptm->tm_year + 1900, ptm->tm_mon + 1, ptm->tm_mday);

  return String(dateBuffer);
}





void loop() {
  float temperature = dht_sensor.readTemperature();
  float humidity = dht_sensor.readHumidity();

  int ldrValue = digitalRead(DO_PIN);
  int sensor_analog = analogRead(moisturePin);
  int moistureValue = (100 - ((sensor_analog / 4095.00) * 100));

  Serial.print("Temperature: ");
  Serial.println(temperature);
  Serial.print("Humidity: ");
  Serial.println(humidity);
  Serial.print("LDR Value: ");
  Serial.println(ldrValue == HIGH ? "dark" : "light");
  Serial.print("Moisture Value: ");
  Serial.println(moistureValue);


if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  // Update the NTP client to get the current time
  timeClient.update();

  // Get the current time as a formatted string
  String formattedTime = timeClient.getFormattedTime();
  String formattedDate = getFormattedDate();
  Serial.print("Current Date: ");
  Serial.println(formattedDate);
  Serial.print("Current Time: ");
  Serial.println(formattedTime);

  // Send data to Google Sheets, including the current date and time
  sendDataToGoogleSheets(temperature, humidity, ldrValue, moistureValue, formattedTime, formattedDate);



  delay(2000); // Adjust delay based on how often you want to send data

  if (Firebase.ready() && (millis() - sendDataPrevMillis > 5000 || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();

    // Fetch control values from Firebase
    if (Firebase.RTDB.getFloat(&fbdo, "tempup")) {
      tempUp = fbdo.floatData();
      Serial.println("Temperature Up: " + String(tempUp));
    } else {
      Serial.println("Failed to fetch tempup: " + fbdo.errorReason());
    }

    if (Firebase.RTDB.getFloat(&fbdo, "tempdown")) {
      tempDown = fbdo.floatData();
      Serial.println("Temperature Down: " + String(tempDown));
    } else {
      Serial.println("Failed to fetch tempdown: " + fbdo.errorReason());
    }

    if (Firebase.RTDB.getInt(&fbdo, "humidup")) {
      humidUp = fbdo.intData();
      Serial.println("Humidity Up: " + String(humidUp));
    } else {
      Serial.println("Failed to fetch humidup: " + fbdo.errorReason());
    }

    if (Firebase.RTDB.getInt(&fbdo, "humiddown")) {
      humidDown = fbdo.intData();
      Serial.println("Humidity Down: " + String(humidDown));
    } else {
      Serial.println("Failed to fetch humiddown: " + fbdo.errorReason());
    }

    if (Firebase.RTDB.getInt(&fbdo, "moistureup")) {
      moistureUp = fbdo.intData();
      Serial.println("Moisture Up: " + String(moistureUp));
    } else {
      Serial.println("Failed to fetch moistureup: " + fbdo.errorReason());
    }

    if (Firebase.RTDB.getInt(&fbdo, "moisturedown")) {
      moistureDown = fbdo.intData();
      Serial.println("Moisture Down: " + String(moistureDown));
    } else {
      Serial.println("Failed to fetch moisturedown: " + fbdo.errorReason());
    }

    if (Firebase.RTDB.getString(&fbdo, "servo")) {
      servoangle = fbdo.stringData();
      Serial.println("servo : " + servoangle);
    } else {
      Serial.println("Failed to fetch servo: " + fbdo.errorReason());
    }




    // Save control values to a file
    File configFile = LittleFS.open("/config.txt", "w");
    if (configFile) {
      configFile.println("tempUp=" + String(tempUp));
      configFile.println("tempDown=" + String(tempDown));
      configFile.println("humidUp=" + String(humidUp));
      configFile.println("humidDown=" + String(humidDown));
      configFile.println("moistureUp=" + String(moistureUp));
      configFile.println("moistureDown=" + String(moistureDown));
      configFile.close();
    } else {
      Serial.println("Failed to open config file for writing");
    }






    // Control logic based on sensor readings and Firebase control values
    if (temperature >= tempUp) {
      digitalWrite(relay1Pin, HIGH);
      digitalWrite(relay2Pin, HIGH);
    } else if (temperature <= tempDown) {
      digitalWrite(relay1Pin, LOW);
      digitalWrite(relay2Pin, LOW);
    }

    // Control Relay 6 based on humidity
    if (humidity >= humidUp) {
      digitalWrite(relay6Pin, HIGH); // Turn Relay 6 OFF
    } else if (humidity <= humidDown) {
      digitalWrite(relay6Pin, LOW); // Turn Relay 6 ON
    }


    int targetAngle = 0;
    // Control Relay 3 and Servo based on humidity
    if (humidity > humidUp) {
    if (temperature >= tempUp) {
        digitalWrite(relay3Pin, LOW); // Turn Relay 3 ON
        myservo.write(120);
        targetAngle = 120;
        Serial.print("servoservoangle: ");
        Serial.println("120");
      }
    } else if (humidity < humidUp) {
      digitalWrite(relay3Pin, HIGH); // Turn Relay 3 OFF
      myservo.write(0);
      targetAngle = 0;
      Serial.print("servoservoangle: ");
      Serial.println("0");

    }






    if (ldrValue == HIGH) {
      digitalWrite(relay4Pin, LOW);
      Serial.println("LDR Value: Dark");
    } else if (ldrValue == LOW) {
      Serial.println("LDR Value: Light");
      digitalWrite(relay4Pin, HIGH);
    }


    if (moistureValue <= moistureDown) {
      digitalWrite(relay5Pin, LOW);
    } else if (moistureValue >= moistureUp) {
      digitalWrite(relay5Pin, HIGH);

    }


    if (millis() - sendDataPrevMillis >= 30000) { // Every minute

      sendDataToGoogleSheets(temperature, humidity, ldrValue, moistureValue, formattedTime, formattedDate);
      sendDataPrevMillis = millis();
    }

    sendDataToFirebase(temperature, humidity, ldrValue, moistureValue, targetAngle);



    // Update LCD display every second
    if (millis() - lcdPrevMillis >= lcdInterval) {
      lcdPrevMillis = millis();
      lcd.setCursor(0, 0);
      lcd.print("T: ");
      lcd.print(temperature);
      lcd.print("C M:");
      lcd.print(moistureValue);
      lcd.setCursor(0, 1);
      lcd.print("H: ");
      lcd.print(humidity);
      lcd.print("%");
      lcd.print(" LDR:");
      lcd.print(ldrValue == HIGH ? "D" : "L");
    }
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Reconnecting to Wi-Fi...");
    connectToWiFi(); // Reconnect if not connected
    delay(10000); // Wait before trying again

    return;
  }


  delay(100);
}
