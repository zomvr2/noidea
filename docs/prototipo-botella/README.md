# Dispensador de mesa con botella PET

> **Borrador anterior a la bomba.** Este diseño usa un servo SG90 que aprieta la manguera; el prototipo actual usa la
> mini bomba con L298N ([manual de armado](../manual-armado.html), [hardware](../hardware.md)). Sirve como referencia
> de la botella, la torre y la calibración.

[Abrir plano con vistas frontal y lateral](prototipo.svg) · medidas de la torre actualizadas más abajo (el plano antiguo dibuja una caja de 100 mm que no alcanza para el power bank).

## Ilustraciones rayos X

Dibujadas con los dispositivos de tus fotos (power bank, ESP32 DevKit, LCD 16×2 I²C, HC-SR04, servo SG90, sensor de agua). Son de referencia: medidas estimadas, nada se armó ni se probó.

| Lámina | Qué muestra |
|---|---|
| [1 · Vista frontal](rayos-x-1-general.svg) | Dónde va cada pieza: tapa con HC-SR04, sensor de agua dentro de la botella, salida y pinza del servo, torre con la pantalla al frente, ESP32, protoboard y power bank. |
| [2 · Alimentación](rayos-x-2-alimentacion.svg) | Por dónde sale cada voltio: las dos salidas del power bank, rieles de 5 V, GND común y quién usa cada riel. |
| [3 · Señales](rayos-x-3-senales.svg) | A qué pin del ESP32 va cada cable (LCD, HC-SR04 con divisor, servo, sensor de agua). |
| [4 · Sensor de agua](rayos-x-4-sensor-agua.svg) | Hasta dónde se puede mojar el sensor, qué zona va sellada y dónde se instala. |

![Vista frontal rayos X](rayos-x-1-general.svg)

Usa una botella transparente San Pietro de 500 mL como estanque visible. Un pedestal deja espacio para la salida por gravedad y una bandeja frontal recoge el agua. La caja elevada, atrás y a la derecha, muestra el LCD hacia el frente y mantiene la alimentación fuera de la trayectoria del agua.

**Usa exclusivamente agua no potable. Vacía el contenido original y rotula el cuerpo «NO POTABLE – PRUEBAS» antes del primer llenado.**

## Medidas para ajustar al material disponible

Mide la botella y las piezas con pie de metro antes de imprimir, cortar o taladrar. Son valores iniciales de diseño, incluida la geometría estimada de la botella a partir de la descripción y las fotos. Las alturas del estanque se toman desde su fondo apoyado en el pedestal.

| Parámetro | Valor inicial | Referencia para el montaje |
|---|---:|---|
| `diametro_cuerpo_mm` | ≈65 mm | Diámetro exterior en la línea de corte. Mide también el diámetro interior para evaluar los ecos laterales. |
| `altura_total_botella_mm` | ≈210 mm | Botella original con cuello. |
| `diametro_cuello_mm` | ≈25 mm | Cuello roscado exterior, solo como referencia. |
| `altura_tramo_recto_mm` | ≈110 mm | Longitud entre la curva del fondo y el comienzo del hombro. |
| `altura_corte_mm` | ≈130 mm | Desde el fondo hasta el borde recto, justo antes de que empiece el hombro. |
| `altura_caras_sensor_mm` | ≈130 mm | Sitúa las caras de los transductores a ras del borde de corte. |
| `placa_ultrasonido_mm` | ≈45 × 20 mm | Montaje horizontal y centrado. |
| `diametro_transductor_mm` / `paso_transductores_mm` | ≈16 / 26 mm | Diámetro de cada cápsula y separación entre centros. |
| `holgura_tapa_diametral_mm` | 0,6 mm | Punto de partida para el encaje de la falda sobre el diámetro exterior medido. |
| `distancia_lleno_mm` / `distancia_lleno_min_mm` | 35 / 30 mm | Desde las caras del sensor hasta la superficie, incluso al terminar la recarga. |
| `altura_salida_mm` | ≈25 mm | Centro del pasamuros, en pared lisa y por encima de la curva del fondo. |
| `altura_minima_operativa_mm` | ≈30 mm | Marca de calibración inicial. Ajústala a la zona recta, por encima de la boca de entrada y donde el respaldo aún lea húmedo. |
| `altura_punta_resistivo_mm` | ≈20 mm | Punta hacia abajo, pegada a la pared interior. |
| `diametro_interior_manguera_mm` / `diametro_exterior_manguera_mm` | 4 / 6 mm | Silicona flexible. Escoge la espiga según el diámetro interior real. |
| `ancho_base_mm` / `fondo_base_mm` | 340 / 220 mm | Base de mesa, con patas antideslizantes. Ancho para botella + torre de 190 mm. |
| `altura_pedestal_mm` | 65 mm | Desde la base hasta el apoyo de la botella. |
| `caja_ancho_mm` / `caja_alto_mm` / `caja_fondo_mm` | 190 / 205 / 90 mm | Torre que aloja el power bank (≈147 × 72 × 15 mm, acostado abajo con los puertos a la izquierda), el ESP32 (≈51 × 28 mm), una protoboard media (≈82 × 55 mm; la de la foto es completa y no cabe) y el LCD (≈80 × 36 mm) en la ventana frontal. |
| `elevacion_caja_mm` | ≈3 mm | Patas bajo la torre. La torre queda atrás, lejos del goteo, y las partes que no deben mojarse van en la mitad alta. |

