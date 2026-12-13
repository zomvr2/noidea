# AGENTS.md — NoIdea

Guía para agentes de código (Claude Code, Codex, etc.) y para el equipo. Léela completa antes de cambiar algo.
Idioma del proyecto: **español** (documentación, mensajes de UI, commits). Los identificadores de código van en inglés.

## Qué es NoIdea

Prototipo a pequeña escala de un sistema de distribución de agua para comunidades abastecidas por estanques
comunitarios y camiones aljibe. Dos objetivos:

1. Controlar cuánta agua retira cada familia (cuotas, reservas, comprobantes).
2. Monitorear el nivel de los estanques, verlos en un mapa y gestionar recargas antes de que se agoten.

No es una instalación real: el objetivo es demostrar que app móvil, nube y dispensador funcionan juntos.
**Nunca se usa agua destinada a consumo humano en las pruebas.**

## Arquitectura (resumen)

```
                    ┌──────────── Supabase ────────────┐
[App Expo] ─Auth/lecturas RLS/Realtime──> Postgres + Auth + Realtime <──Realtime (órdenes firmadas)── [ESP32]
     │                                        ▲    │ Broadcast                                       │
     └──HTTPS (JWT)──> [API Hono en Vercel] ──┘    └──────────────────────────────────────────────────┘
                              ▲                                                                       │
                              └──────────── HTTPS firmado HMAC (telemetría y eventos) ────────────────┘
```

- **App** (Expo): login, mapa de estanques (MapLibre + OpenFreeMap) con nivel en vivo, ubicación de estanques
  por NFC + GPS (admin), retiros.
- **API** (Vercel, Hono): reglas de negocio. Autoriza retiros, envía órdenes al ESP32, recibe su telemetría.
- **Supabase**: Postgres (datos y funciones transaccionales de saldo), Auth, Realtime.
- **ESP32 DevKit (WROOM-32)**: sensores, mini bomba (vía L298N), LCD y seguridad local. Conectado por Wi-Fi; ya no hay PC
  ni cable USB en el flujo.

Detalle en [docs/arquitectura.md](docs/arquitectura.md).

## Estructura del monorepo

| Ruta | Qué contiene | Stack |
|---|---|---|
| `app/` | App móvil | Expo SDK 58, Expo Router, supabase-js, MapLibre RN 11, expo-location, react-native-nfc-manager |
| `api/` | API serverless (proyecto Vercel, Root Directory = `api`) | Node 24, Hono, supabase-js, zod |
| `supabase/` | Migraciones SQL y seed | Postgres (Supabase) |
| `packages/shared/` | Tipos de dominio, contratos de API, mapeo de filas y **protocolo del dispositivo** | TypeScript puro, un solo archivo |
| `firmware/noidea_esp32/` | Firmware del ESP32 | Arduino-ESP32 core 3.x |
| `docs/` | Arquitectura, protocolo, hardware, datos, API, roadmap | Markdown |

`app/AGENTS.md` tiene reglas adicionales de Expo; aplícalas al trabajar en `app/`.

## Reglas de responsabilidad (no negociables)

- **Reglas de negocio solo en la API y en funciones SQL** (`authorize_withdrawal`, `finish_withdrawal`, …).
  La app nunca decide si un retiro está autorizado ni escribe tablas de negocio: lee con RLS y pide a la API.
- **La clave secreta de Supabase solo existe en Vercel** (y en `api/.env.local` para desarrollo). La app y el
  ESP32 solo usan la clave pública (`sb_publishable_...`).
- **El ESP32 no conoce familias, cuentas ni saldos.** Ejecuta órdenes firmadas (OPEN/STOP/LCD), mide y aplica
  seguridad local. La conversión distancia → litros vive en la API.
- **Toda orden al ESP32 va firmada con HMAC-SHA256** del secreto del dispositivo y con marca de tiempo; toda
  petición del ESP32 a la API también. Nunca enviar el secreto por la red.
- **El protocolo del dispositivo vive en `packages/shared/src/index.ts`** (sección «Protocolo del dispositivo») y en
  [docs/protocolo-dispositivo.md](docs/protocolo-dispositivo.md). Si cambias el protocolo, actualiza en el mismo
  cambio: el TS, sus tests, el firmware, el simulador (`api/scripts/device-simulator.ts`) y el documento.
  Sube `PROTOCOL_VERSION` / `PROTO_VERSION` si rompe compatibilidad.
