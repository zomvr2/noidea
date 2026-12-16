// NoIdea — dispensador con ESP32 DevKit (WROOM-32)
//
// Núcleo 1 (loop): sensores, bomba (mini bomba sumergible vía L298N), LCD y TODAS las protecciones de seguridad.
// Núcleo 0 (net.ino): Wi-Fi, NTP, Supabase Realtime (órdenes) y HTTPS a la API (telemetría/eventos).
// Las tareas se comunican solo por colas de FreeRTOS: una petición HTTPS lenta nunca retrasa un cierre.
//
// El ESP32 NO conoce familias ni saldos: ejecuta órdenes firmadas (HMAC) y mide.
// Apaga la bomba («cierra la válvula» en el protocolo) ante: tiempo cumplido, STOP, enlace caído 3 s, respaldo seco o tope de 60 s.
//
// Librerías (Gestor de librerías del IDE): LiquidCrystal I2C (Frank de Brabander),
// WebSockets (Markus Sattler), ArduinoJson 7. Placa: "ESP32 Dev Module" (core esp32 3.x).

// ArduinoJson y WebSockets se usan en net.ino, pero van aquí: el IDE genera los prototipos de net.ino
// a continuación de estos #include, y sin ellos JsonObjectConst / WStype_t no están declarados.
#include <ArduinoJson.h>
#include <WebSocketsClient.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>
#include <WiFi.h>
#include <Wire.h>
#include "config.h"
#include "secrets.h"

// ---- Mensajes entre tareas ---------------------------------------------------
enum CmdType : uint8_t { CMD_OPEN, CMD_STOP, CMD_LCD, CMD_LEVEL };
struct Command {           // net -> loop (OPEN/STOP/LCD: ya verificada la firma; LEVEL: respuesta de la API, solo LCD)
  CmdType type;
  uint32_t id;
  uint32_t ms;
  uint8_t row;
  char text[LCD_COLS + 1];
};
struct Outgoing {          // loop -> net (se firma y se envía por HTTPS)
  char path[12];           // "telemetry" o "events"
  char body[200];
};

QueueHandle_t cmdQueue;
QueueHandle_t outQueue;
volatile bool linkUp = false;          // Realtime unido al canal (lo escribe net)
volatile uint32_t lastLinkUpMs = 0;

LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
Preferences prefs;

// ---- Estado de la válvula (solo núcleo 1) -----------------------------------
bool valveOpen = false;
uint32_t activeId = 0;
uint32_t lastOpenId = 0;     // anti-repetición, persistido en NVS
unsigned long openStartMs = 0, openTargetMs = 0, lastRunMs = 0, lastBackupMs = 0;
unsigned long lastTelemetryMs = 0;
char lcdRows[LCD_ROWS][LCD_COLS + 1] = {"NoIdea " FW_VERSION, "Midiendo nivel"};
bool lcdOverride[LCD_ROWS] = {false, false};   // fila con texto enviado por la API (orden LCD)
unsigned long lcdOverrideMs[LCD_ROWS] = {0, 0};

static_assert(LEVEL_EMPTY_MM > LEVEL_FULL_MM, "LEVEL_EMPTY_MM debe ser mayor que LEVEL_FULL_MM");
static_assert(LCD_BAR_CELLS + 6 <= LCD_COLS, "la barra y el porcentaje no caben en la fila");

// ---- Utilidades --------------------------------------------------------------
void lcdShowRow(uint8_t row, const char *text) {
  lcd.setCursor(0, row);
  uint8_t i = 0;
  for (; i < LCD_COLS && text[i]; i++) lcd.write((uint8_t)text[i]);
  for (; i < LCD_COLS; i++) lcd.print(' ');
}

void lcdRestore() {
  for (uint8_t r = 0; r < LCD_ROWS; r++) lcdShowRow(r, lcdRows[r]);
}

