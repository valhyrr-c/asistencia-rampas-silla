# Contexto del proyecto para Claude Code

Documento de traspaso. Su objetivo es que Claude Code tenga todo el contexto para crear y mantener el repositorio de GitHub del proyecto. Lo redactó Claude (Cowork) al cierre de una larga sesión de trabajo con el autor del proyecto. Todo lo que no está verificado está marcado como tal. No lo conviertas en un hecho al documentarlo.

Idioma del proyecto: español (Chile). Tono directo, sin adornos. El autor es estudiante de ingeniería biomédica y el proyecto es universitario, con plazo muy corto.

## 1. Qué es el proyecto

Sistema de asistencia de propulsión para una silla de ruedas manual. Un acelerómetro ADXL335 detecta la pendiente del terreno y un Arduino Uno hace que un motor asista automáticamente al cuidador que empuja la silla. El único control manual previsto es una parada de emergencia. Es el "prototipo 1": un montaje de banco con la rueda en el aire, alimentado por una fuente de laboratorio de 12 V (la idea original era una batería de moto).

Alcance honesto del prototipo actual: es una demostración en banco. Con el motor actual no alcanza para empujar una silla con una persona (ver sección 7).

## 2. Estado actual (resumen)

- El Arduino Uno (clon) sube programas correctamente. El problema de subida era que el IDE usaba el puerto COM equivocado (el IDE listaba COM4 como "Arduino Uno" y COM5 como "Unknown"; la placa estaba en el otro puerto). Además, los intentos colgados de avrdude dejaban el puerto bloqueado ("Acceso denegado") hasta cerrarlos desde el Administrador de tareas.
- El montaje actual: Arduino Uno clon, driver A4988, motor paso a paso Wantai 57BYGH420-2, fuente de laboratorio de 12 V con límite de corriente en 1 A, acelerómetro ADXL335 en 3,3 V.
- **Último síntoma reportado: el motor no se mueve.** Está sin diagnosticar. Hipótesis y lista de comprobación en la sección 9.
- Los sketches de prueba (secciones 6) solo se revisaron por sintaxis con un compilador de ordenador y stubs de Arduino. No se han compilado con el core de Arduino ni probado en el hardware desde esta sesión, salvo la subida del sketch al Arduino que el autor logró.
- Aún no existe el sketch que une el acelerómetro con el motor. Es el siguiente entregable de software.
- No hay fusible, interruptor general, relé ni pulsador de parada en el montaje actual, por decisión expresa del autor para la primera etapa. La protección es el límite de corriente de la fuente.

## 3. Historia y decisiones (por qué el diseño es el actual)

El proyecto cambió de arquitectura varias veces. Las partes antiguas se conservan en `docs/legacy/` y `firmware/legacy_hoverboard_MM32/` por si sirven como referencia.

| Etapa | Qué se intentó | Por qué se abandonó |
|---|---|---|
| 1 | Ruedas de hoverboard con sus placas originales (una por rueda, chip MM32SPIN05PF), controladas por UART desde el Arduino con el firmware Hoverboard-Firmware-Hack-Gen2.X-MM32 | Placas con el chip bloqueado. No se encontraron los pads SWD de la placa y no había programador ST-Link, así que no se pudo grabar el firmware |
| 2 | Otro driver trifásico: controladores comerciales (VESC/FSESC) o uno casero con 3 × IR2104 + 6 MOSFET | El autor no consiguió un controlador. El casero se diseñó y se documentó, pero no se construyó |
| 3 | Motor DC de un taladro con engranajes cónicos | No se definió el tipo de motor del taladro (los modelos Bosch consultados son brushless o no se pudo confirmar) |
| 4 (actual) | Motor paso a paso 57BYGH420-2 con driver A4988 | Sigue vigente. Limitación de torque, ver sección 7 |

Descartados por razones concretas:
- Driver paso a paso 3DM683: según la información recopilada en la sesión, necesita 20 a 60 V; con una fuente de 12 V no arranca.
- Motor de microondas "MDS-4A" (síncrono de plato giratorio): según fichas de venta (no hoja del fabricante) es de 4 W, entre 4 y 12 rpm y funciona con 100 a 127 V o 220 a 240 V de red. Velocidad, control y seguridad inadecuados.
- Relés para conmutar el motor: demasiado lentos (el motor BLDC del hoverboard necesitaba unas 285 conmutaciones por segundo). Un relé solo vale como corte de emergencia.
- Conectar el motor directo a pines del Arduino: imposible (un pin da del orden de 20 mA, el máximo absoluto es 40 mA según el datasheet del ATmega328P, citado de memoria y no abierto en la sesión; el motor pide 2 A).

