"""Prepara credenciales locales sin guardar secretos en Git."""
import json
from pathlib import Path
import secrets
from pwdlib import PasswordHash

ROOT = Path(__file__).resolve().parents[1]


def main():
    env = ROOT / "backend" / ".env"
    if env.exists():
        raise SystemExit(
            "backend/.env ya existe; se conserva su configuración. "
            "Agrega manualmente la clave Hall a DEVICE_KEYS y crea include/config.hall.local.h."
        )
    password = secrets.token_urlsafe(15)
    device_key = secrets.token_urlsafe(36)
    hall_key = secrets.token_urlsafe(36)
    password_hash = PasswordHash.recommended().hash(password)
    env.write_text(
        f"ADMIN_USERNAME=admin\nADMIN_PASSWORD_HASH='{password_hash}'\n"
        f"DEVICE_KEYS='{json.dumps({device_key: ['A1', 'A2', 'A3', 'A4'], hall_key: ['H1']})}'\n"
        "ALLOW_ANONYMOUS_TELEMETRY=false\nENVIRONMENT=development\n"
        "HOST=0.0.0.0\nPORT=8080\n"
        "CORS_ORIGINS=http://localhost:4200,http://127.0.0.1:4200,https://localhost,capacitor://localhost\n",
        encoding="utf-8",
    )
    local = ROOT / ".local"
    local.mkdir(exist_ok=True)
    (local / "credenciales.txt").write_text(
        "SOLO PARA DESARROLLO LOCAL. No compartir ni subir a Git.\n"
        f"Usuario: admin\nContraseña: {password}\n\n"
        f"Clave sensor simulación (A1–A4): {device_key}\n"
        f"Clave sensor Hall (H1): {hall_key}\n\n"
        "Backend: backend/.env\n"
        "Simulación: include/config.local.h\n"
        "Hall real: include/config.hall.local.h\n"
        "El servidor local escucha en 0.0.0.0:8080 para que el ESP32 pueda conectarse.\n",
        encoding="utf-8",
    )
    include = ROOT / "include"
    include.mkdir(exist_ok=True)
    firmware_config = include / "config.local.h"
    if not firmware_config.exists():
        firmware_config.write_text(
            '#pragma once\n#define IOT_TELEMETRY_URL "http://host.wokwi.internal:8080/api/telemetria"\n'
            f'#define IOT_DEVICE_KEY "{device_key}"\n', encoding="utf-8",
        )
    hall_config = include / "config.hall.local.h"
    if not hall_config.exists():
        hall_config.write_text(
            "#pragma once\n"
            "// Sensor Hall 49E a 3.3 V, salida directa a GPIO0 del ESP32-C3.\n"
            "// Completa el Wi-Fi y la IP LAN de este equipo antes de flashear.\n"
            '#define IOT_WIFI_SSID "TU_WIFI"\n'
            '#define IOT_WIFI_PASSWORD "TU_CLAVE"\n'
            '#define IOT_TELEMETRY_URL "http://192.168.1.100:8080/api/telemetria"\n'
            f'#define IOT_DEVICE_KEY "{hall_key}"\n'
            "#define HALL_ADC_PIN 0\n"
            '#define HALL_SLOT_ID "H1"\n'
            "#define HALL_OCCUPIED_DELTA 400\n"
            "#define HALL_FREE_DELTA 150\n",
            encoding="utf-8",
        )
    print("Configuración creada. Consulta .local/credenciales.txt para entrar al panel.")
    print("Edita include/config.hall.local.h con tu Wi-Fi y la IP LAN de este equipo.")
    print("Compila el firmware de simulación o el entorno hall según corresponda.")


if __name__ == "__main__":
    main()
