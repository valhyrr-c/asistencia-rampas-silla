/*
  PRUEBA SIMPLE DEL MOTOR 57BYGH420-2 CON A4988
  Solo usa STEP y DIR, como en el diagrama mínimo de Pololu.
  ENABLE sin conectar (el driver queda siempre habilitado).
  MS1, MS2 y MS3 sin conectar (paso completo: 200 pasos por vuelta).
  Arduino Uno. No necesita ninguna biblioteca.

  CONEXIONES (todo apagado al conectar):
    D9  -> STEP del A4988
    D8  -> DIR  del A4988
    5 V -> VDD del A4988
    GND -> GND del A4988 (el de la fila de VDD)
    RESET y SLEEP unidos con un cable

  OJO: sin ENABLE el driver mantiene corriente en el motor desde que se
  enciende. El eje queda firme todo el tiempo (también parado) y el motor
  y el driver se calientan. No dejes la prueba encendida sin necesidad.

  MANEJO: Monitor Serie a 115200 baudios con "Nueva línea".
    g  girar        s  parar (el eje queda firme)
    d  invertir el sentido (solo con el motor parado)
    +  subir 5 rpm  -  bajar 5 rpm
    v  dar UNA vuelta exacta a 20 rpm (200 pasos)
    h  ayuda
*/

const uint8_t PIN_STEP = 9;
const uint8_t PIN_DIR  = 8;

// ---- AJUSTES ----
const int   MICROPASO    = 1;      // MS1-MS3 sin conectar = paso completo
const int   PASOS_VUELTA = 200;    // motor de 1,8 grados
const float RPM_MAX      = 150.0f; // límite de esta prueba
const float RPM_INICIAL  = 20.0f;
const float RAMPA_RPM_S  = 60.0f;  // aceleración suave, evita perder pasos

// ---- ESTADO ----
bool girando = false;
bool sentido = true;
float rpmObjetivo = RPM_INICIAL;
float rpmActual = 0.0f;
long pasosRestantes = 0;      // 0 = giro libre, >0 = cuenta de pasos
unsigned long ultimoPaso = 0;
unsigned long tRampa = 0;

void parar() {
  girando = false;
  rpmActual = 0.0f;
  pasosRestantes = 0;
}

void ayuda() {
  Serial.println(F("g=girar s=parar d=sentido +/-=5 rpm v=una vuelta h=ayuda"));
}

void estado() {
  Serial.print(F("girando=")); Serial.print(girando);
  Serial.print(F(" sentido=")); Serial.print(sentido ? F("A") : F("B"));
  Serial.print(F(" rpm objetivo=")); Serial.println(rpmObjetivo, 0);
}

void setup() {
  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_DIR, sentido ? HIGH : LOW);

  Serial.begin(115200);
  Serial.println(F("Prueba simple A4988 (STEP y DIR). Motor parado."));
  ayuda();
  estado();
}

void leerComandos() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r' || c == ' ') continue;
    switch (c) {
      case 'g':
        pasosRestantes = 0;
        girando = true;
        Serial.println(F("Girando."));
        break;
      case 's':
        parar();
        Serial.println(F("Parado."));
        break;
      case 'd':
        if (rpmActual > 1.0f) { Serial.println(F("Para primero con s.")); break; }
        sentido = !sentido;
        digitalWrite(PIN_DIR, sentido ? HIGH : LOW);
        Serial.println(F("Sentido invertido."));
        break;
      case '+':
        rpmObjetivo = min(RPM_MAX, rpmObjetivo + 5.0f);
        Serial.print(F("rpm objetivo: ")); Serial.println(rpmObjetivo, 0);
        break;
      case '-':
        rpmObjetivo = max(5.0f, rpmObjetivo - 5.0f);
        Serial.print(F("rpm objetivo: ")); Serial.println(rpmObjetivo, 0);
        break;
      case 'v':
        rpmActual = RPM_INICIAL;                       // sin rampa, a velocidad baja
        pasosRestantes = (long)PASOS_VUELTA * MICROPASO;
        girando = true;
        Serial.println(F("Una vuelta (200 pasos)."));
        break;
      case 'h':
        ayuda();
        estado();
        break;
      default:
        Serial.println(F("Letra no válida. h = ayuda."));
    }
  }
}

void generarPasos() {
  unsigned long ahora = micros();

  // rampa de velocidad cada 10 ms
  if (ahora - tRampa >= 10000UL) {
    tRampa = ahora;
    float paso = RAMPA_RPM_S * 0.01f;
    float obj = girando ? rpmObjetivo : 0.0f;
    if (pasosRestantes > 0) obj = rpmActual;           // la vuelta exacta va a velocidad fija
    if (rpmActual < obj) rpmActual = min(obj, rpmActual + paso);
    else if (rpmActual > obj) rpmActual = max(obj, rpmActual - paso);
  }

  if (rpmActual < 1.0f) return;

  unsigned long intervalo = (unsigned long)(60000000.0f / (rpmActual * PASOS_VUELTA * MICROPASO));
  if (ahora - ultimoPaso >= intervalo) {
    ultimoPaso = ahora;
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(5);                              // el A4988 pide al menos 1 us
    digitalWrite(PIN_STEP, LOW);
    if (pasosRestantes > 0) {
      pasosRestantes--;
      if (pasosRestantes == 0) {
        parar();
        Serial.println(F("Vuelta completa."));
      }
    }
  }
}

void loop() {
  leerComandos();
  generarPasos();
}
