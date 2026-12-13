# Circuito en Wokwi

| Archivo | Qué es |
|---|---|
| `diagram.json` | Circuito completo para Wokwi (ESP32 DevKit V1 de 30 pines, mismos pines que `noidea_esp32/config.h`) |
| `sketch.ino` | **Banco de pruebas** del cableado: no es el firmware del dispensador (sin Wi-Fi ni Supabase) |
| `libraries.txt` | Librerías que Wokwi debe instalar para `sketch.ino` |

Tabla de conexiones, verificación de tensiones/corrientes y montaje en protoboard:
[../../docs/circuito.md](../../docs/circuito.md).

## Abrir en Wokwi (web)

1. Ir a <https://wokwi.com/projects/new/esp32>.
2. Pestaña `diagram.json`: reemplazar todo el contenido por el de este `diagram.json`.
3. Pestaña `sketch.ino`: reemplazar por el de este `sketch.ino`.
4. `Library Manager` → `+` → agregar **LiquidCrystal I2C**.
5. ▶ Iniciar. En el Monitor Serie escribir `open`, `close`, `level` o `relay-test`.
   Hacer clic en el HC-SR04 para cambiar la distancia y girar el potenciómetro para simular seco/mojado.

## Convenciones del diagrama

- Muestra el **montaje actual con el kit** (ver `docs/circuito.md` §0): HC-SR04 a 5 V con divisor de
  3 × 1,5 kΩ en el ECHO, bomba representada por un LED azul en GPIO 18 (Wokwi no tiene L298N) y batería portátil a través del Arduino UNO y sin condensador ni conversor I2C.
- Rojo = 5 V del USB (riel superior) · negro = GND. En el montaje real, el UNO va directo a los tornillos del
  L298N (sin riel inferior) y el jumper de `5V-EN` pasa a `ENA`: ver el [manual de armado](../../docs/manual-armado.html).
- El **potenciómetro** representa el sensor de nivel resistivo (Wokwi no tiene esa pieza).
- La fuente externa, el condensador de 470 µF, el conversor de niveles I2C y el caudalímetro no existen en Wokwi:
  van como etiquetas o se omiten. Sus conexiones reales están en `docs/circuito.md`.

## Usar el banco de pruebas con el ESP32 real

Arduino IDE exige que el `.ino` se llame como su carpeta: copiar `sketch.ino` a una carpeta
`prueba_hardware/prueba_hardware.ino` y subirlo como cualquier sketch. Después volver a cargar
`noidea_esp32`.