- La **ubicación de un estanque** solo la fija un **admin**: escanea la etiqueta NFC en terreno y se guarda el GPS
  del teléfono con su precisión. Las familias no pueden moverla.
- Esquema de base de datos: solo por migraciones en `supabase/migrations/` (nunca editar una ya aplicada).
  Toda tabla nueva con RLS habilitado y políticas explícitas.

## Honestidad de las mediciones (regla clave del proyecto)

El prototipo **no tiene caudalímetro ni electroválvula**. Por lo tanto:

- El volumen entregado = `tiempo de apertura × caudal calibrado`, guardado con `measurementMethod: "estimated_time"`.
  La UI lo muestra como **"≈ X L (estimado)"**, nunca como medición exacta.
- El nivel del estanque también es estimado (HC-SR04): mostrar "≈". La diferencia de nivel antes/después de un
  retiro se guarda como verificación cruzada (`level_delta_l`).
- Redondear volúmenes estimados a 0,1 L como máximo.
- El simulador (`npm run simulate`) existe solo para desarrollar. Usa un dispositivo con `simulated = true` y la app
  muestra el banner "SIMULADOR". Nunca se presenta como dato real.
- Funciones que dependen de hardware ausente quedan marcadas **PENDIENTE** en código y docs.

## Hardware

ESP32 DevKit (WROOM-32) + componentes del kit KA-23: **HC-SR04** (nivel continuo), **sensor de nivel resistivo**
(respaldo de nivel crítico), **mini bomba sumergible** con driver **L298N** (`IN1` en GPIO 18; la bomba no cierra el paso: salida de la
manguera sobre el nivel máximo para evitar sifón),
**LCD 16x2 + driver I2C**. Reservado: **relé** (futura electroválvula). Etiqueta del estanque: tarjeta/llavero RFID
del kit (la lee el NFC del teléfono). El Arduino Uno del kit solo reparte 5 V a la bomba: sin programa, con sus
pines `5V`/`GND` directo a los tornillos del L298N. **L298N: jumper en `ENA` obligatorio** (sin él la bomba no
parte).
**El ESP32 es de 3,3 V:** el ECHO del HC-SR04 va con divisor de tensión. Pines, cableado y calibración:
[docs/hardware.md](docs/hardware.md).

## Comandos

Desde la raíz (npm workspaces):

```bash
npm install                 # instala todo el monorepo
npm run dev:api             # API local en http://localhost:3000 (lee api/.env.local)
npm run dev:app             # Expo dev server (requiere development build por MapLibre y NFC)
npm run simulate            # simulador del ESP32 (solo desarrollo)
npm run typecheck           # TypeScript en shared, api y app
npm test                    # tests (shared + api)
npm run users:create -w api # usuarios de prueba en Supabase Auth
```

Base de datos: aplicar `supabase/migrations/*.sql` y `supabase/seed.sql` (MCP de Supabase o CLI `supabase db push`).
Despliegue: proyecto Vercel con Root Directory `api`; variables `SUPABASE_URL` y `SUPABASE_SECRET_KEY`.

App nativa: MapLibre y NFC no funcionan en Expo Go → `npx expo run:android` (o EAS development build).

