# Probar con Wokwi

Tras iniciar sesión, el panel pregunta en la primera visita si usar
**Simulación** o **Hall real**. Esta guía cubre la simulación Wokwi con los
puestos A1–A4. El modo Hall real
usa un ESP32-C3 Super Mini y un sensor 49E; consulta [HALL.md](HALL.md). En
modo Simulación, H1 no se muestra aunque el backend lo tenga creado.

## Configuración activa en este equipo: Railway

El firmware optimizado conserva la conexión HTTPS y detecta cambios cada
40 ms. Intenta enviar inmediatamente los cambios de ocupación, con un mínimo
de 100 ms entre envíos, y mantiene reportes periódicos cada 750 ms más la
duración de la petición. Después de recompilar, reinicia Wokwi para cargarlo.
En el monitor serial aparece `Reporte aceptado | HTTP ... ms` para observar
la duración real de cada envío. El primer envío puede tardar más por Wi-Fi,
sincronización NTP y establecimiento de TLS.

`include/config.local.h` apunta ahora al backend de producción con su clave
de sensor, y el firmware principal se recompiló con esa configuración.
Detén una simulación que ya estuviera abierta y vuelve a ejecutar
**F1 → Wokwi: Start Simulator** para cargar el firmware nuevo. Abre la APK
o el [panel web](https://frontend-production-c52e3afc.up.railway.app) e inicia
sesión con las credenciales de producción. Elige **Simulación** para ver
A1–A4. No necesitas ejecutar el servidor Python local para esta conexión.

Sube el potenciómetro A2 al máximo para verlo ocupado; bájalo al mínimo para
verlo libre. Si un puesto está deshabilitado administrativamente, debes
habilitarlo desde el panel para que su estado visible refleje la ocupación.
Al detener los reportes de un puesto, se mostrará sin datos después del
tiempo configurado (cinco segundos por defecto).

La configuración local anterior se conserva en
`.local/config-antes-de-railway.h`. Para volver a usar el servidor local,
copia ese archivo a `include/config.local.h` y recompila antes de simular.

## Alternativa: servidor local

1. Inicia el backend y el frontend compilado con `./iniciar.ps1` desde PowerShell.
2. Compila el ESP32 con **PlatformIO: Build**. El firmware debe incorporar la
   clave de `include/config.local.h`, creada por `python -m backend.configure`.
3. Presiona **F1 → Wokwi: Start Simulator**.
4. Abre http://127.0.0.1:8080 e ingresa con `.local/credenciales.txt`.

A1 y A3 parten ocupados, A2 y A4 libres. Sube el potenciómetro de A2 al máximo
para verlo ocupado. Mueve el interruptor de A3 a la izquierda: unos cinco
segundos sin reportes después, se verá sin datos. El tiempo se puede ajustar
en Configuración.

En Puestos, edita A2 y desmarca Puesto habilitado. Indica un motivo y guarda.
Aunque muevas su potenciómetro, A2 queda deshabilitado; la ficha sigue mostrando
el estado del sensor por separado. Al habilitarlo vuelve a reflejar la lectura
vigente, o sin datos si ya venció.

| Puesto | Potenciómetro ADC1 | Interruptor pull-up |
| --- | --- | --- |
| A1 | GPIO34 | GPIO25 |
| A2 | GPIO35 | GPIO26 |
| A3 | GPIO32 | GPIO27 |
| A4 | GPIO33 | GPIO14 |

Potenciómetros a 3,3 V y GND. Interruptor central al GPIO; derecho a GND.
ADC >= 2500 significa ocupado, <= 1800 libre; entre ambos se conserva el
último estado. El potenciómetro representa la señal de un magnetómetro para
esta demostración. El magnetómetro físico y la fuente/reguladores de 12 V no
se implementan en esta simulación.

Para crear los nodos individuales, ejecuta:

```powershell
.\.venv\Scripts\python.exe generar_nodos.py
```

Se crean `nodos/A1` a `nodos/A4` con código, circuito y bundle de certificados.
Si existe configuración local, también se copia para que los nodos funcionen
con el servidor actual. Esos archivos contienen la clave del sensor y `nodos/`
está excluido de Git. Para producción asigna claves individuales en cada nodo
y en `DEVICE_KEYS`, como explica la guía Railway. Compila cada nodo antes de
simular. No ejecutes la demo de cuatro canales y los nodos a la vez, porque
reportarían sobre los mismos identificadores.

El firmware usa HTTP solo en el servidor local. Para Railway usa la URL HTTPS
de tu backend. Cambiar el nombre visible de A1 no cambia su identificador físico.

## Cambiar entre simulación y Hall

El modo se guarda por navegador en `localStorage` (`parking-mode`). Cámbialo
desde el distintivo del modo en la barra superior o desde **Configuración →
Fuente de los puestos**. No hace falta reiniciar el backend ni volver a
flashear.

- **Simulación:** muestra A1–A4. Es la opción que usa Wokwi.
- **Hall real:** muestra solo H1 con el diagnóstico del sensor 49E.
- H1 existe en el backend en ambos modos; el filtro es visual.

`wokwi.toml` apunta a `.pio/build/esp32dev/firmware.bin`, así que compila el
entorno `esp32dev` antes de iniciar el simulador. El entorno `hall` está
pensado para la placa física y no se simula en Wokwi. Para el montaje real
consulta [HALL.md](HALL.md).