// ---- LCD automática: fila 1 = conexión, fila 2 = barra de nivel ------------------
// Caracteres propios de la LCD: 1..5 = celda con 1..5 columnas llenas; 6 = celda vacía (solo la línea de base).
#define BAR_EMPTY_CHAR 6
void lcdCreateBarChars() {
  uint8_t glyph[8];
  for (uint8_t n = 1; n <= 5; n++) {
    uint8_t mask = (0x1F << (5 - n)) & 0x1F;  // columnas encendidas desde la izquierda
    for (uint8_t r = 0; r < 7; r++) glyph[r] = mask;
    glyph[7] = 0x1F;
    lcd.createChar(n, glyph);
  }
  for (uint8_t r = 0; r < 7; r++) glyph[r] = 0;
  glyph[7] = 0x1F;
  lcd.createChar(BAR_EMPTY_CHAR, glyph);
}

// Escribe una fila automática. No pisa un texto de la API vigente ni el "Entregando agua" de la fila 2.
void lcdSetAuto(uint8_t row, const char *text) {
  if (lcdOverride[row]) {
    if (millis() - lcdOverrideMs[row] < LCD_OVERRIDE_MS) return;
    lcdOverride[row] = false;
  }
  if (strcmp(lcdRows[row], text) == 0) return;  // sin cambios: no redibujar (evita parpadeo)
  strlcpy(lcdRows[row], text, sizeof(lcdRows[row]));
  if (!(valveOpen && row == 1)) lcdShowRow(row, lcdRows[row]);
}

void lcdUpdateStatus() {
  bool wifi = WiFi.status() == WL_CONNECTED;
  lcdSetAuto(0, !wifi ? "WiFi --  Nube --" : linkUp ? "WiFi OK  Nube OK" : "WiFi OK  Nube --");
}

// Porcentaje APROXIMADO de llenado (solo para la barra). -1 = sin lectura del HC-SR04.
// Respaldo local, usado solo si la API no respondió hace poco.
int levelPercent(uint16_t d) {
  if (d == 0) return -1;
  long pct = ((long)LEVEL_EMPTY_MM - d) * 100L / (LEVEL_EMPTY_MM - LEVEL_FULL_MM);
  return (int)constrain(pct, 0L, 100L);
}

// Último nivel calculado por la API (respuesta a la telemetría): el MISMO porcentaje que muestra la app.
int cloudPercent = -1;            // -1 = la API no trae porcentaje
unsigned long cloudPercentMs = 0;
bool cloudPercentValid = false;
uint16_t lastDistanceMm = 0;
bool lastBackupLow = false;

void lcdUpdateLevel(uint16_t d, bool backupLow) {
  char row[LCD_COLS + 1];
  lastDistanceMm = d;
  lastBackupLow = backupLow;
  bool cloudFresh = cloudPercentValid && millis() - cloudPercentMs < LEVEL_CLOUD_MAX_AGE_MS;
  int pct = cloudFresh ? cloudPercent : levelPercent(d);
  if (backupLow) {
    strlcpy(row, "Nivel critico!", sizeof(row));
  } else if (pct < 0) {
    strlcpy(row, "Nivel: sin dato", sizeof(row));
  } else {
    uint8_t cols = (pct * LCD_BAR_CELLS * 5 + 50) / 100;  // columnas de 5 px encendidas
    uint8_t i = 0;
    for (uint8_t c = 0; c < LCD_BAR_CELLS; c++) {
      uint8_t n = cols >= 5 ? 5 : cols;
      cols -= n;
      row[i++] = n ? (char)n : (char)BAR_EMPTY_CHAR;
    }
    snprintf(row + i, sizeof(row) - i, " ~%3d%%", pct);
  }
  lcdSetAuto(1, row);
}

void enqueue(const char *path, const char *body, TickType_t wait) {
  Outgoing o;
  strlcpy(o.path, path, sizeof(o.path));
  strlcpy(o.body, body, sizeof(o.body));
  if (xQueueSend(outQueue, &o, wait) != pdTRUE) Serial.printf("[out] cola llena, se descarta %s\n", path);
}

void sendEvent(const char *json, bool important) {
  enqueue("events", json, important ? pdMS_TO_TICKS(500) : 0);
}

bool linkLost() {
  return !linkUp && millis() - lastLinkUpMs > LINK_TIMEOUT_MS;
}