Firmware: Arduino IDE 2, placa "ESP32 Dev Module" (core esp32 3.x), librerías LiquidCrystal I2C,
WebSockets (Markus Sattler) y ArduinoJson 7. Copiar `secrets.example.h` a `secrets.h`. Con CLI:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/noidea_esp32
```

## Puesta en marcha desde cero (para agentes IA)

Si te piden «prepara el proyecto», «déjalo funcionando» o es un clon recién descargado, sigue estos pasos en orden.
Informa al final qué quedó listo y qué falta. **Nunca inventes claves ni las pidas por un canal público**: si falta una,
pídela al usuario y continúa con lo que no dependa de ella.

1. **Requisitos.** Comprueba `node -v` (≥ 24) y `git --version`. Si falta Node 24, dile al usuario cómo instalarlo
   (no lo instales sin permiso). Para la app Android también hace falta Android Studio (SDK y `adb`).
2. **Dependencias:** `npm install` en la raíz (instala app, api y shared).
3. **Verificación base:** `npm run typecheck` y `npm test`. Deben pasar antes de seguir.
4. **Archivos de claves** (todos en `.gitignore`; créalos desde su `.example`, nunca los subas):

   | Archivo | Origen | Necesario para |
   |---|---|---|
   | `app/.env.local` | `app/.env.example` | App móvil |
   | `api/.env.local` | `api/.env.example` | API local, simulador, `users:create` |
   | `firmware/noidea_esp32/secrets.h` | `secrets.example.h` | Firmware del ESP32 |

   Por defecto se usa el entorno **compartido** ya desplegado (API `https://noidea-api.vercel.app` y su proyecto
   Supabase): `API_URL`, `EXPO_PUBLIC_API_URL` y `API_HOST` apuntan ahí. Los valores privados (clave pública y URL de
   Supabase, `DEVICE_ID`, `DEVICE_SECRET_HEX`, y la clave secreta solo si el usuario va a usar scripts de la API)
   los entrega el responsable del proyecto: pregúntaselos al usuario. Wi-Fi del ESP32: red de **2,4 GHz** del usuario.
   Si el usuario tiene acceso al MCP de Supabase del proyecto, la URL y la clave pública se pueden obtener de ahí; el
   `secret` del dispositivo, con `select id, secret from public.devices;`.
5. **Firmware (Arduino).** Busca `arduino-cli` en el PATH; en Windows también viene con Arduino IDE 2 en
   `%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`. Luego:

   ```bash
   arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
   arduino-cli core update-index && arduino-cli core install esp32:esp32
   arduino-cli lib install "LiquidCrystal I2C" WebSockets ArduinoJson
   arduino-cli compile --fqbn esp32:esp32:esp32 firmware/noidea_esp32
   arduino-cli compile --fqbn esp32:esp32:esp32 firmware/tools/i2c_scanner
   ```

   Para compilar sin `secrets.h` real, copia el sketch a una carpeta temporal con `secrets.example.h` como
   `secrets.h`; no crees un `secrets.h` falso dentro del repo. **Subir a la placa** (`arduino-cli upload -p <COM>`)
   solo con el ESP32 conectado y con permiso del usuario; `arduino-cli board list` muestra el puerto.
   El armado físico lo hace una persona con el manual: https://zomvr2.github.io/noidea/ (`docs/manual-armado.html`).
   Primero se prueba el cableado con `firmware/wokwi/sketch.ino` (copiado a una carpeta con su mismo nombre).
6. **App Android** (opcional, requiere teléfono por USB con depuración activada o emulador):
   `cd app && npx expo run:android`. Después, `npm run dev:app`. No funciona en Expo Go (MapLibre y NFC).
7. **Sin hardware:** `npm run dev:api` y `npm run simulate` (necesitan `api/.env.local` completo).
8. **Entorno propio** (solo si el usuario lo pide en vez del compartido): ver «Montar un entorno propio» en
   [README.md](README.md). Aplicar migraciones y `seed.sql`, `npm run users:create -w api`, desplegar `api/` en Vercel.

Lo que un agente **no** puede hacer por el usuario: armar el circuito, conectar la placa, crear cuentas, ni obtener
claves que nadie le dio. Dilo claramente en el resumen final.

## Probar el hardware conectado (para agentes IA)

Con la placa conectada al PC, un agente puede accionar la bomba y leer los sensores por el puerto serie.

1. **Identifica los puertos** (Windows: `Get-PnpDevice -PresentOnly -Class Ports`). El ESP32 es el
   **Silicon Labs CP210x**. El Arduino UNO es el **CH340**: no lo toques, no lleva programa. Los
   «Standard Serial over Bluetooth» no son placas. Para confirmar el ESP32, usa `esptool --port COMx flash-id`.
2. **Mira qué programa tiene la placa antes de flashear.** Abre el puerto a 115200 con **DTR y RTS apagados**:
   así no se reinicia ni corta la bomba. Si cada 2 s llega `d=… respaldo=… bomba=…`, está el banco de pruebas
   (`firmware/wokwi/sketch.ino`). Si responde a `status` con `wifi=… link=…`, está el firmware principal.