## 4. Hardware actual

| Elemento | Dato | Fuente |
|---|---|---|
| Motor | Wantai 57BYGH420-2, NEMA 23, 2 fases, 1,8° por paso (200 pasos por vuelta) | Datasheet (lectura de texto del PDF) |
| Corriente nominal | 2,0 A por fase | Datasheet |
| Resistencia | 1,6 Ω ± 10 % por fase | Datasheet |
| Inductancia | 5,5 mH ± 20 % por fase | Datasheet |
| Torque de retención | ≥ 120 N·cm (1,2 N·m), con el motor parado | Datasheet |
| Torque de detención | ≤ 3,5 N·cm | Datasheet |
| Inercia del rotor | 280 g·cm² | Datasheet (la etiqueta dice "rotor torque" pero el texto chino indica inercia) |
| Cables | AWG22; negro, verde, rojo, azul. Los signos + y − no se conservaron en la extracción del PDF | Datasheet |
| Driver | A4988 (módulo tipo Pololu) | |
| Arduino | Uno clon, reconocido como Arduino Uno por el IDE | |
| Acelerómetro | ADXL335 | |
| Fuente | De laboratorio, 12 V, límite de corriente en 1 A | |
| Condensador | 100 µF en VMOT-GND (Pololu pide al menos 47 µF) | Pololu |

Faltan del datasheet (no pudieron leerse): curva de torque contra velocidad, largo del cuerpo, diámetro y largo del eje, peso. Recomendación al autor: pedir la curva al vendedor, porque define si la velocidad objetivo es alcanzable.