// ---- Válvula (la bomba: encendida = abierta) ----------------------------------
// La bomba no corta el paso al apagarse: la salida de la manguera debe quedar sobre el nivel del agua (sifón).
void openValve(uint32_t id, uint32_t ms) {
  digitalWrite(PIN_PUMP, HIGH);
  valveOpen = true;
  activeId = id;
  openStartMs = lastRunMs = lastBackupMs = millis();
  openTargetMs = ms;
  lastOpenId = id;
  prefs.putUInt("lastOpen", id);
  lcdShowRow(1, "Entregando agua");
}

void closeValve(const char *reason) {
  digitalWrite(PIN_PUMP, LOW);
  if (!valveOpen) return;
  unsigned long openMs = millis() - openStartMs;  // tiempo real abierto
  valveOpen = false;
  char json[120];
  snprintf(json, sizeof(json), "{\"type\":\"DONE\",\"id\":%lu,\"openMs\":%lu,\"reason\":\"%s\"}",
           (unsigned long)activeId, openMs, reason);
  sendEvent(json, true);
  Serial.printf("[valve] cierre id=%lu ms=%lu r=%s\n", (unsigned long)activeId, openMs, reason);
  activeId = 0;
  lcdRestore();
  lastTelemetryMs = millis() - TELEMETRY_INTERVAL_MS + 4000;  // nivel ~4 s después (verificación cruzada)
}

void nak(const char *cmd, uint32_t id, const char *reason) {
  char json[100];
  snprintf(json, sizeof(json), "{\"type\":\"NAK\",\"cmd\":\"%s\",\"id\":%lu,\"reason\":\"%s\"}", cmd,
           (unsigned long)id, reason);
  sendEvent(json, true);
}

void ack(const char *cmd, uint32_t id) {
  char json[80];
  snprintf(json, sizeof(json), "{\"type\":\"ACK\",\"cmd\":\"%s\",\"id\":%lu}", cmd, (unsigned long)id);
  sendEvent(json, true);
}

void handleCommand(const Command &c) {
  switch (c.type) {
    case CMD_OPEN:
      if (c.id <= lastOpenId) return;  // repetición: se ignora en silencio
      if (c.ms == 0) return nak("OPEN", c.id, "BAD_ARGS");
      if (c.ms > MAX_OPEN_MS) return nak("OPEN", c.id, "MAX_MS");
      if (valveOpen) return nak("OPEN", c.id, "BUSY");
      if (readBackupLow()) return nak("OPEN", c.id, "LOW_LEVEL");
      ack("OPEN", c.id);
      openValve(c.id, c.ms);
      break;
    case CMD_STOP:
      if (!valveOpen || c.id != activeId) return nak("STOP", c.id, "NOT_ACTIVE");
      ack("STOP", c.id);
      closeValve("STOP");
      break;
    case CMD_LCD:
      strlcpy(lcdRows[c.row], c.text, sizeof(lcdRows[c.row]));
      lcdOverride[c.row] = true;  // tapa la fila automática por LCD_OVERRIDE_MS
      lcdOverrideMs[c.row] = millis();
      if (!(valveOpen && c.row == 1)) lcdShowRow(c.row, lcdRows[c.row]);
      break;
    case CMD_LEVEL:
      cloudPercentValid = true;
      cloudPercentMs = millis();
      cloudPercent = c.row ? (int)constrain((long)(c.ms + 5) / 10, 0L, 100L) : -1;
      lcdUpdateLevel(lastDistanceMm, lastBackupLow);
      break;
  }
}

void updateValve() {
  if (!valveOpen) return;
  unsigned long now = millis();
  unsigned long elapsed = now - openStartMs;

  if (elapsed >= openTargetMs) return closeValve("TARGET");
  if (elapsed >= MAX_OPEN_MS) return closeValve("MAX_MS");
  if (linkLost()) return closeValve("LINK_LOST");
  if (now - lastBackupMs >= BACKUP_CHECK_MS) {
    lastBackupMs = now;
    if (readBackupLow()) return closeValve("LOW_LEVEL");
  }
  if (now - lastRunMs >= RUN_REPORT_MS) {
    lastRunMs = now;
    char json[80];
    snprintf(json, sizeof(json), "{\"type\":\"RUN\",\"id\":%lu,\"elapsedMs\":%lu}", (unsigned long)activeId, elapsed);
    sendEvent(json, false);
  }
}

