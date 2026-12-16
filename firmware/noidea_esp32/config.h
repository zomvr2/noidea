// Configuración del dispensador NoIdea (ESP32 DevKit WROOM-32). Ver docs/hardware.md
#pragma once

// ---- Versión ----------------------------------------------------------------
#define FW_VERSION "0.3.1"
#define PROTO_VERSION 2  // Debe coincidir con PROTOCOL_VERSION en packages/shared

// ---- Pines (ESP32 DevKit WROOM-32) ------------------------------------------
// Evitar: GPIO 0, 2, 12, 15 (arranque), 6-11 (flash) y ADC2 (no funciona con Wi-Fi).
#define PIN_PUMP 18          // IN1 del L298N (IN2 a GND, pull-down a GND). HIGH = bomba encendida
#define PIN_US_TRIG 23       // HC-SR04 TRIG (3,3 V basta para disparar)
#define PIN_US_ECHO 19       // HC-SR04 ECHO -> DIVISOR 1k/2k (5 V -> 3,3 V). ¡Obligatorio!
#define PIN_BACKUP_POWER 25  // + del sensor resistivo (se energiza solo al leer)
#define PIN_BACKUP_SIGNAL 34 // S del sensor resistivo (ADC1, solo entrada)
#define PIN_I2C_SDA 21       // LCD I2C
#define PIN_I2C_SCL 22
#define PIN_RELAY 26         // RESERVADO: futura electroválvula. Se mantiene apagado.
#define RELAY_ACTIVE_LOW 1
#define PIN_FLOW 27          // RESERVADO: caudalímetro (PENDIENTE)

// ---- LCD 16x2 I2C -----------------------------------------------------------
#define LCD_ADDRESS 0x27  // si no muestra nada, probar 0x3F (ver tools/i2c_scanner)
#define LCD_COLS 16
#define LCD_ROWS 2
#define LCD_STATUS_MS 1000UL      // refresco de la fila 1 (estado de conexión)
#define LCD_OVERRIDE_MS 30000UL   // un texto enviado por la API (orden LCD) se muestra 30 s y vuelve el automático
#define LCD_BAR_CELLS 10          // celdas de la barra de nivel (fila 2); el resto muestra "~NN%"

// Barra de nivel en la LCD: muestra el porcentaje que la API calcula con la calibración del estanque (tabla
// tanks), el mismo de la app; llega en la respuesta a la telemetría. Si la API no respondió en
// LEVEL_CLOUD_MAX_AGE_MS, se usa una estimación local con estos dos valores (copiar los de tanks).
#define LEVEL_CLOUD_MAX_AGE_MS 35000UL
#define LEVEL_EMPTY_MM 250        // = tanks.empty_distance_mm (respaldo sin red)
#define LEVEL_FULL_MM 60          // = tanks.full_distance_mm (respaldo sin red)

// ---- Tiempos (deben coincidir con packages/shared) --------------------------
#define MAX_OPEN_MS 60000UL
#define LINK_TIMEOUT_MS 3000UL       // enlace Realtime caído -> cierre
#define COMMAND_MAX_AGE_S 30         // antigüedad máxima de una orden firmada
#define TELEMETRY_INTERVAL_MS 10000UL
#define RUN_REPORT_MS 2000UL
#define BACKUP_CHECK_MS 500UL
#define PHX_HEARTBEAT_MS 25000UL     // heartbeat del protocolo Phoenix (Supabase Realtime)

// ---- Sensor ultrasónico -----------------------------------------------------
#define US_SAMPLES 5
#define US_TIMEOUT_US 25000UL
#define US_SAMPLE_GAP_MS 30
#define US_MIN_MM 20
#define US_MAX_MM 4000

// ---- Sensor resistivo de respaldo (ADC 12 bits: 0-4095) ---------------------
// Lectura menor al umbral = punta seca = nivel crítico. Calibrar en seco y sumergido.
#define BACKUP_DRY_THRESHOLD 600