Datos del A4988 (página de Pololu, https://www.pololu.com/product/1182):
- VMOT 8 a 35 V; VDD 3 a 5,5 V.
- Unos 1 A por fase sin disipador ni aire forzado, 2 A por fase con refrigeración adicional.
- Límite de corriente: VREF = 8 × I × Rs. Rs vale 0,068 Ω en módulos de 2017 en adelante y 0,050 Ω en los anteriores. Los clones pueden traer 0,100 Ω (R100). Hay que leer el valor impreso.
- Micropasos: MS1, MS2 y MS3 en bajo = paso completo; MS1 en alto = medio paso; MS2 en alto = 1/4; MS1 y MS2 en alto = 1/8; los tres en alto = 1/16. Con los MS sin conectar queda en paso completo.
- RESET queda flotando: hay que unirlo a SLEEP con un cable para habilitar el módulo.
- STEP y DIR no deben quedar flotando.
- El diagrama de Pololu dibuja ENABLE con una raya encima (activo en bajo) y lo deja sin conectar (driver habilitado).
- Advertencia de Pololu: conectar o desconectar el motor con el driver energizado puede destruirlo.

## 5. Cableado actual (conexión mínima)

Esquema en `docs/esquema-conexion-simple-a4988.png` y `docs/conexion-simple-a4988.html`.

| Desde | Hasta |
|---|---|
| Arduino D9 | A4988 STEP |
| Arduino D8 | A4988 DIR |
| Arduino 5V | A4988 VDD |
| Arduino GND | A4988 GND (fila de VDD) |
| A4988 RESET | A4988 SLEEP (cable externo) |
| Fuente + | A4988 VMOT, con C1 de 100 µF a GND (franja a GND) |
| Fuente − | A4988 GND (fila de VMOT) |
| A4988 1A y 1B | una bobina (cables negro y verde, por confirmar) |
| A4988 2A y 2B | la otra bobina (cables rojo y azul, por confirmar) |
| ADXL335 VCC | Arduino 3V3 |
| ADXL335 GND | Arduino GND |
| ADXL335 X | Arduino A0 |
| Sin conectar | ENABLE, MS1, MS2, MS3 del A4988; Y, Z y ST del ADXL335; AREF |

Notas:
- Los dos pines GND del A4988 están unidos dentro del módulo (así lo dibuja el diagrama de Pololu), por eso el GND del Arduino y el de la fuente del motor quedan comunes.
- AREF no se conecta. Si se une a 3,3 V sin usar `analogReference(EXTERNAL)` en el sketch, se puede dañar el Arduino. Con el ADXL335 a 3,3 V y la referencia por defecto de 5 V, la lectura de A0 usa solo parte del rango (unas 675 cuentas); es aceptable.
- Pares de bobinas: negro-verde y rojo-azul vienen de los colores en el texto del datasheet, no confirmados. Se comprueban midiendo unos 1,6 Ω entre los dos cables de cada par y nada entre pares distintos.

## 6. Firmware

Todos los sketches usan solo la biblioteca estándar de Arduino. Cada carpeta de sketch lleva el mismo nombre que su .ino, como exige el IDE y arduino-cli.

- `firmware/prueba_motor_simple/`: **versión que corresponde al cableado actual.** Solo STEP (D9) y DIR (D8), paso completo (`MICROPASO = 1`), sin ENABLE. Monitor Serie a 115200 con "Nueva línea". Comandos: `g` gira, `s` para, `d` invierte el sentido (con el motor parado), `+` y `-` cambian 5 rpm, `v` da una vuelta exacta de 200 pasos a 20 rpm, `h` ayuda. Rampa de 60 rpm por segundo. Pulso STEP de 5 µs generado por software con `micros()`.
- `firmware/prueba_motor_A4988_con_enable/`: variante con ENABLE en D7 (resistencia de 10 kΩ a 5 V para arrancar deshabilitado), 1/4 de micropaso (`MICROPASO = 4`, MS2 a 5 V), pulsador STOP opcional en D12. Solo vale si se conecta ENABLE y MS2.
- `firmware/legacy_hoverboard_MM32/asistencia_rampas/`: sketch antiguo para las placas de hoverboard por UART (protocolo RemoteUartBus). No aplica al montaje actual. Se conserva como referencia de la lógica de pendiente (cero calibrado en piso plano, histéresis de 4° para empujar y 2° para parar, parada de emergencia, modo manual y modo automático).

Pendiente de escribir: el sketch final que lee el acelerómetro, calcula la pendiente y mueve el motor. Requisitos acordados en la sesión:
- Leer X en A0, calibrar el cero en piso plano y convertir a ángulo.
- Histéresis (empezar a asistir sobre unos 4° y parar bajo unos 2°; valores del diseño antiguo, a calibrar).
- Arranque seguro: el motor no debe moverse al encender.
- Generación de pulsos STEP suficientemente rápida. Con el Uno, una biblioteca de pasos por software suele quedar corta sobre algunos kHz (no verificado). STEP está en D9, que es salida del Timer1 (OC1A), pensado para generar los pulsos por hardware si hace falta.
- Rampa de aceleración para no perder pasos.
- Parada de emergencia por software hasta que exista un corte por hardware.

## 7. Cálculos y estimaciones (todos son estimaciones propias, sin medición)

- Rueda de hoverboard de 6,5" (unos 0,165 m): 5 km/h equivalen a unas 160 rpm en la rueda.
- Pasos por segundo = rpm ÷ 60 × 200 × micropaso. Con 160 rpm directo a la rueda: unos 533 pasos por segundo en paso completo y unos 2100 con 1/4. Con reducción 3:1 (480 rpm en el motor): 1600 y 6400.
- Torque necesario para empujar la silla: con supuestos de 100 kg totales y rampa del 8 % con roce de rodadura del 2 %, unos 100 N en total, es decir unos 4 N·m por rueda de 6,5". El motor entrega 1,2 N·m solo con el motor parado, y baja con la velocidad. Conclusión: sirve para la demostración en banco, no para empujar una silla con una persona.
- Referencia del motor de hoverboard original (una sola fuente, una tienda de repuestos, no una hoja de datos): 150 W, 36 V, 2,5 N·m nominales, 550 rpm, 5 A (https://monsterscooterparts.com/products/6-5-hub-motor-hoverboards).
- Calor del motor con 1,5 A por fase: unos 7 W (1,5² × 1,6 Ω × 2). Consumo desde la fuente: del orden de 1 A.
- A mayor voltaje de fuente (el A4988 admite hasta 35 V), la corriente sube más rápido en las bobinas y el motor mantiene mejor el torque a velocidad. Razonamiento propio, sin la curva que lo confirme.
- Transmisión entre motor y rueda: se discutió correa, cadena y engranajes cónicos. Una relación única muy alta es mala idea (la fuente de Cambridge indica que a mayor relación el arco de contacto de la correa disminuye). Idea no probada: un piñón de bicicleta con rueda libre para que el cuidador pueda empujar sin arrastrar el motor.

## 8. Seguridad

- Ruedas en el aire y nadie sentado en la silla en toda prueba del prototipo.
- Sin fusible, interruptor ni relé en la primera etapa. La única protección es el límite de corriente de la fuente (1 A al probar).
- Sin ENABLE conectado, el driver mantiene corriente en el motor desde que se enciende la fuente: el eje queda firme todo el tiempo y el motor y el driver se calientan. Apagar la fuente cuando no se prueba.
- Al encender puede haber un pequeño tirón del motor, porque nada lo mantiene deshabilitado mientras el Arduino arranca (solo ocurre si ENABLE no está conectado).
- Antes de cualquier prueba con una persona hacen falta un fusible y un corte de potencia por hardware. La parada por software depende de que el Arduino y el sketch funcionen.
- Apagar siempre antes de conectar o desconectar el motor.

## 9. Problema abierto: el motor no se mueve

Sin diagnóstico. Lista de comprobación entregada al autor, de más probable a menos:
1. VREF del potenciómetro del A4988 casi en cero: no hay corriente. Medir entre el tornillo del potenciómetro y GND con el motor desconectado. Para 1 A: 0,54 V con R068, 0,40 V con R050, 0,80 V con R100.
2. Falta el cable entre RESET y SLEEP.
3. Pares de bobinas equivocados: vibra o zumba sin girar. Medir unos 1,6 Ω entre los dos cables de cada par.
4. VMOT sin +12 V, GND de la fuente sin conectar, o condensador con la polaridad invertida. La fuente debe mostrar consumo al encender.
5. VDD sin 5 V o GND del Arduino no unido al del driver.
6. STEP y DIR en pines distintos de D9 y D8.
7. Comandos del Monitor Serie: probar que `g` responda "Girando." (115200, "Nueva línea").
8. Prueba rápida: con la fuente encendida, girar el eje a mano. Si queda firme, el driver sí da corriente (revisar pares o pulsos). Si gira libre, no hay corriente (revisar los puntos 1, 2, 4 y 5).

El autor aún no ha reportado el resultado de esas pruebas.

## 10. Pendientes sugeridos (candidatos a issues de GitHub)

1. Diagnosticar por qué el motor no gira y documentar la solución.
2. Obtener la curva de torque contra velocidad del 57BYGH420-2 y decidir si sirve como actuador de la demostración.
3. Escribir el sketch de asistencia (acelerómetro más motor) con los requisitos de la sección 6.
4. Diseñar y construir la transmisión mecánica motor-rueda (correa, cadena o engranajes), con giro libre cuando no hay asistencia.
5. Agregar protecciones de hardware: fusible, interruptor general y corte de emergencia.
6. Medir y verificar las estimaciones de la sección 7.
7. Si se conecta ENABLE y se usa microstepping, pasar a la variante con ENABLE y generar STEP con el Timer1.
8. Actualizar o archivar las páginas HTML de `docs/` para que reflejen el montaje real.

## 11. Contenido del paquete

```
proyecto-asistencia-rampas/
├── README.md                          borrador del README del repositorio
├── CONTEXTO_PARA_CLAUDE_CODE.md       este documento
├── PROMPT_PARA_CLAUDE_CODE.md         prompt listo para pegar
├── firmware/
│   ├── prueba_motor_simple/                       sketch actual (STEP y DIR, paso completo)
│   ├── prueba_motor_A4988_con_enable/             variante con ENABLE, 1/4 de micropaso y STOP
│   └── legacy_hoverboard_MM32/asistencia_rampas/  sketch antiguo (placas de hoverboard por UART)
└── docs/
    ├── esquema-conexion-simple-a4988.png          esquema vigente
    ├── conexion-simple-a4988.html                 página del esquema vigente con tablas
    ├── circuito-motor-paso-a-paso.html            versión anterior con ENABLE, STOP y 1/4 de paso (no coincide con el cableado actual)
    └── legacy/
        ├── asistencia-rampas.html                 esquema y simulación con placas de hoverboard
        ├── driver-trifasico-casero.html           driver casero IR2104 con MOSFET y alternativas
        ├── diagrama-flujo-asistencia.png          diagrama de flujo de la lógica de asistencia
        ├── referencia-*.jpg                       fotos de referencia de las placas de hoverboard
        └── Puesta_en_marcha_SPIN05_Arduino.zip    guía y firmware para grabar las placas MM32SPIN05PF
```

Las páginas HTML son fragmentos autónomos (con `<title>`, estilos y contenido, sin etiquetas `html`/`head`/`body`). Los navegadores las abren bien. Usan una paleta verde (#009C46, #007534) sobre blanco. Las páginas se publicaron además como artefactos privados de claude.ai, cuyos enlaces solo abre el autor:
- https://claude.ai/artifact/9ETGATMmp93zMVyKdLxYBV (esquema vigente)
- https://claude.ai/artifact/FNymuLHiSU9xf47Z4rtbFR (versión anterior con ENABLE)
- https://claude.ai/artifact/PVdudF2GKjBd54BRraEtE8 (etapa de hoverboard)
- https://claude.ai/artifact/P5vme3jDc5wng8z5Vxa59B (driver casero)

## 12. Fuentes consultadas

- Pololu, A4988: https://www.pololu.com/product/1182
- Pololu, DRV8825: https://www.pololu.com/product/2133
- Wantai, 57BYGH420-2 (datasheet): https://www.mouser.com/datasheet/2/813/57BYGH420_2-2488166.pdf
- ST, L298: https://www.st.com/en/motor-drivers/l298.html
- Cambridge, correas en V: https://www-mdp.eng.cam.ac.uk/web/library/enginfo/textbooks_dvd_only/DAN/V-belts/intro/intro.html
- Maxon, reductores autobloqueantes y back-drivability: https://support.maxongroup.com/hc/en-us/articles/5881942527132-Gears-Self-locking-or-Back-drivability
- Bosch Professional GSR 12V-30: https://bosch-professional.com/sa/en/products/gsr-12v-30-06019G90L0 (420 rpm en primera marcha, brushless)
- Etapa de hoverboard: repositorio Hoverboard-Firmware-Hack-Gen2.X-MM32 (ZyoungInc, commit e96a677, licencia MIT) y wiki de RoboDurden Hoverboard-Firmware-Hack-Gen2.x (pyOCD, SWD, PinFinder).
- Etapa de driver casero y alternativas (datasheets de IR2104, IRFZ44N, BTS7960/IBT-2, L6234, DRV8313, DRV8301/8305, ACS712): ver las fuentes dentro de `docs/legacy/driver-trifasico-casero.html`.
- Guías de problemas de subida: https://support.arduino.cc/hc/en-us/articles/4403365313810-Upload-errors y hilos del foro de Arduino sobre "Hung on uploading".

## 13. Cosas no verificadas (no las presentes como hechos)

- Los sketches de prueba no se han compilado con el core de Arduino. Solo se revisó la sintaxis con stubs.
- Pares de bobinas del motor, voltaje real de VREF y estado del potenciómetro del A4988.
- Polaridad de ENABLE: el diagrama de Pololu la sugiere activa en bajo, pero no se ha probado en el hardware.
- Orden exacto de los pines del módulo A4988 del autor (el diagrama de Pololu y los módulos tipo Pololu coinciden; si el módulo tiene otra serigrafía, leer la placa).
- Disponibilidad y precios de componentes en Chile.
- Los límites de corriente del Arduino citados de memoria.
- Un valor de torque del hoverboard tomado de una sola ficha de venta.

## 14. Instrucciones para Claude Code

Tarea: crear el repositorio de GitHub del proyecto con este paquete como base.

1. Nombre sugerido del repositorio: `asistencia-rampas-silla`. Confirma el nombre con el autor.
2. Estructura: la del paquete (sección 11). Mantén `docs/legacy/` y `firmware/legacy_hoverboard_MM32/` claramente marcados como archivo histórico, sin borrarlos.
3. Agrega un `.gitignore` para Arduino y para archivos de compilación, y `.gitattributes` para tratar los .png, .jpg y .zip como binarios.
4. Revisa y completa `README.md`. Mantén el español. Inclúyele el estado real (demostración en banco, motor sin mover aún), las limitaciones de la sección 7 y los avisos de seguridad de la sección 8.
5. Verifica los sketches. Si hay `arduino-cli` disponible: `arduino-cli compile --fqbn arduino:avr:uno firmware/prueba_motor_simple`. Informa del resultado real. No declares que compilan si no lo comprobaste.
6. Licencia: no elijas una por tu cuenta. Pregunta al autor (el proyecto es universitario, puede haber normas de la institución). Ten en cuenta que `docs/legacy/Puesta_en_marcha_SPIN05_Arduino.zip` incluye firmware de terceros con licencia MIT y su archivo de licencia. Si algún día se usa la biblioteca VescUart (GPL-3.0), eso condiciona la licencia del código que la use.
7. Crea issues a partir de la sección 10.
8. Si propones GitHub Actions, que compile los sketches con arduino/compile-sketches y nada más.
9. No incluyas datos personales de nadie. El autor decide si su nombre figura en el README.
10. No inventes especificaciones. Si falta un dato, déjalo marcado como "por verificar" con su fuente, como en este documento.
11. Cuando documentes cifras, conserva el origen (datasheet, página del fabricante, estimación propia).
12. Haz commits pequeños y con mensajes en español claros. Antes de publicar, muestra al autor el árbol del repositorio y el README.
13. El repositorio puede ser público o privado: pregúntalo antes de publicar.