void sendTelemetry() {
  uint16_t d = readDistanceMm();
  int raw = readBackupRaw();
  lcdUpdateLevel(d, raw < BACKUP_DRY_THRESHOLD);  // misma lectura: sin medir dos veces
  char json[200];
  if (d == 0) {
    snprintf(json, sizeof(json),
             "{\"fw\":\"" FW_VERSION "\",\"proto\":%d,\"distanceMm\":null,\"error\":\"NO_ECHO\","
             "\"backupRaw\":%d,\"backupLow\":%s,\"rssi\":%d}",
             PROTO_VERSION, raw, raw < BACKUP_DRY_THRESHOLD ? "true" : "false", WiFi.RSSI());
  } else {
    snprintf(json, sizeof(json),
             "{\"fw\":\"" FW_VERSION "\",\"proto\":%d,\"distanceMm\":%u,\"error\":null,"
             "\"backupRaw\":%d,\"backupLow\":%s,\"rssi\":%d}",
             PROTO_VERSION, d, raw, raw < BACKUP_DRY_THRESHOLD ? "true" : "false", WiFi.RSSI());
  }
  enqueue("telemetry", json, 0);
}

// Comandos por el Monitor Serie (115200) para pruebas en banco.
void handleSerial() {
  static char buf[32];
  static uint8_t len = 0;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\r') continue;
    if (ch != '\n') {
      if (len < sizeof(buf) - 1) buf[len++] = ch;
      continue;
    }
    buf[len] = '\0';
    len = 0;
    if (strcmp(buf, "level") == 0) {
      uint16_t d = readDistanceMm();
      Serial.printf("d=%u mm, nube=%d%% (hace %lu s), local=%d%%, respaldo=%d (umbral %d)\n", d,
                    cloudPercentValid ? cloudPercent : -1,
                    cloudPercentValid ? (millis() - cloudPercentMs) / 1000 : 0, levelPercent(d), readBackupRaw(),
                    BACKUP_DRY_THRESHOLD);
    } else if (strcmp(buf, "reset-id") == 0) {
      // Usar solo tras reiniciar la base de datos (los id de retiro vuelven a empezar).
      lastOpenId = 0;
      prefs.putUInt("lastOpen", 0);
      Serial.println("lastOpenId = 0");
    } else if (strcmp(buf, "status") == 0) {
      Serial.printf("wifi=%d link=%d valve=%d lastOpenId=%lu\n", WiFi.status() == WL_CONNECTED, linkUp, valveOpen,
                    (unsigned long)lastOpenId);
    } else if (buf[0]) {
      Serial.println("Comandos: level | status | reset-id");
    }
  }
}

// ---- Arduino -----------------------------------------------------------------
void setup() {
  // Primero lo seguro: relé y bomba apagados.
  digitalWrite(PIN_PUMP, LOW);
  pinMode(PIN_PUMP, OUTPUT);
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, RELAY_ACTIVE_LOW ? HIGH : LOW);

  Serial.begin(115200);
  setupSensors();
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  lcd.init();
  lcd.backlight();
  lcdCreateBarChars();
  lcdRestore();

  prefs.begin("noidea", false);
  lastOpenId = prefs.getUInt("lastOpen", 0);

  cmdQueue = xQueueCreate(4, sizeof(Command));
  outQueue = xQueueCreate(8, sizeof(Outgoing));
  startNetTasks();  // net.ino
  Serial.printf("NoIdea ESP32 fw %s proto %d\n", FW_VERSION, PROTO_VERSION);
}

void loop() {
  Command c;
  while (xQueueReceive(cmdQueue, &c, 0) == pdTRUE) handleCommand(c);
  updateValve();
  handleSerial();

  // Fila 1: estado de Wi-Fi y del enlace con la nube. La fila 2 (barra de nivel) se actualiza con la telemetría.
  static unsigned long lastStatusMs = 0;
  if (millis() - lastStatusMs >= LCD_STATUS_MS) {
    lastStatusMs = millis();
    lcdUpdateStatus();
  }

  if (millis() - lastTelemetryMs >= TELEMETRY_INTERVAL_MS) {
    lastTelemetryMs = millis();
    sendTelemetry();  // ~200 ms bloqueante por el HC-SR04; aceptable (resolución de cierre)
  }
  delay(5);
}