3. **Banco de pruebas:** comandos `open`, `close`, `level` y `relay-test`. `open` **no tiene apagado automático**.
   Siempre manda `close` en un `finally`. Antes, comprueba que `respaldo` esté sobre el umbral (`BACKUP_DRY_THRESHOLD`).
   Si el usuario pide dejar la bomba encendida, avísale que nada la apaga sola.

   ```powershell
   $p = New-Object System.IO.Ports.SerialPort 'COM11',115200; $p.DtrEnable=$false; $p.RtsEnable=$false; $p.Open()
   try { Start-Sleep 3; $null=$p.ReadExisting(); try { $p.Write("open`n"); Start-Sleep 3 } finally { $p.Write("close`n") }
         Start-Sleep 2; $p.ReadExisting() } finally { $p.Close() }
   ```

4. **Solo ves el estado del pin, no la bomba.** `bomba=ON` significa que GPIO 18 subió. Si giró o salió agua lo
   confirma el usuario: pregúntale en vez de decir «funciona». Si no parte, sigue la tabla
   «Diagnóstico: la bomba no parte» de [docs/hardware.md](docs/hardware.md).
5. **No fabriques un `OPEN` firmado a mano** por Realtime. Su `id` queda guardado como `lastOpenId` en la memoria de
   la placa, y los retiros reales con un id menor se ignoran sin aviso. La prueba de punta a punta es un retiro real
   desde la app o la API.
6. Mientras el agente usa el puerto, el usuario no debe abrir el Monitor Serie del IDE: el puerto queda ocupado y la
   placa se reinicia.

**Guiar al usuario en el armado:** suele no saber de electrónica. Da tablas «Cable | Desde | Hasta» con los nombres
impresos en las placas (`3V3`, `IN1`, tornillo `5V`) y una prueba por mensaje, con qué esperar en cada caso. Si un
paso del manual resultó mal, corrige `docs/manual-armado.html` y `docs/hardware.md` en el mismo cambio.

## Convenciones

- TypeScript estricto. Sin `any` salvo en bordes con librerías sin tipos (comentado).
- API: validación con `zod` en cada ruta; errores `{ error: { code, message } }`. Las funciones SQL lanzan
  `RAISE EXCEPTION '<CODIGO>'` y `api/src/lib/errors.ts` las traduce.
- Funciones SQL de negocio: `security definer`, `set search_path = ''`, ejecutables solo por `service_role`.
- Unidades: litros (`...L` / `_l`), mm (`...Mm` / `_mm`), ms (`...Ms` / `_ms`), fechas ISO UTC / `timestamptz`.
- `packages/shared` es un único archivo sin imports relativos (compatibilidad Metro / Node / Vercel).
- App: rutas en `app/src/app/`; el resto en `src/lib`, `src/features/<x>`, `src/components`.
- Firmware: seguridad y válvula en el núcleo 1 (`loop`); red en tareas del núcleo 0. Comunicación solo por colas.
  Sin `String` dinámico en rutas críticas.
- Commits en español, Conventional Commits (`feat(api): ...`, `fix(firmware): ...`).

## Antes de dar una tarea por terminada

1. `npm run typecheck` y `npm test` pasan.
2. Si tocaste firmware: compila para `esp32:esp32:esp32`.
3. Si tocaste protocolo, API o esquema: docs actualizados en el mismo cambio.
4. Si algo no se pudo probar con hardware real o contra Supabase/Vercel reales, dilo explícitamente.

## Seguridad física del prototipo

- L298N y bomba con fuente 5 V externa (≥1 A) y GND común con el ESP32; nunca desde el pin 3V3. La bomba nunca
  funciona en seco ni con agua de consumo.
- ECHO del HC-SR04 (5 V) siempre con divisor 1 kΩ / 2 kΩ hacia el GPIO 19.
- No conectar la batería de 9 V directo a la bomba ni al relé.
- El firmware cierra la válvula ante: tiempo cumplido, `STOP`, enlace Realtime caído 3 s, respaldo seco o tope de
  60 s. Ninguna de estas protecciones se debe quitar.

## Roadmap

Ver [docs/roadmap.md](docs/roadmap.md).
