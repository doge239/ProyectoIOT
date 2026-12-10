#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <cstring>
#include <time.h>

#if __has_include("config.hall.local.h")
#include "config.hall.local.h"
#endif

#ifndef IOT_WIFI_SSID
#define IOT_WIFI_SSID "TU_WIFI"
#endif
#ifndef IOT_WIFI_PASSWORD
#define IOT_WIFI_PASSWORD "TU_CLAVE"
#endif
#ifndef IOT_TELEMETRY_URL
#define IOT_TELEMETRY_URL "http://192.168.1.100:8080/api/telemetria"
#endif
#ifndef IOT_DEVICE_KEY
#define IOT_DEVICE_KEY ""
#endif
#ifndef HALL_SLOT_ID
#define HALL_SLOT_ID "H1"
#endif
#ifndef HALL_ADC_PIN
#define HALL_ADC_PIN 0
#endif
#ifndef HALL_OCCUPIED_DELTA
#define HALL_OCCUPIED_DELTA 400
#endif
#ifndef HALL_FREE_DELTA
#define HALL_FREE_DELTA 150
#endif

#include "hall_sensor.h"

extern const uint8_t rootca_crt_bundle_start[] asm("_binary_certs_x509_crt_bundle_bin_start");

namespace {
constexpr char WIFI_SSID[] = IOT_WIFI_SSID;
constexpr char TELEMETRY_URL[] = IOT_TELEMETRY_URL;
constexpr uint32_t SEND_INTERVAL_MS = 750;
constexpr uint32_t MIN_SEND_INTERVAL_MS = 100;
constexpr uint32_t ERROR_RETRY_MS = 1000;
constexpr uint32_t WIFI_RETRY_MS = 10000;
constexpr uint32_t SERIAL_STATUS_MS = 1000;

HallSensor hall;
uint32_t lastSend;
bool lastSendFailed;
int lastSentState = -1;
uint32_t lastWifiAttempt;
bool wifiWasConnected;
uint32_t lastStatus;
WiFiClient plainClient;
WiFiClientSecure secureClient;
HTTPClient telemetryHttp;
bool httpReady;

String collectTelemetry() {
  String payload;
  payload.reserve(64);
  payload = "{\"";
  payload += HALL_SLOT_ID;
  payload += "\":{\"ocupado\":";
  payload += hall.occupied() ? "true" : "false";
  payload += ",\"adc\":";
  payload += hall.raw();
  payload += "}}";
  return payload;
}

bool sendTelemetry(const String& payload) {
  const bool secure = String(TELEMETRY_URL).startsWith("https://");
  if (secure && time(nullptr) < 1700000000) {
    Serial.println("Esperando hora NTP para verificar HTTPS...");
    return false;
  }
  if (!httpReady) {
    if (secure) secureClient.setCACertBundle(rootca_crt_bundle_start);
    WiFiClient& client = secure ? static_cast<WiFiClient&>(secureClient) : plainClient;
    if (!telemetryHttp.begin(client, TELEMETRY_URL)) {
      Serial.println("No se pudo iniciar HTTP.");
      return false;
    }
    telemetryHttp.setReuse(true);  // Conserva TCP/TLS entre reportes.
    telemetryHttp.setConnectTimeout(secure ? 5000 : 1500);
    telemetryHttp.setTimeout(secure ? 5000 : 2000);
    httpReady = true;
  }
  // HTTPClient limpia los encabezados al terminar cada petición.
  telemetryHttp.addHeader("Content-Type", "application/json");
  if (strlen(IOT_DEVICE_KEY) > 0) telemetryHttp.addHeader("X-Device-Key", IOT_DEVICE_KEY);
  const uint32_t started = millis();
  const int status = telemetryHttp.POST(payload);

  if (status == 204) {
    Serial.println(payload);
    Serial.printf("Reporte aceptado | HTTP %lu ms\n", millis() - started);
    return true;
  }
  Serial.printf("Servidor HTTP (%d). Revisa URL, conectividad y clave del sensor.\n", status);
  telemetryHttp.end();
  httpReady = false;
  return false;
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("Parquea Hall | ESP32-C3 Super Mini + 49E");
  Serial.printf("Pin ADC: GPIO%d | Puesto: %s | ocupado >= %d | libre <= %d\n",
                HALL_ADC_PIN, HALL_SLOT_ID, HALL_OCCUPIED_DELTA, HALL_FREE_DELTA);
  Serial.println("Calibrando baseline. Deja el puesto vacio...");
  hall.begin();
  Serial.printf("Baseline calibrado: %d\n", hall.baseline());

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, IOT_WIFI_PASSWORD);
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  lastWifiAttempt = millis();
  Serial.printf("Conectando a %s...\n", WIFI_SSID);
}

void loop() {
  hall.update();
  const uint32_t now = millis();
  const bool connected = WiFi.status() == WL_CONNECTED;

  if (connected != wifiWasConnected) {
    wifiWasConnected = connected;
    if (connected) {
      Serial.print("Wi-Fi conectado. IP: ");
      Serial.println(WiFi.localIP());
    } else {
      Serial.println("Wi-Fi desconectado.");
      telemetryHttp.end();
      httpReady = false;
    }
  }

  if (connected) {
    const int state = hall.occupied() ? 1 : 0;
    const uint32_t minInterval = lastSendFailed ? ERROR_RETRY_MS : MIN_SEND_INTERVAL_MS;
    const bool changed = state != lastSentState;
    if (now - lastSend >= minInterval && (changed || now - lastSend >= SEND_INTERVAL_MS)) {
      const bool ok = sendTelemetry(collectTelemetry());
      lastSendFailed = !ok;
      lastSend = millis();
      if (ok) lastSentState = state;
    }
  } else if (now - lastWifiAttempt >= WIFI_RETRY_MS) {
    lastWifiAttempt = now;
    WiFi.reconnect();
  }

  if (now - lastStatus >= SERIAL_STATUS_MS) {
    lastStatus = now;
    Serial.printf("raw=%d baseline=%d delta=%d estado=%s wifi=%d\n",
                  hall.raw(), hall.baseline(), hall.delta(),
                  hall.occupied() ? "OCUPADO" : "libre", static_cast<int>(WiFi.status()));
  }
  delay(5);
}
