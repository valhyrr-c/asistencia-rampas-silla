# Asistencia de propulsión para silla de ruedas manual

Proyecto universitario (prototipo 1). Un acelerómetro detecta la pendiente del terreno y un Arduino Uno hace que un motor asista al cuidador que empuja una silla de ruedas manual.

**Estado:** demostración de banco, con la rueda en el aire. El motor gira con el A4988 y el sketch de asistencia (`firmware/asistencia_adxl335/`) funciona en banco según la prueba del autor: el motor responde a la inclinación medida por el ADXL335. Con el motor actual no alcanza para empujar una silla con una persona (ver "Limitaciones").

## Montaje actual

- Arduino Uno (clon)
- Driver paso a paso A4988
- Motor paso a paso Wantai 57BYGH420-2 (NEMA 23, 2 A por fase, 1,2 N·m de torque de retención)
- Acelerómetro ADXL335 (3,3 V, eje X en A0)
- Fuente de laboratorio de 12 V con límite de corriente

Esquema de conexión: [`docs/esquema-conexion-simple-a4988.png`](docs/esquema-conexion-simple-a4988.png) y la página [`docs/conexion-simple-a4988.html`](docs/conexion-simple-a4988.html).

## Firmware

| Carpeta | Qué es |
|---|---|
| `firmware/asistencia_adxl335/` | Sketch de asistencia: lee el eje X del ADXL335 (A0), detecta subida o bajada sobre 3° y mueve el motor con rampa. ENABLE sin conectar, sin pulsador. Monitor Serie a 115200 baudios |
| `firmware/prueba_motor_simple/` | Prueba del motor con solo STEP (D9) y DIR (D8), paso completo. Se maneja por Monitor Serie a 115200 baudios |
| `firmware/prueba_motor_A4988_con_enable/` | Variante con ENABLE (D7), 1/4 de micropaso y pulsador STOP opcional |
| `firmware/legacy_hoverboard_MM32/` | Sketch de una etapa anterior con placas de hoverboard. Archivo histórico |

El sketch de asistencia se compiló y se probó en banco. Los sketches de prueba se revisaron solo por sintaxis; falta compilarlos con el core de Arduino y probarlos en el hardware.

Sin ENABLE conectado, el driver mantiene corriente en el motor todo el tiempo: en plano el eje queda firme (frena la rueda) y el motor y el driver se calientan.

## Limitaciones

- El torque de retención del motor (1,2 N·m) es solo con el motor parado y baja al subir la velocidad. Una estimación propia (supuestos: 100 kg y rampa del 8 %) pide unos 4 N·m por rueda de 6,5". Sirve como demostración, no para una silla con una persona.
- No hay fusible, interruptor general ni corte de emergencia por hardware. La parada es solo por software y la protección es el límite de corriente de la fuente.
- Las cifras de torque y velocidad son estimaciones sin medir.

## Seguridad

Ruedas en el aire y nadie sentado en la silla durante cualquier prueba. Apagar antes de conectar o desconectar el motor (puede destruir el driver). Antes de probar con una persona hacen falta fusible y corte de potencia por hardware.

## Historia del proyecto

La arquitectura cambió varias veces (placas de hoverboard, driver trifásico casero, motor de taladro, motor paso a paso). El detalle y los motivos están en [`CONTEXTO_PARA_CLAUDE_CODE.md`](CONTEXTO_PARA_CLAUDE_CODE.md). El material de las etapas anteriores está en `docs/legacy/`.

## Licencia

MIT. Ver [`LICENSE`](LICENSE).
