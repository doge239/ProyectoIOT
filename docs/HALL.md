# Sensor Hall 49E en ESP32-C3 Super Mini

Este modo agrega un puesto real, **H1**, a partir de un sensor Hall analógico
49E conectado directamente a un **ESP32-C3 Super Mini**. La simulación de
Wokwi sigue disponible con los puestos A1–A4; el panel permite elegir una u
otra fuente por navegador.

## Conexión

| 49E | ESP32-C3 Super Mini |
| --- | --- |
| VCC | 3.3 V |
| GND | GND |
| OUT | GPIO0 (ADC1_CH0) |

- Alimenta el 49E a **3.3 V**, no a 5 V, para que su salida no supere el rango
  del ADC del C3.
- Une las tierras del sensor y de la placa.
- Añade un condensador de **100 nF entre OUT y GND** cerca del sensor para
  reducir ruido. Es opcional, pero recomendable.
- GPIO0 es ADC1 y funciona con Wi-Fi encendido. No se necesita multiplexor.
- El C3 solo usa Wi-Fi de **2.4 GHz**.

Con 3.3 V el 49E queda cerca de la mitad de su salida cuando no hay campo
(baseline aproximado de 1.65 V); el valor ADC exacto depende del módulo. El
ADC se configura a 12 bits y atenuación de 11 dB, cuyo rango útil ronda los
2.5 V. Un campo magnético muy fuerte puede recortar la lectura, pero la
desviación respecto al baseline suele seguir siendo suficiente para detectar
el vehículo.

## Cómo detecta la ocupación

El firmware de `src/hall/`:

1. Espera 300 ms y promedia 200 muestras para calibrar el **baseline** con el
   puesto vacío al encender.
2. Cada 40 ms promedia 16 lecturas y calcula `delta = abs(raw - baseline)`.
   Usa el valor absoluto, así que detecta el campo sin importar el polo del
   imán.
3. Marca ocupado cuando `delta >= HALL_OCCUPIED_DELTA` (400 por defecto) y
   libre cuando `delta <= HALL_FREE_DELTA` (150). Entre ambos valores conserva
   el último estado.
4. Exige que la nueva condición se mantenga durante `HALL_DEBOUNCE_MS`
   (400 ms) antes de cambiar.
5. Envía `{"H1":{"ocupado":true|false,"adc":...}}` al backend cada 750 ms, o
   antes si cambia el estado.

Los umbrales están en el firmware, no en el panel. Ajusta `HALL_OCCUPIED_DELTA`
y `HALL_FREE_DELTA` después de observar la salida Serial con el vehículo
(retíralo y acércalo) y deja una separación clara entre ambos.

## Configuración local

Si `backend/.env` no existe, `backend.configure` crea todo:

```powershell
.\.venv\Scripts\python.exe -m backend.configure
```

Esto genera `backend/.env` con dos claves de sensor, `include/config.local.h`
para la simulación y `include/config.hall.local.h` para el Hall. Completa en
`include/config.hall.local.h`:

```cpp
#define IOT_WIFI_SSID "TU_WIFI"
#define IOT_WIFI_PASSWORD "TU_CLAVE"
#define IOT_TELEMETRY_URL "http://IP_LAN_DE_ESTE_PC:8080/api/telemetria"
#define IOT_DEVICE_KEY "LA_CLAVE_HALL_GENERADA"
```

- Usa la IP LAN del equipo que ejecuta el backend, no `127.0.0.1`.
- El servidor debe escuchar en `HOST=0.0.0.0`; `backend.configure` ya lo
  escribe así en `.env`. Si tu `.env` existía antes, cámbialo y reinicia.
- Permite el puerto 8080 en el firewall de Windows y conecta el PC y el ESP32
  a la misma red.
- `include/config.hall.local.h` está excluido de Git.

Si `backend/.env` ya existe, no se reemplaza. Agrega a mano una clave nueva a
`DEVICE_KEYS` con el puesto `["H1"]` y crea el archivo del Hall copiando
`include/config.hall.example.h`.

El backend crea el puesto **H1** (`Hall 1`, sector `Sector Hall`) la primera
vez que arranca. No hay migración de esquema: las bases existentes reciben H1
en el siguiente arranque porque la inicialización siembra los puestos que
falten.

## Compilar y flashear

El entorno `hall` compila solo `src/hall/` para la placa
`esp32-c3-devkitm-1`:

```powershell
pio run -e hall -t upload
pio device monitor -b 115200
```

