#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

// Wi-Fi Credentials
const char* ssid = "wifi_name";
const char* password = "wifi_password";

// Flask Server URL
const char* serverName = "http://192.168.X.X:5000/data"; // write your pc IP address here

// Sensor Pins
#define MQ135_PIN 34
#define DHT_PIN 4
#define DHTTYPE DHT11   // Change to DHT22 if needed

DHT dht(DHT_PIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Initialize DHT sensor
  dht.begin();

  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected to WiFi!");
  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    // Read MQ-135 (Air Pollution)
    int pollutionRaw = analogRead(MQ135_PIN);

    // Read DHT Sensor
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    // Validate DHT readings
    if (isnan(temperature) || isnan(humidity)) {
      Serial.println("❌ Failed to read from DHT sensor!");
      delay(2000);
      return;
    }

    // Print sensor values to Serial Monitor
    Serial.println("\n--- Sensor Readings ---");
    Serial.print("Pollution (MQ-135): ");
    Serial.println(pollutionRaw);
    Serial.print("Temperature (°C): ");
    Serial.println(temperature);
    Serial.print("Humidity (%): ");
    Serial.println(humidity);

    // Create URL with real data
    String url = String(serverName) +
                 "?pollution=" + String(pollutionRaw) +
                 "&temperature=" + String(temperature, 2) +
                 "&humidity=" + String(humidity, 2);

    Serial.println("Sending Data To Server:");
    Serial.println(url);

    // Send HTTP request
    http.begin(url);
    int httpResponseCode = http.GET();

    Serial.print("HTTP Response Code: ");
    Serial.println(httpResponseCode);

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println("Server Response:");
      Serial.println(response);
    }

    http.end();
  } else {
    Serial.println("WiFi Disconnected! Reconnecting...");
    WiFi.begin(ssid, password);
  }

  delay(2000);  // Send data every 2 seconds
}