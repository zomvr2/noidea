# Hardware del prototipo

Controlador: **ESP32 DevKit (WROOM-32)**, conectado por Wi-Fi. Componentes del kit **KA-23** (UCN).
Lo que no está disponible se marca **PENDIENTE**. El Arduino Uno del kit ya no se usa.

Armado paso a paso: [manual-armado.html](manual-armado.html). Circuito completo (tabla de conexiones, verificación de tensiones y corrientes, montaje en protoboard y
diagrama Wokwi): [circuito.md](circuito.md).

## Componentes y uso

| Componente | Uso en NoIdea | Estado |
|---|---|---|
| ESP32 DevKit WROOM-32 | Controlador con Wi-Fi | En uso |
| Sensor ultrasónico (HC-SR04) | Nivel continuo (distancia a la superficie) | En uso |
| Sensor de nivel de agua (resistivo) | Respaldo de **nivel crítico**, cerca del fondo | En uso |
| Mini bomba sumergible (3–6 V, 2 cables) + driver **L298N** | Impulsa el agua desde el fondo del estanque por una manguera; sin agujeros en la pared | En uso |
| LCD 16x2 + driver I2C | Estado local | En uso |
| Tarjeta/llavero RFID del kit (13,56 MHz) | **Etiqueta del estanque** que lee el NFC del teléfono | En uso |
| Relé 1 canal | Reservado para futura electroválvula | Reservado |
| Servomotor, motor paso a paso, lector RC522, teclado, RTC, DHT, joystick, matrices, micrófono | Sin uso | — |

| No disponible | Consecuencia |
|---|---|
| Caudalímetro | **PENDIENTE.** Volumen = tiempo × caudal calibrado (estimado). GPIO 27 reservado. |
| Electroválvula | **PENDIENTE.** La bomba no corta el paso al apagarse (ver sifón abajo); relé reservado (GPIO 26). |

## Mapa de pines (ESP32 DevKit WROOM-32)

| GPIO | Conexión | Notas |
|---|---|---|
| 18 | L298N — `IN1` (bomba) | HIGH = bomba encendida. Pull-down de 1,5–10 kΩ a GND; `IN2` a GND; jumper en `ENA` (obligatorio) |
| 23 | HC-SR04 — TRIG | 3,3 V basta para disparar |
| 19 | HC-SR04 — ECHO | **Divisor obligatorio**: ECHO → 1 kΩ → GPIO19 → 2 kΩ → GND (5 V → 3,3 V) |
| 25 | Sensor resistivo — `+` | Se energiza solo al leer (reduce corrosión); alimentado a 3,3 V |
| 34 | Sensor resistivo — `S` | ADC1 (funciona con Wi-Fi); solo entrada |
| 21 / 22 | LCD I2C — SDA / SCL | Ver nota de niveles abajo |
| 26 | Relé — IN | Reservado, apagado |
| 27 | Caudalímetro | **PENDIENTE**, reservado |

No usar: GPIO 0, 2, 12, 15 (arranque), 6–11 (flash interna) ni pines ADC2 (no leen con Wi-Fi activo).
Constantes en [`firmware/noidea_esp32/config.h`](../firmware/noidea_esp32/config.h).

## Alimentación y niveles lógicos

- ESP32 por USB (o 5 V en VIN). HC-SR04 y LCD a **5 V** (pin VIN/5V del DevKit cuando va por USB).
- **El ESP32 trabaja a 3,3 V y sus GPIO no toleran 5 V.**
  - ECHO del HC-SR04: divisor de tensión (arriba). Alternativa: módulo HC-SR04P que funciona a 3,3 V.
  - LCD I2C: el driver PCF8574 trae resistencias pull-up a 5 V. Lo correcto es un conversor de niveles
    bidireccional para SDA/SCL (o retirar los pull-up del driver y usar los de 3,3 V). Muchos montajes funcionan sin
    él, pero queda fuera de especificación.
- **Bomba:** L298N alimentado con 5 V externo (batería portátil vía Arduino UNO, cables **directos** a los tornillos,
  sin pasar por la protoboard) en los tornillos `12V` **y** `5V` (puente entre ambos), sin jumper `5V-EN` (con 5 V de
  entrada el regulador de la placa no alcanza; ese jumper va en `ENA` si el módulo no lo trae), GND común con el
  ESP32 (cable del riel − superior al tornillo `GND`). Sin jumper en `ENA` la bomba no parte. Bomba en
  `OUT1` (rojo) / `OUT2` (negro). El L298N pierde ~1,5–3 V: la bomba recibe ~3 V y entrega menos caudal (se calibra).
- No usar la batería de 9 V del kit para la bomba ni el relé.

### Diagnóstico: la bomba no parte

Probado el 2026-12-13. Si el ESP32 dice `bomba=ON` y no pasa nada, la falla está en el montaje. Revisar en orden, con la
bomba sumergida:

