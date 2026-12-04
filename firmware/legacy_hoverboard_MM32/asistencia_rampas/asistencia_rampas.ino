/*
  asistencia_rampas.ino  (version 2 - modo torque)
  Asistencia motriz en rampas - prototipo 1 (banco de laboratorio)
  Arduino Uno + ADXL335 + 2 placas de hoverboard MM32SPIN05PF con firmware
  Hoverboard-Firmware-Hack-Gen2.X-MM32 (protocolo RemoteUartBus v1).

  CONFIGURACION PREVIA DE CADA PLACA (PinFinder, ver LEEME):
    slaveid 0 (izquierda) / 1 (derecha), baud 192, drivemode 6 (torque senoidal),
    timeout 500, batfull 12600, batempty 10500
  En drivemode 6 el comando son centiamperes (100 = 1,00 A) y el comando 0 deja la rueda libre.
  Plan B: si el torque se comporta mal, usar drivemode 4 (PWM senoidal) en las placas;
  este sketch funciona igual, pero el valor pasa a ser PWM en por mil.

  CONEXIONES
    ADXL335 VCC -> 3.3V del Uno           ADXL335 GND -> GND
    ADXL335 X   -> A0 (+ 470 nF a GND)    ADXL335 Z   -> A2 (+ 470 nF a GND)
    3.3V del Uno -> AREF  (OBLIGATORIO: el sketch usa analogReference(EXTERNAL))
    Pulsador de parada NC: D2 -> pulsador -> GND   (presionado o cable cortado = STOP)
    LED: D7 -> 330 ohm -> LED -> GND
    Bus a las placas (19200 baud):
      D8 (TX Uno) -> RX de AMBAS placas  (divisor 1k/2k si PinFinder 'info' dio vdd ~3300 mV)
      D9 (RX Uno) <- TX de AMBAS placas, + resistencia 4,7k de D9 a 3.3V
      GND Uno     -> GND de ambas placas

  MONITOR SERIE (115200 baud, fin de linea "Nueva linea"). Arranca en STOP.
    s      -> STOP (rueda libre, placas desarmadas)
    a      -> modo automatico (acelerometro)
    m 30   -> prueba manual: 30 centiamperes (0,30 A) de empuje en ambas ruedas
    c      -> recalibrar el cero (silla en piso plano)
    d      -> telemetria de las placas
  Todo valor marcado CALIBRAR es provisorio.
*/
#include <SoftwareSerial.h>
#include <math.h>

// ---------------- pines ----------------
const uint8_t PIN_BUS_TX = 8, PIN_BUS_RX = 9;
const uint8_t PIN_STOP = 2, PIN_LED = 7;
const uint8_t PIN_X = A0, PIN_Z = A2;

// ---------------- parametros ----------------
#define PLACAS_A_3V3 1                 // 1 si 'info' dio vdd ~3300 mV; 0 si dio ~5000 mV
const float  TH_ON_DEG    = 4.0;       // activa la asistencia sobre este angulo
const float  TH_OFF_DEG   = 2.0;       // desactiva bajo este angulo (histeresis)
const float  FC_HZ        = 0.5;       // filtro pasa-bajos del angulo
const float  AMP_A_10_GRADOS = 3.0;    // CALIBRAR: amperes de empuje con pendiente de 10 grados
const int    MAX_CA       = 400;       // limite absoluto: 4,00 A (fuente de laboratorio)
const int    MAX_CA_PRUEBA = 150;      // limite del modo manual: 1,50 A
const int    RAMPA_CA     = 10;        // 0,10 A por ciclo de 50 ms = 2 A/s
const int8_t SENTIDO[2]   = {+1, -1};  // CALIBRAR: ruedas en espejo; cambiar si una empuja al reves
const float  CUENTAS_POR_G = 102.4;    // ADXL335 a 3,3 V: 330 mV/g, AREF 3,3 V -> 1023*0,33/3,3
const uint16_t PERIODO_MS = 50;

SoftwareSerial bus(PIN_BUS_RX, PIN_BUS_TX);   // (RX, TX)

