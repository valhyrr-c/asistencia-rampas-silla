/*
  ASISTENCIA POR INCLINACIÓN (PRUEBA SIN PULSADOR NI ENABLE)
  Arduino Uno + A4988 + motor paso a paso + ADXL335.

  CONEXIONES (todo apagado al conectar):
    D9 -> STEP   D8 -> DIR   ENABLE sin conectar   RESET y SLEEP unidos
    ADXL335: VCC -> 5 V (módulo con regulador) o 3,3 V, GND -> GND, X -> A0

  MONTAJE: sensor firme al chasis, con su eje X apuntando hacia adelante
  y horizontal. Al encender, la silla quieta y en plano: ahí se toma el cero.

  FUNCIONAMIENTO:
    Subida  > 3°  -> el motor avanza a RPM_SUBIDA.
    Bajada  > 3°  -> el motor avanza lento a RPM_BAJADA (retiene la silla).
    Plano o falla -> el motor se detiene y queda firme (frena la rueda).

  OJO: sin ENABLE el driver mantiene corriente en el motor siempre, también
  detenido. El eje queda firme y el motor y el driver se calientan.

  MONITOR SERIE 115200: c = recalibrar (motor detenido)  m = monitor on/off
*/

const uint8_t PIN_STEP = 9;
const uint8_t PIN_DIR  = 8;
const uint8_t PIN_X    = A0;

// ---- MONTAJE (ajustar en la primera prueba) ----
const float   SIGNO        = 1.0f;   // -1 si al subir el ángulo sale negativo
const uint8_t NIVEL_AVANCE = HIGH;   // nivel de DIR con el que la silla avanza

// ---- SENSOR ----
const float CUENTAS_POR_G = 67.6f;   // 330 mV/g con referencia de 5 V
const float FILTRO        = 0.03f;   // menor = más suave y más lento

// ---- ASISTENCIA ----
const int   PASOS_VUELTA = 200;
const float RPM_SUBIDA   = 40.0f;
const float RPM_BAJADA   = 25.0f;
const float RAMPA_RPM_S  = 40.0f;
const float ANG_ACTIVAR  = 3.0f;     // grados para activar
const float ANG_SOLTAR   = 2.0f;     // grados para volver a detenido (histéresis)
const float ANG_LIMITE   = 15.0f;    // sobre esto se asume golpe o vuelco: detener

// ---- ESTADO ----
enum Modo { DETENIDO, SUBIDA, BAJADA };
Modo modo = DETENIDO;
float x0 = 338.0f, angulo = 0;
bool sensorOk = false, monitor = true;
float rpmActual = 0, rpmObjetivo = 0;
unsigned long ultimoPaso = 0, tRampa = 0, tSensor = 0, tMonitor = 0;

float leerX() {
  long suma = 0;
  for (uint8_t i = 0; i < 8; i++) suma += analogRead(PIN_X);
  return suma / 8.0f;
}

bool calibrar() {
  Serial.println(F("Calibrando: silla quieta y en plano..."));
  float suma = 0;
  for (int i = 0; i < 100; i++) { suma += leerX(); delay(5); }
  x0 = suma / 100.0f;
  angulo = 0;
  // en plano el eje X debe marcar cerca de 1,65 V (unas 338 cuentas)
  return x0 > 250 && x0 < 430;
}

void actualizarSensor() {
  if (millis() - tSensor < 10) return;
  tSensor = millis();
  float x = leerX();
  if (x < 20 || x > 1003) { sensorOk = false; return; }  // cable suelto o en corto
  float g = constrain((x - x0) / CUENTAS_POR_G, -1.0f, 1.0f);
  float ang = asin(g) * RAD_TO_DEG;
  angulo += FILTRO * (ang - angulo);
}

void decidirModo() {
  float ang = SIGNO * angulo;
  Modo nuevo = DETENIDO;
  if (sensorOk && fabs(ang) < ANG_LIMITE) {
    if (ang > ANG_ACTIVAR || (modo == SUBIDA && ang > ANG_SOLTAR)) nuevo = SUBIDA;
    else if (ang < -ANG_ACTIVAR || (modo == BAJADA && ang < -ANG_SOLTAR)) nuevo = BAJADA;
  }
  if (nuevo == modo) return;
  modo = nuevo;
  rpmObjetivo = (modo == SUBIDA) ? RPM_SUBIDA : (modo == BAJADA) ? RPM_BAJADA : 0.0f;
  Serial.println(modo == SUBIDA ? F(">> SUBIDA") : modo == BAJADA ? F(">> BAJADA") : F(">> DETENIDO"));
}

void generarPasos() {
  unsigned long ahora = micros();

  // toda transición pasa por la rampa: sin tirones al arrancar ni al detenerse
  if (ahora - tRampa >= 10000UL) {
    tRampa = ahora;
    float paso = RAMPA_RPM_S * 0.01f;
    if (rpmActual < rpmObjetivo) rpmActual = min(rpmObjetivo, rpmActual + paso);
    else if (rpmActual > rpmObjetivo) rpmActual = max(rpmObjetivo, rpmActual - paso);
  }
  if (rpmActual < 1.0f) return;

  unsigned long intervalo = (unsigned long)(60000000.0f / (rpmActual * PASOS_VUELTA));
  if (ahora - ultimoPaso >= intervalo) {
    ultimoPaso = ahora;
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(5);
    digitalWrite(PIN_STEP, LOW);
  }
}

void leerComandos() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'm') monitor = !monitor;
    else if (c == 'c') {
      if (rpmActual > 0) { Serial.println(F("Espera a que el motor se detenga.")); continue; }
      sensorOk = calibrar();
      Serial.println(sensorOk ? F("Calibrado.") : F("Lectura fuera de rango: revisa el sensor."));
    }
  }
}

void imprimirMonitor() {
  if (!monitor || millis() - tMonitor < 200) return;
  tMonitor = millis();
  Serial.print(F("x=")); Serial.print(leerX(), 0);
  Serial.print(F(" ang=")); Serial.print(SIGNO * angulo, 1);
  Serial.print(F(" rpm=")); Serial.print(rpmActual, 0);
  Serial.print(F(" sensor=")); Serial.println(sensorOk);
}

void setup() {
  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_DIR, NIVEL_AVANCE);

  Serial.begin(115200);
  sensorOk = calibrar();
  Serial.println(sensorOk ? F("Listo.") : F("Lectura fuera de rango: revisa el sensor. Motor detenido."));
}

void loop() {
  leerComandos();
  actualizarSensor();
  decidirModo();
  generarPasos();
  imprimirMonitor();
}
