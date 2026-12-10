# Parquea · Estacionamiento IoT

Panel de administración Angular 22, API FastAPI y firmware ESP32/Wokwi. La
simulación cubre cuatro puestos (A1–A4) y el modo Hall real un puesto (H1) con
un sensor analógico 49E en un ESP32-C3 Super Mini. Frontend responsive,
preparación para Capacitor 8 y despliegue en Railway con PostgreSQL. Funciona
localmente con SQLite sin instalar una base.

## Qué hace

- Un único administrador inicia sesión; no hay registro de usuarios ni reservas.
- Tras iniciar sesión, en la primera visita se elige simulación (A1–A4) o
  Hall real (H1). La elección se guarda por navegador y se puede cambiar desde
  Configuración.
- El sensor informa libre/ocupado y ADC. No tiene permisos de administración.
- El administrador edita nombre, sector y notas de los puestos A1–A4 y H1.
- Puede desactivar un puesto con un motivo y volver a habilitarlo.
- Los reportes del sensor no pueden reactivar un puesto deshabilitado.
- El firmware Hall calibra el baseline al arrancar y detecta ocupación por la
  desviación absoluta del ADC, con histéresis y antirrebote.
- Sin lecturas recientes, el estado pasa a Sin datos. El tiempo es configurable.
- Cambios, última lectura y sesiones persisten en la base de datos.
- Las claves de los sensores se validan por puesto y se envían en `X-Device-Key`.

## Ejecutar en este equipo

El entorno `.venv`, las dependencias, la configuración local y la compilación
Angular ya están preparados. Desde la raíz del proyecto en PowerShell:

```powershell
.\iniciar.ps1 -NoBuild
```

Abre http://127.0.0.1:8080. El usuario y contraseña locales están en
[.local/credenciales.txt](.local/credenciales.txt), excluido de Git. Tras
iniciar sesión, la primera vez el panel pide elegir **Simulación** o
**Hall real**; la elección se guarda en el navegador y se cambia desde
Configuración.
Deja la terminal abierta. Si editaste Angular usa `./iniciar.ps1` para recompilar.
Si PowerShell bloquea scripts, puedes iniciar directamente:

```powershell
.\.venv\Scripts\python.exe servidor.py
```

Para la simulación, compila con **PlatformIO: Build** (entorno `esp32dev`) y
luego inicia **F1 → Wokwi: Start Simulator**. El firmware debe incluir la clave
de `include/config.local.h`. Al iniciar la simulación A1 y A3 estarán ocupados,
A2 y A4 libres. Consulta [las pruebas y el circuito](docs/SIMULACION.md).
Para el sensor Hall real, consulta [la guía del ESP32-C3 y el 49E](docs/HALL.md).

## Instalación desde una copia nueva

Necesitas Python oficial 3.11 o superior, Node 24.15 o superior de la rama 24,
y las extensiones PlatformIO IDE y Wokwi Simulator para simular. Angular CLI 22
se detiene si la versión de Node es anterior.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r backend/requirements.txt
.\.venv\Scripts\python.exe -m backend.configure
cd frontend
npm ci
npm run build
cd ..
.\.venv\Scripts\python.exe servidor.py
```

En este equipo `python` apunta a MSYS2. El entorno `.venv` fue creado con el
Python de PlatformIO para usar las dependencias nativas de Windows. Si necesitas
recrearlo aquí sin instalar otro Python:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" -m venv .venv
```

`backend.configure` genera una contraseña aleatoria, un hash Argon2, una clave
para la simulación y otra para el Hall. Los archivos privados son `backend/.env`,
`include/config.local.h`, `include/config.hall.local.h` y
`.local/credenciales.txt`. Si `.env` ya existe, no se reemplaza; en ese caso
agrega a mano la clave de H1 en `DEVICE_KEYS` y crea el archivo del Hall desde
`include/config.hall.example.h`. El servidor local escucha en `0.0.0.0:8080`
para que el ESP32 pueda conectarse. No subas esos archivos ni firmware con
credenciales a repositorios públicos.

