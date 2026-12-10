# Despliegue en Railway

El repositorio está preparado para dos modalidades. PostgreSQL almacena configuración,
última lectura por sensor y sesiones. No hay registro público de usuarios.

## Servicios desplegados

Proyecto Railway: `ProyectoIOT`, entorno `production`.

- Panel Angular: https://frontend-production-c52e3afc.up.railway.app
- API: https://backend-production-3c1ebd2f.up.railway.app
- Healthcheck del backend: https://backend-production-3c1ebd2f.up.railway.app/api/health
- Healthcheck del frontend: https://frontend-production-c52e3afc.up.railway.app/health
- PostgreSQL: servicio `Postgres` del mismo proyecto.

El servicio `frontend` usa `frontend/Dockerfile`, sirve la aplicación por HTTPS
y obtiene la dirección del backend desde `API_BASE_URL`. Su dominio está
autorizado en `CORS_ORIGINS` del backend. El backend usa `backend/Dockerfile`,
escucha en el puerto 8080 y valida `/api/health`. Las credenciales de acceso y
las claves de los sensores están en `.local/railway-credenciales.txt` y
`.local/railway-backend.env`, solo en este equipo y excluidas de Git.

Se verificaron HTTPS, salud de la base, login, lectura de puestos y telemetría
del ESP32-C3 por HTTP 204 (H1 libre/ocupado). La raíz de la URL del backend es
una API; el dashboard Angular se abre desde el dominio del frontend.

`include/config.local.h` (Wokwi) e `include/config.hall.local.h` (Hall real)
ya apuntan a este backend con sus claves de producción; ambos archivos están
excluidos de Git. No publiques esos archivos.

Este despliegue se subió desde la copia local con Railway CLI. Para actualizar
cada servicio desde la raíz, con la sesión y el proyecto ya vinculados:

```powershell
npx --yes @railway/cli up --service backend --environment production --detach
npx --yes @railway/cli up --service frontend --environment production --detach
```

Los ajustes del servicio ya seleccionan `backend/Dockerfile` con
`/api/health` y `frontend/Dockerfile` con `/health`. No es necesario ser dueño
del repositorio para subir tu copia local a un proyecto Railway al que tienes
acceso.

## Opción A: frontend y backend separados

Crea un proyecto Railway con PostgreSQL y dos servicios desde este repositorio.
En **ambos servicios deja Root Directory en la raíz del repositorio**: los
Dockerfiles usan rutas `frontend/` y `backend/` desde ese contexto.

| Servicio | Builder | Dockerfile Path | Healthcheck |
| --- | --- | --- | --- |
| Backend | Dockerfile | `backend/Dockerfile` | `/api/health` |
| Frontend | Dockerfile | `frontend/Dockerfile` | `/health` |

Configura esos campos directamente en los ajustes del servicio. Railway
deprecó Config as Code: los servicios nuevos no pueden activar `railway.json`,
y los servicios antiguos dejarán de leerlo el 1 de enero de 2027. Los
archivos JSON del repositorio se conservan como referencia para servicios
antiguos; para servicios nuevos usa los ajustes o Infrastructure as Code.
Genera un dominio público HTTPS para cada servicio.

### Variables del backend

| Variable | Valor |
| --- | --- |
| `ENVIRONMENT` | `production` |
| `DATABASE_URL` | Referencia a `DATABASE_URL` del servicio PostgreSQL |
| `ADMIN_USERNAME` | Tu nombre de administrador |
| `ADMIN_PASSWORD_HASH` | Hash Argon2 generado con el comando de abajo |
| `DEVICE_KEYS` | JSON con claves de sensores y sus puestos permitidos |
| `ALLOW_ANONYMOUS_TELEMETRY` | `false` |
| `CORS_ORIGINS` | Origen HTTPS del frontend; añadir `https://localhost,capacitor://localhost` para app móvil |
| `SESSION_HOURS` | `8`, opcional; de 1 a 24 |

El servicio define `PORT=8080` y su dominio apunta a ese puerto. El proceso escucha en `0.0.0.0:$PORT`. No copies las
credenciales locales al despliegue; genera otras para producción.

Desde el entorno Python local, genera el hash sin guardar tu contraseña:

```powershell
.\.venv\Scripts\python.exe -m backend.hash_password
```

Copia el resultado completo a `ADMIN_PASSWORD_HASH` en la interfaz de Railway,
sin comillas adicionales. Genera claves aleatorias largas para `DEVICE_KEYS`.
Para la simulación y el Hall real puedes usar dos claves distintas:

```json
{
  "CLAVE_ALEATORIA_PARA_LA_SIMULACION":["A1","A2","A3","A4"],
  "CLAVE_ALEATORIA_PARA_EL_HALL":["H1"]
}
```

Si solo usas la simulación, basta una clave con `["A1","A2","A3","A4"]`. Para
nodos separados puedes asignar una clave distinta por puesto:

```json
{
  "CLAVE_ALEATORIA_DISTINTA_PARA_A1":["A1"],
  "CLAVE_ALEATORIA_DISTINTA_PARA_A2":["A2"],
  "CLAVE_ALEATORIA_DISTINTA_PARA_A3":["A3"],
  "CLAVE_ALEATORIA_DISTINTA_PARA_A4":["A4"],
  "CLAVE_ALEATORIA_DISTINTA_PARA_H1":["H1"]
}
```

Esos valores son ejemplos de formato: sustitúyelos por secretos aleatorios.
Las claves viven en el firmware y en el backend, nunca en Angular. Una clave
solo puede reportar los puestos de su lista; `["H1"]` no autoriza A1–A4.

