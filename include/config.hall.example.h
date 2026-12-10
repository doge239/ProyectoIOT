#pragma once
// Copia como include/config.hall.local.h (ignorado por Git) y adapta estos valores.
// Sensor Hall analógico 49E alimentado a 3.3 V, salida directa a GPIO0 del ESP32-C3.

#define IOT_WIFI_SSID "TU_WIFI"
#define IOT_WIFI_PASSWORD "TU_CLAVE"

// Servidor local: usa la IP LAN de este equipo, por ejemplo:
//   #define IOT_TELEMETRY_URL "http://192.168.1.100:8080/api/telemetria"
// Railway (HTTPS):
//   #define IOT_TELEMETRY_URL "https://TU-BACKEND.up.railway.app/api/telemetria"
#define IOT_TELEMETRY_URL "http://192.168.1.100:8080/api/telemetria"
#define IOT_DEVICE_KEY "REEMPLAZAR_CON_LA_CLAVE_HALL"

#define HALL_ADC_PIN 0
#define HALL_SLOT_ID "H1"

// Ajusta con la salida Serial: acerca el vehículo y observa el valor delta.
#define HALL_OCCUPIED_DELTA 400
#define HALL_FREE_DELTA 150

// Opcionales: calibración y filtrado.
// #define HALL_BASELINE_SAMPLES 200
// #define HALL_SAMPLE_INTERVAL_MS 40
// #define HALL_DEBOUNCE_MS 400