## Desarrollo con recarga

Terminal 1, desde la raíz:

```powershell
.\.venv\Scripts\python.exe -m uvicorn backend.main:create_app --factory --reload --port 8080
```

Terminal 2:

```powershell
cd frontend
npm start
```

Abre http://localhost:4200. Angular redirige `/api/**` y `/config.json` al backend.
Para servir una compilación nueva con `servidor.py`, compila Angular y reinicia
el servidor, especialmente si la carpeta `dist` no existía al arrancar.

## Railway y móvil

- [Guía Railway: PostgreSQL, variables y dos servicios o servicio conjunto](docs/RAILWAY.md).
- [Angular + Capacitor para Android](docs/MOVIL.md).
- [Actualización en vivo y mediciones de latencia](docs/ACTUALIZACION_EN_VIVO.md).
- [Simulación Wokwi y generación de nodos](docs/SIMULACION.md).
- [Sensor Hall 49E en ESP32-C3 Super Mini](docs/HALL.md).
- [Actualizar certificados HTTPS del firmware](certs/README.md).

Los Dockerfiles usan la raíz del repositorio como contexto. La guía detalla el
Dockerfile Path y el healthcheck para cada servicio. El backend ya está
desplegado con PostgreSQL y el frontend también está disponible. Abre el
[panel web](https://frontend-production-c52e3afc.up.railway.app); la guía contiene
las URLs y la ubicación local de las credenciales de producción.

## Estructura

| Ruta | Función |
| --- | --- |
| `frontend/` | Angular, estilos responsive, cliente API y Capacitor |
| `backend/` | API, autenticación, validación, SQLAlchemy y configuración |
| `src/main.cpp` | Simulación Wokwi: lecturas y envío HTTP local / HTTPS con CA |
| `src/hall/` | Firmware del ESP32-C3 Super Mini y sensor Hall 49E (entorno `hall`) |
| `include/config.example.h` | Ejemplo de configuración del ESP32 de simulación |
| `include/config.hall.example.h` | Ejemplo de configuración del Hall real |
| `certs/` | Bundle de CA públicas para TLS |
| `servidor.py`, `iniciar.ps1` | Arranque local |
| `Dockerfile`, `railway.json` | Despliegue conjunto |
| `frontend/Dockerfile`, `backend/Dockerfile` | Despliegue separado |
| `dashboard/index.html` | Dashboard original conservado como referencia |

## Validación

```powershell
.\.venv\Scripts\python.exe -m pip install -r backend/requirements-dev.txt
.\.venv\Scripts\python.exe -m pytest backend/tests -q
cd frontend
npm run build
cd ..
pio run -e esp32dev
pio run -e hall
```

Si `pio` no está en PATH, usa
`& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e hall` (o
`-e esp32dev`). La API tiene pruebas de permisos, validación, desactivación,
vencimiento, persistencia, configuración, CORS, logout, límite de login y el
puesto H1 del Hall. Para repetirlas también contra PostgreSQL, configura
`TEST_DATABASE_URL` con una base **local** llamada `parking_iot_test`; se crean
y eliminan esquemas aislados de prueba.

Para comprobar la UI con un backend local activo:

```powershell
.\.venv\Scripts\python.exe -m playwright install chromium
.\.venv\Scripts\python.exe tools/test_browser.py http://127.0.0.1:8080
```

La prueba de navegador usa las credenciales locales, envía lecturas de prueba
y restaura los metadatos al terminar. Capturas en `.local/screenshots/`.
La base guarda solo la lectura más reciente, sin historial de ocupación.
Se verificó el backend desplegado en Railway por HTTPS con login, telemetría y
PostgreSQL. El recorrido desde el simulador Wokwi se verifica al incorporar su
configuración de producción al firmware y reiniciar la simulación.