La primera ejecución crea las tablas y los puestos A1–A4 y H1 automáticamente.
Los reinicios conservan nombres, desactivaciones y lecturas; una lectura vencida
se muestra sin datos. Una base existente recibe H1 en el siguiente arranque
porque la inicialización crea los puestos que falten; no hay migraciones
automáticas de columnas. Versiona las migraciones si amplías las tablas antes
de actualizar una base en producción.

### Variables del frontend

Define `API_BASE_URL=https://TU-BACKEND.up.railway.app`, **sin `/api` al final**.
El servidor entrega `/config.json` con esa URL en cada arranque. Cambiarla no
requiere recompilar Angular. La dirección de la API es pública y no contiene
credenciales. La contraseña se ingresa en el login; la sesión se conserva por
pestaña en `sessionStorage`, expira y se revoca al cerrar sesión.

En `CORS_ORIGINS` del backend usa exactamente el origen del frontend, sin
barra final ni rutas. No uses `*`. CORS no sustituye la autenticación.

El selector **Simulación / Hall real** es una preferencia del navegador
(`localStorage`, clave `parking-mode`). No se configura en Railway ni cambia la
API; el panel filtra A1–A4 o H1 según el modo elegido.

## Opción B: un servicio para Angular y API

Selecciona Builder Dockerfile y Dockerfile Path `Dockerfile`, de la raíz, con
PostgreSQL. Configura el healthcheck `/api/health`. El Dockerfile
compila Angular y FastAPI sirve los archivos y `/api` bajo el mismo dominio.
Configura las variables de backend de la tabla anterior. `CORS_ORIGINS` puede
quedar vacío para la web del mismo origen; añade los orígenes de Capacitor si
lo usas. No hace falta `API_BASE_URL` en esta modalidad.

## Conectar la simulación y el Hall real

### Simulación Wokwi

Edita `include/config.local.h` (creado para la prueba local y excluido de Git):

```cpp
#pragma once
#define IOT_TELEMETRY_URL "https://TU-BACKEND.up.railway.app/api/telemetria"
#define IOT_DEVICE_KEY "LA_CLAVE_QUE_CONFIGURASTE_EN_DEVICE_KEYS"
```

Recompila con **PlatformIO: Build** y reinicia Wokwi. El ESP32 verifica HTTPS
con las CA Mozilla incluidas y sincroniza su reloj por NTP. No se omite la
verificación del certificado. Permite salida a Internet y NTP en la red del
montaje físico. Ajusta también SSID, contraseña y canal Wi-Fi siguiendo
`include/config.example.h` (canal `0` para selección automática en una red real).
`wokwi.toml` usa el firmware de `.pio/build/esp32dev`; en el panel elige
**Simulación** para ver A1–A4.

### Hall real

Edita `include/config.hall.local.h` (creado por `backend.configure`, excluido
de Git) con la URL HTTPS y la clave que asignaste a `["H1"]`:

```cpp
#pragma once
#define IOT_WIFI_SSID "TU_WIFI"
#define IOT_WIFI_PASSWORD "TU_CLAVE"
#define IOT_TELEMETRY_URL "https://TU-BACKEND.up.railway.app/api/telemetria"
#define IOT_DEVICE_KEY "LA_CLAVE_HALL_DE_DEVICE_KEYS"
#define HALL_ADC_PIN 0
#define HALL_SLOT_ID "H1"
```

Compila y sube el entorno `hall`:

```powershell
pio run -e hall -t upload
pio device monitor -b 115200
```

El ESP32-C3 usa el bundle de CA del repositorio, verifica HTTPS y sincroniza
la hora por NTP. En el panel elige **Hall real** para ver H1. Deja el puesto
vacío al encender para calibrar el baseline. La guía de cableado, calibración y
diagnóstico está en [HALL.md](HALL.md).

HTTP 204 confirma un reporte aceptado. HTTP 401 indica clave inválida; 403,
que el dispositivo reporta un puesto que su clave no autoriza. La clave de un
sensor no permite iniciar sesión, leer el panel ni editar puestos.

La desactivación es administrativa: no corta la alimentación del dispositivo
y no cambia la lectura física. El puesto queda fuera de los disponibles
hasta que el administrador lo habilite.

## Verificación tras desplegar

1. `GET https://TU-BACKEND/api/health` devuelve `{"status":"ok"}`.
2. El frontend abre, permite iniciar sesión y muestra el selector de modo.
3. En modo Simulación, Wokwi recibe HTTP 204 y aparecen A1–A4.
4. En modo Hall real, el ESP32-C3 recibe 204 y H1 muestra ADC y estado; acerca
   un imán para verlo ocupado y retíralo para verlo libre.
5. Desactiva A2 con un motivo: permanece deshabilitado aunque el sensor reporte.
6. Reinicia el backend: los cambios persisten en PostgreSQL y H1 sigue creado.
7. Detén los sensores: los puestos habilitados pasan a sin datos al vencer su
   reporte.

Solo se guarda la última lectura por puesto; esta versión no incluye histórico
ni reservas. Haz copias de seguridad de PostgreSQL según lo que necesites
conservar. Un administrador puede cambiar los metadatos de A1–A4 y H1; agregar
sensores nuevos implica ampliar también sus identificadores, `DEVICE_KEYS` y
firmware.

Referencias oficiales: [Infrastructure as Code y cambio de configuración](https://docs.railway.com/infrastructure-as-code),
[monorepos](https://docs.railway.com/deployments/monorepo),
[configuración como código](https://docs.railway.com/reference/config-as-code) y
[variables](https://docs.railway.com/guides/variables).