| Síntoma | Causa probable | Prueba / arreglo |
|---|---|---|
| Luz roja del L298N apagada | No llegan 5 V al tornillo `5V` (los rieles inferiores de la protoboard del kit no conducían) | `5V` y `GND` del UNO **directo** a los tornillos del L298N |
| Luz encendida, bomba quieta | Falta jumper en `ENA` (algunos módulos vienen sin él) | Poner en `ENA` el jumper quitado de `5V-EN` |
| Igual | Tornillo `12V` vacío: la luz se alimenta por `5V`, la bomba por `12V` | Puente `5V` ↔ `12V` |
| Igual | `IN2` suelto: el L298N lo lee como HIGH y frena el motor | `IN2` a GND |
| Igual | La señal de D18 no llega a `IN1` | Llevar `IN1` al pin `3V3` del ESP32: si parte, revisar la columna de D18/`IN1` |
| Igual | Bomba o cables dañados, o ~3 V no alcanzan para arrancarla | Bomba directo a los tornillos `5V` y `GND`, unos segundos. Si no parte, cambiar la bomba |

**Estado al 2026-12-13:** con el manual completo (luz del L298N encendida, jumper en `ENA`, puente `5V`↔`12V`,
`IN2` a GND) GPIO 18 sube y baja bien, pero la mini bomba del kit no partió en ninguna prueba, ni conectada directo a
5 V: **está dañada** y se reemplaza por otra de 3–6 V. HC-SR04, sensor de agua y LCD responden en el banco de pruebas.

## Pantalla LCD (firmware 0.3.1)

| Fila | Muestra |
|---|---|
| 1 | Conexión: `WiFi OK  Nube OK`, `WiFi OK  Nube --` (sin enlace Realtime) o `WiFi --  Nube --` |
| 2 | Barra de nivel de 10 celdas y `~NN%`; `Nivel critico!` si el respaldo está seco; `Nivel: sin dato` si el HC-SR04 no responde; `Entregando agua` con la bomba encendida |

- La barra se actualiza con la telemetría (cada 10 s) y muestra el **mismo porcentaje que la app**: lo calcula la
  API con la calibración del estanque (tabla `tanks`) y lo devuelve en la respuesta a la telemetría. Es estimado (`~`).
- Si la API no respondió en 35 s (sin red), usa una estimación local con `LEVEL_EMPTY_MM` / `LEVEL_FULL_MM`
  (config.h), que deben copiar los valores de `tanks`.
- Una orden `LCD` firmada de la API tapa su fila durante `LCD_OVERRIDE_MS` (30 s); después vuelve lo automático.

## Montaje mecánico sugerido

- **Estanque:** recipiente de paredes rectas, 5–10 L. HC-SR04 en la tapa mirando hacia abajo, ≥ 3 cm sobre el nivel
  máximo (zona ciega).
- **Sensor resistivo:** pared interior, punta a ~2 cm del fondo.
- **Bomba:** en el fondo del estanque, siempre cubierta; su entrada debe quedar **bajo** la punta del sensor
  resistivo, para que el corte por nivel crítico la apague antes de que trabaje en seco. Cable y manguera salen por
  la tapa, pegados a la pared y lejos de las cápsulas del HC-SR04.
- **Sifón:** la bomba no cierra el paso. La punta de la manguera debe quedar **más alta que el nivel máximo del
  agua**; si queda más baja, el agua sigue saliendo con la bomba apagada y ninguna protección del firmware la detiene.
- **Etiqueta NFC:** pegada en el dispensador, accesible para el teléfono, lejos de metal.
- Bandeja o balde bajo la salida; agua no potable.

## Calibración (obligatoria antes de una demo)

La calibración del estanque vive en la tabla `tanks` (`capacity_l`, `empty_distance_mm`, `full_distance_mm`,
`flow_lps`, `critical_percent`). Para leer valores en banco: Monitor Serie a 115200, comando `level`.

1. **Nivel:** anotar `d` con el estanque vacío y lleno → `empty_distance_mm` / `full_distance_mm`; medir con jarro
   graduado la capacidad entre ambos → `capacity_l`. Copiar los mismos dos valores en `LEVEL_EMPTY_MM` /
   `LEVEL_FULL_MM` (config.h): los usa la barra de la LCD.
2. **Respaldo:** leer el valor en seco y sumergido; fijar `BACKUP_DRY_THRESHOLD` (config.h) entre ambos.
3. **Caudal:** con el banco de pruebas (`firmware/wokwi/sketch.ino`), `open`, 10 s, `close`, y medir lo recolectado
   (3 veces) → `flow_lps`. Repetir casi lleno y casi vacío: la altura que sube el agua y el voltaje de la batería
   cambian el caudal; esa variación es el error de la estimación y se informa. Incluye el llenado de la manguera al
   partir y el goteo al apagar.
4. **LCD:** si no muestra nada, `firmware/tools/i2c_scanner` y ajustar `LCD_ADDRESS`.
5. **Ubicación:** con la app (admin) junto al estanque: «Ubicar estanque» y escanear la etiqueta.
