// Sameer Abbas 24-NTU-CS-Fl-1090

#include <Arduino.h>
#include <WiFi.h>

#ifdef WOKWI_SIM

//For Wokwi Simulation
const char* WIFI_SSID     = "Wokwi-GUEST";   
const char* WIFI_PASSWORD = "";

IPAddress staticIP(10, 13, 37, 200);         // ESP32 address
IPAddress gatewayIP(10, 13, 37, 1);          // Wokwi gateway
IPAddress subnetMask(255, 255, 255, 0);      // Subnet Mask
IPAddress primaryDNS(8, 8, 8, 8);            // Google DNS
IPAddress secondaryDNS(8, 8, 4, 4);          // optional
#else

//For Physical ESP32 device
const char* WIFI_SSID     = "Tenda_F22718";
const char* WIFI_PASSWORD = "03218269017";


IPAddress staticIP(192, 168, 0, 200);        // ESP32 address
IPAddress gatewayIP(192, 168, 0, 1);         // Default Gateway
IPAddress subnetMask(255, 255, 255, 0);      // Subnet Mask
IPAddress primaryDNS(8, 8, 8, 8);            // Google DNS
IPAddress secondaryDNS(8, 8, 4, 4);          // optional
#endif

const unsigned long CONNECT_TIMEOUT_MS = 20000;  // stop trying after 20 s

void printNetworkConfig() {
  Serial.println("WiFi Connected Successfully!");
  Serial.println("Network Configuration:");
  Serial.print("IP Address: ");    Serial.println(WiFi.localIP());
  Serial.print("Gateway: ");       Serial.println(WiFi.gatewayIP());
  Serial.print("Subnet Mask: ");   Serial.println(WiFi.subnetMask());
  Serial.print("Primary DNS: ");   Serial.println(WiFi.dnsIP(0));
  Serial.print("Secondary DNS: "); Serial.println(WiFi.dnsIP(1));
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  WiFi.mode(WIFI_STA);
if (!WiFi.config(staticIP, gatewayIP, subnetMask, primaryDNS, secondaryDNS)) {
    Serial.println("Static IP configuration failed!");
  }
 Serial.println("Connecting to WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < CONNECT_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    printNetworkConfig();
  } else {
    Serial.println("WiFi connection FAILED. Check SSID, password and static IP settings.");
  }
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost. Reconnecting...");
    WiFi.reconnect();
    delay(5000);
  }
  delay(1000);
}