// ---------------- protocolo RemoteUartBus v1 ----------------
uint16_t crc16(const uint8_t* p, uint8_t n) {  // poly 0x1021, init 0: igual a Crc16() del firmware
  uint16_t c = 0;
  while (n--) {
    c ^= (uint16_t)(*p++) << 8;
    for (uint8_t i = 0; i < 8; i++) c = (c & 0x8000) ? (uint16_t)((c << 1) ^ 0x1021) : (uint16_t)(c << 1);
  }
  return c;
}

const uint8_t ST_BATT_LED = 32, ST_DISABLE = 64;

// trama tipo 0 (8 bytes): '/' | 0 | id | valor (int16 LE) | estado | crc (LE)
void enviar(uint8_t id, int16_t valor, uint8_t estado) {
  uint8_t f[8];
  f[0] = '/'; f[1] = 0; f[2] = id;
  f[3] = (uint8_t)(valor & 0xFF); f[4] = (uint8_t)((uint16_t)valor >> 8);
  f[5] = estado;
  uint16_t c = crc16(f, 6);
  f[6] = (uint8_t)(c & 0xFF); f[7] = (uint8_t)(c >> 8);
  bus.write(f, 8);
}

// respuesta (15 bytes): CD AB | id | rpm*10 (i16) | vbat (u16) | corriente cA (i16) | odometro (i32) | crc
struct Telemetria { bool ok; int16_t rpm10; uint16_t vbat; int16_t ca; int32_t odom; };
Telemetria tel[2];

void leerRespuesta(uint8_t id, uint16_t esperaMs) {
  uint8_t b[15], n = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < esperaMs && n < 15) {
    if (!bus.available()) continue;
    uint8_t c = bus.read();
    if (n == 0 && c != 0xCD) continue;
    if (n == 1 && c != 0xAB) { n = 0; continue; }
    b[n++] = c;
  }
  tel[id].ok = false;
  if (n < 15) return;
  if ((uint16_t)(b[13] | (uint16_t)b[14] << 8) != crc16(b, 13) || b[2] != id) return;
  tel[id].ok    = true;
  tel[id].rpm10 = (int16_t)(b[3] | b[4] << 8);
  tel[id].vbat  = (uint16_t)(b[5] | b[6] << 8);
  tel[id].ca    = (int16_t)(b[7] | b[8] << 8);
  tel[id].odom  = (int32_t)((uint32_t)b[9] | (uint32_t)b[10] << 8 | (uint32_t)b[11] << 16 | (uint32_t)b[12] << 24);
}

// ---------------- estado ----------------
enum Modo { STOP, AUTO, MANUAL };
Modo modo = STOP;                    // arranca detenido
bool asistiendo = false;
float x0 = 512, zPlano = 614, thf = 0;
int cmd = 0, manualCA = 0;

float leer(uint8_t pin) {            // promedio de 8 lecturas
  uint16_t s = 0;
  for (uint8_t i = 0; i < 8; i++) s += analogRead(pin);
  return s / 8.0;
}

float angulo() {                     // grados, + = subida
  float ax = (leer(PIN_X) - x0) / CUENTAS_POR_G;
  float az = 1.0 + (leer(PIN_Z) - zPlano) / CUENTAS_POR_G;
  return atan2(ax, az) * 180.0 / PI;
}

void calibrar() {
  float sx = 0, sz = 0;
  for (uint8_t i = 0; i < 64; i++) { sx += leer(PIN_X); sz += leer(PIN_Z); delay(5); }
  x0 = sx / 64; zPlano = sz / 64; thf = 0;
  Serial.print(F("Cero calibrado: x0=")); Serial.print(x0, 1);
  Serial.print(F("  zPlano=")); Serial.println(zPlano, 1);
  if (zPlano - x0 < 60 || zPlano - x0 > 150)
    Serial.println(F("AVISO: Z deberia leer ~100 cuentas mas que X en plano. Revisa AREF, cables o la orientacion del sensor."));
}