Si `pio` no está en PATH:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e hall -t upload
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device monitor -b 115200
```

Al arrancar, deja el puesto vacío. El monitor muestra el pin, el baseline, el
valor `raw`, `delta` y el estado. Ejemplo:

```text
Parquea Hall | ESP32-C3 Super Mini + 49E
Pin ADC: GPIO0 | Puesto: H1 | ocupado >= 400 | libre <= 150
Calibrando baseline. Deja el puesto vacio...
Baseline calibrado: 2043
raw=2045 baseline=2043 delta=2 estado=libre
```

### Problemas al flashear o al abrir el monitor

- Si la placa Super Mini no acepta la subida, descomenta
  `board_build.flash_mode = dio` en `platformio.ini` y vuelve a intentar.
- Si no aparece el puerto Serial por USB nativo, agrega
  `build_flags = -DARDUINO_USB_CDC_ON_BOOT=1` al entorno `hall` y recompila.
- Mantén pulsado **BOOT** al conectar si la placa no entra en modo descarga.
- El monitor usa 115200 baudios.

## Panel y modos

Tras iniciar sesión, en la primera visita el panel pregunta **Simulación** o
**Hall real**. La elección se guarda en `localStorage` con la clave
`parking-mode` y se puede cambiar desde el distintivo del modo en la barra
superior o desde **Configuración → Fuente de los puestos**.

- **Hall real:** solo se muestra H1, con una tarjeta de diagnóstico (estado
  del sensor, ADC y último reporte).
- **Simulación:** se muestran A1–A4 y se oculta H1.
- Un puesto deshabilitado se muestra como **Desactivado** y queda fuera de los
  disponibles, aunque el sensor siga reportando.

H1 se crea siempre en el backend; el filtro es solo visual. Esto permite
cambiar de modo sin reiniciar el servidor ni volver a flashear.

## Railway

Para usar el Hall con el backend de Railway:

1. Agrega la clave del Hall a `DEVICE_KEYS` en el servicio del backend:
   `{"CLAVE_SIMULACION...":["A1","A2","A3","A4"],"CLAVE_HALL...":["H1"]}`.
2. En `include/config.hall.local.h` usa la URL HTTPS:
   `#define IOT_TELEMETRY_URL "https://TU-BACKEND.up.railway.app/api/telemetria"`.
3. Compila con `pio run -e hall -t upload`. El firmware verifica el
   certificado con el bundle de CA incluido y sincroniza la hora por NTP.

La guía completa de despliegue está en [RAILWAY.md](RAILWAY.md).

## Verificación rápida

```powershell
.\.venv\Scripts\python.exe -m pytest backend/tests -q
pio run -e hall
pio run -e esp32dev
```

En el panel, con el modo Hall real, acerca un imán al sensor: H1 debe pasar a
ocupado y el ADC debe cambiar. Al retirarlo debe volver a libre después del
antirrebote. Un HTTP 204 en el monitor confirma que el backend aceptó el
reporte; 401 indica clave inválida y 403 que la clave no tiene el puesto H1.

## Diagnóstico

| Síntoma | Revisa |
| --- | --- |
| El ADC no cambia | Alimentación a 3.3 V, GND común, OUT en GPIO0, soldaduras y el imán. |
| Siempre ocupado | Baseline calibrado con un imán cerca, umbral demasiado bajo o campo residual. Reinicia vacío y ajusta los deltas. |
| Cambios intermitentes | Añade el condensador de 100 nF, aleja el sensor de fuentes de ruido y aumenta `HALL_DEBOUNCE_MS`. |
| El valor se queda en el máximo | Campo muy fuerte o saturación del ADC; aleja el imán o reduce su tamaño. La detección por delta puede seguir funcionando. |
| HTTP 401 | La clave de `IOT_DEVICE_KEY` no coincide con ninguna de `DEVICE_KEYS`. |
| HTTP 403 | La clave del Hall no incluye `["H1"]` o se está enviando otro identificador. |
| No conecta al backend local | `HOST=0.0.0.0`, IP LAN correcta, firewall y misma red Wi-Fi de 2.4 GHz. |
| No aparece el Serial | Agrega `-DARDUINO_USB_CDC_ON_BOOT=1` y recompila. |
| Falla la subida | Prueba `board_build.flash_mode = dio` y el botón BOOT. |

El sensor no tiene permisos de administración: solo puede reportar H1. La
desactivación de un puesto es administrativa y no corta la alimentación del
ESP32.