## Por qué cortar bajo el hombro

Los transductores abarcan unos 42 mm de extremo a extremo y el cuello exterior mide unos 25 mm. Además, el hombro curvo interceptaría parte del haz. Corta donde la pared aún tenga el diámetro completo y usa una tapa-anillo removible, con dos pasos para las cápsulas y la placa por encima, del lado seco. Orienta ambas caras verticalmente hacia el agua, a la misma altura y sin rebordes que tapen su frente. La holgura nominal al máximo es de 35 mm frente a una distancia mínima del módulo de 20 mm. La proximidad de la pared, el sensor resistivo y la condensación aún pueden producir ecos erróneos. [Ficha del HC-SR04 de ElecFreaks](https://cdn.sparkfun.com/datasheets/Sensors/Proximity/HCSR04.pdf)

Delimita la lectura útil entre dos marcas dentro del tramo recto, donde un cambio de altura corresponde aproximadamente a un cambio proporcional de volumen. Con las cotas iniciales, la marca superior queda a unos 95 mm del fondo. El espacio de aire superior y el agua residual bajo el mínimo reducen la capacidad útil.

## Materiales

| Disponibles | Por conseguir o confirmar |
|---|---|
| Botella PET, ESP32 DevKit WROOM-32, protoboard y cables | Base de madera sellada, acrílico o impresión 3D. Pedestal, cuna con correa, fijaciones y patas antideslizantes. |
| HC-SR04 y sensor resistivo | Tapa-anillo impresa a medida, protector para la placa del ultrasónico, perfil para el borde cortado, guía interior para el resistivo y pasacables. |
| Servo azul SG90 con brazo y LCD 16×2 I²C | Silicona flexible de 4 × 6 mm, pasamuros con espiga, junta flexible y contratuerca. Epoxi compatible con PET si hace falta reforzar el sellado. |
| Power bank de 10 000 mAh con salida de 5 V | Soporte rígido, leva excéntrica de cara redondeada, apoyo fijo y guías para la pinza. Bandeja extraíble, caja con placa frontal, separadores y prensacables. |
| — | Resistencias de 1 kΩ y 2 kΩ, conversor I²C bidireccional, condensador de 470 µF y alimentación regulada externa de 5 V ≥1 A para el servo. Puede servir el power bank si sostiene esa alimentación durante la prueba. |

Retira el Arduino Uno y su cable USB del circuito de la foto. El ESP32 controla el montaje.

## Armar y comprobar el montaje

1. Vacía y rotula la botella. Marca una circunferencia al inicio del hombro, corta sin aplastar el PET y elimina las rebabas. Protege el borde y presenta la tapa en seco. Fija la botella con una cuna baja y una correa desmontable sobre el pedestal.
2. Selecciona una zona lisa cerca de la base. Taladra al diámetro que indique el pasamuros elegido y retira las rebabas. Monta la espiga hacia afuera, con la junta asentada por dentro y la contratuerca ajustada sin deformar el PET. Acopla la manguera y sujétala a la estructura para que los tirones no lleguen al pasamuros. Comprueba el sellado con agua no potable y la electrónica desconectada.
3. Monta el SG90 en un soporte rígido delante del pedestal, bajo una cubierta antisalpicaduras. Lleva la manguera en descenso desde la espiga a través de la pinza, entre un apoyo fijo y una leva redondeada fijada al brazo del servo. Centra y guía la silicona a ambos lados de la pinza. Indexa el brazo a **0° cerrada**, con la leva aplanando el tubo sin forzar el servo, y comprueba que a **≈90° abierta** la leva se retira y el tubo recupera su sección. Ajusta la posición del apoyo y valida que quede sin goteo en cerrado. Sujeta la boquilla sobre la bandeja sin sumergirla en el agua recogida.
4. Instala el HC-SR04 en la tapa. Prevé un pequeño respiradero lateral protegido de salpicaduras, fuera del haz. Retira la tapa para llenar hasta la marca máxima y vuelve a montarla antes de medir. Sujeta el sensor resistivo por el borde de su placa contra la pared interior, con la punta a unos 20 mm del fondo. Sella con epoxi o termofusible la parte alta del sensor (pines, soldaduras y componentes): a nivel máximo el agua la cubre, porque las pistas terminan a ≈60 mm del fondo y la electrónica ocupa de ≈60 a ≈82 mm. Deja expuestas las pistas de cobre. Ver [lámina 4](rayos-x-4-sensor-agua.svg). Fija el cable contra la pared y al pasacables de la tapa, para que sus movimientos no cambien la posición de la punta.
5. Atornilla la torre atrás y a la derecha, fuera de la proyección de la bandeja y del paso del tubo. Monta el LCD hacia el frente. Eleva el ESP32 y la protoboard sobre separadores y sujeta el power bank en el compartimiento seco. Lleva los cables por el costado trasero y haz un bucle de goteo por debajo de cada entrada a la caja, con el punto bajo fuera de ella. Fija el cable con un prensacables. Mantén libre el acceso a la tapa, la pinza y la bandeja.
6. Cablea con el equipo apagado. Verifica voltajes y recorrido del servo en seco. Con la bandeja puesta, prueba aperturas cortas, cierre con el nivel alto y comportamiento al interrumpir alimentación. Comprueba el cierre por tiempo, `STOP`, pérdida de enlace y respaldo seco según el proyecto. Si al perder alimentación la pinza queda abierta, cierra la manguera manualmente y vacía el estanque antes de dejarlo sin supervisión.

## Cableado y alimentación

| Elemento | Conexión |
|---|---|
| Servo SG90 | Señal GPIO18. Alimentación externa de 5 V ≥1 A, con GND común con el ESP32 y condensador de 470 µF cerca del servo. Nunca desde 3V3. |
| HC-SR04 | VCC a 5 V, TRIG a GPIO23. ECHO → 1 kΩ → nodo GPIO19 → 2 kΩ → GND. |
| Resistivo | `+` a GPIO25 a 3,3 V, `S` a GPIO34 y GND común. El firmware lo energiza al leer. |
| LCD I²C | VCC a 5 V. SDA a GPIO21 y SCL a GPIO22 a través de un conversor bidireccional, con lado de 3,3 V hacia el ESP32 y lado de 5 V hacia el LCD. |
| ESP32 | Alimentación por USB. Une las masas de las ramas y lleva los 5 V del servo directamente desde la fuente. |

El power bank puede cortar la salida si el consumo en reposo cae por debajo de su umbral. Verifica que mantenga los 5 V tras un período de inactividad y durante los movimientos del servo. Si se apaga, usa su modo de baja corriente si dispone de él y verifica cuánto dura. Para una demo larga, usa una fuente regulada de 5 V con salida continua y margen para la carga total. [Cableado de referencia del proyecto](../hardware.md)

## Recalibrar antes de la demo

El perfil de 5–10 L de hardware cambia por la geometría del PET, la reserva bajo la toma, la altura del agua sobre ella y la resistencia de la manguera. Calibra con la botella, la boquilla y la pinza en sus posiciones definitivas. Usa el comando `level` en el monitor serie a 115200.

| Campo de `tanks` | Cómo obtener el valor de este montaje |
|---|---|
| `empty_distance_mm` | Distancia desde las caras al agua en la marca mínima operativa, que representa el cero útil. Con las cotas iniciales serían unos 100 mm, sujetos a lectura. |
| `full_distance_mm` | Distancia a la superficie en la marca máxima. Mide con la tapa puesta y confirma que quede a 30 mm o más. |
| `capacity_l` | Litros añadidos con un jarro graduado desde la marca mínima hasta la máxima. Los 500 mL corresponden a la botella original. |
| `flow_lps` | Litros recogidos divididos por segundos de apertura. Haz tres aperturas cronometradas a media altura y repite cerca de ambas marcas para estimar la variación por gravedad. Elige intervalos que mantengan el agua sobre el mínimo y permitan leer el volumen del jarro. |

Compara el ultrasonido contra niveles intermedios conocidos. Si hay saltos, ecos fijos o lecturas erráticas, comprueba que la placa quede horizontal, despeja el haz y acota el tramo calibrado si es necesario. Comprueba el respaldo tanto en seco como mojado en torno a la marca inferior y registra la dispersión del caudal entre niveles.

El volumen entregado se calcula como tiempo de apertura × caudal calibrado (`measurementMethod: "estimated_time"`) y se muestra **«≈ X L (estimado)»**. El nivel también se muestra con **«≈»**. En pantalla, usa como máximo un decimal en litros. La diferencia de nivel puede servir como verificación cruzada (`level_delta_l`). Los valores de calibración se medirán al armar el prototipo. Este diseño documenta el procedimiento y conserva la configuración del proyecto.

## Estado del diseño

Se revisaron las fotos de referencia. Las ilustraciones rayos X y el ajuste de la torre se añadieron después; el plano `prototipo.svg` aún muestra la torre antigua. Quedan pendientes el armado físico y las comprobaciones de ajuste, estanqueidad, ecos, caudal, cierre y autonomía. El plano sirve de referencia de montaje, muestra la pinza abierta e ilustra una lectura de LCD de ejemplo. Sus cotas son preliminares. Los modelos imprimibles y STL quedan fuera de esta entrega.