void consola() {
  if (!Serial.available()) return;
  String s = Serial.readStringUntil('\n'); s.trim();
  if (s == "s") { modo = STOP; Serial.println(F("> STOP")); }
  else if (s == "a") { modo = AUTO; asistiendo = false; Serial.println(F("> AUTOMATICO")); }
  else if (s == "c") { calibrar(); }
  else if (s.startsWith("m")) {
    manualCA = constrain(s.substring(1).toInt(), -MAX_CA_PRUEBA, MAX_CA_PRUEBA);
    modo = MANUAL; Serial.print(F("> MANUAL ")); Serial.print(manualCA); Serial.println(F(" cA"));
  }
  else if (s == "d") {
    for (uint8_t i = 0; i < 2; i++) {
      Serial.print(F("placa ")); Serial.print(i);
      if (!tel[i].ok) { Serial.println(F(": sin respuesta")); continue; }
      Serial.print(F(": rpm=")); Serial.print(tel[i].rpm10 / 10.0, 1);
      Serial.print(F("  vbat(crudo)=")); Serial.print(tel[i].vbat);
      Serial.print(F("  I=")); Serial.print(tel[i].ca / 100.0, 2);
      Serial.print(F(" A  odom=")); Serial.println(tel[i].odom);
    }
  }
}

void setup() {
  analogReference(EXTERNAL);         // ANTES de cualquier analogRead: AREF = 3,3 V
  pinMode(PIN_STOP, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(115200);
  bus.begin(19200);
#if PLACAS_A_3V3
  pinMode(PIN_BUS_RX, INPUT);        // quita el pull-up interno de 5 V: se usa el de 4,7k a 3,3 V
#endif
  Serial.println(F("Asistencia en rampas v2 (torque). Silla en piso plano..."));
  delay(500);
  calibrar();
  Serial.println(F("Comandos: s=stop  a=auto  m <cA>=prueba  c=calibrar  d=telemetria"));
}

void loop() {
  static uint32_t tPrev = 0;
  static uint8_t k = 0;
  consola();
  if (millis() - tPrev < PERIODO_MS) return;
  tPrev = millis();

  // 1) angulo filtrado
  const float alpha = 1.0 - exp(-2.0 * PI * FC_HZ * PERIODO_MS / 1000.0);
  thf += alpha * (angulo() - thf);

  // 2) decision
  bool stop = digitalRead(PIN_STOP) == HIGH || modo == STOP;
  int objetivo = 0;
  if (stop) asistiendo = false;
  else if (modo == MANUAL) objetivo = manualCA;
  else {
    if (!asistiendo && thf > TH_ON_DEG) asistiendo = true;
    else if (asistiendo && thf < TH_OFF_DEG) asistiendo = false;
    if (asistiendo) objetivo = (int)(100.0 * AMP_A_10_GRADOS * sin(thf * PI / 180.0) / sin(10.0 * PI / 180.0));
    if (objetivo < 0) objetivo = 0;  // prototipo 1: nunca frena en bajada
  }
  objetivo = constrain(objetivo, -MAX_CA, MAX_CA);
  cmd += constrain(objetivo - cmd, -RAMPA_CA, RAMPA_CA);
  if (stop) cmd = 0;

  // 3) una trama a cada placa y su respuesta (bus compartido: de a una)
  uint8_t estado = stop ? ST_DISABLE : ST_BATT_LED;
  for (uint8_t id = 0; id < 2; id++) {
    while (bus.available()) bus.read();
    enviar(id, (int16_t)(SENTIDO[id] * cmd), estado);
    leerRespuesta(id, 20);
  }
  digitalWrite(PIN_LED, !stop && cmd != 0);

  // 4) registro cada 0,5 s
  if (++k >= 10) {
    k = 0;
    Serial.print(digitalRead(PIN_STOP) == HIGH ? F("STOP(boton) ") : modo == STOP ? F("STOP ") :
                 modo == MANUAL ? F("MANUAL ") : asistiendo ? F("ASISTE ") : F("REPOSO "));
    Serial.print(F("ang=")); Serial.print(thf, 1);
    Serial.print(F(" cmd=")); Serial.print(cmd / 100.0, 2); Serial.print(F(" A"));
    Serial.print(F("  placas:")); Serial.print(tel[0].ok ? F(" izq OK") : F(" izq --"));
    Serial.println(tel[1].ok ? F(" der OK") : F(" der --"));
  }
}
