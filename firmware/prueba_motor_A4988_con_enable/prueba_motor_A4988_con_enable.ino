/*
  PRUEBA DEL MOTOR 57BYGH420-2 CON DRIVER A4988 (sin acelerómetro)
  Arduino Uno. No necesita ninguna biblioteca.

  CONEXIONES (todo apagado al conectar):
    D9  -> STEP del A4988
    D8  -> DIR  del A4988
    D7  -> ENABLE del A4988 (y R1 de 10 kOhm de ENABLE a 5 V)
    5 V -> VDD, y también RESET+SLEEP unidos, y MS2 (1/4 de micropaso)
    GND -> GND del A4988
    D12 -> pulsador STOP normalmente cerrado a GND (opcional, ver USAR_STOP)

  MANEJO: abre el Monitor Serie a 115200 baudios con "Nueva línea".
  El motor arranca DESHABILITADO. Letras:
    e  habilitar el driver (el eje queda firme)
    x  deshabilitar el driver (el eje queda libre)
    g  girar        s  parar (queda firme si está habilitado)
    d  invertir el sentido (solo con el motor parado)
    +  subir 5 rpm   -  bajar 5 rpm
    v  dar UNA vuelta exacta a 20 rpm (comprueba 200 pasos x 4 micropasos)
    h  ayuda
*/

const uint8_t PIN_STEP = 9;
const uint8_t PIN_DIR  = 8;
const uint8_t PIN_EN   = 7;
const uint8_t PIN_STOP = 12;

// ---- AJUSTES ----
const bool  USAR_STOP       = false;  // true si ya conectaste el pulsador STOP
const bool  EN_ACTIVO_BAJO  = true;   // si ENABLE funciona al revés, pon false
const int   MICROPASO       = 4;      // MS2 en alto = 1/4
const int   PASOS_VUELTA    = 200;    // motor de 1,8 grados
const float RPM_MAX         = 100.0f; // límite del motor (no de la rueda)
const float RPM_INICIAL     = 20.0f;
const float RAMPA_RPM_S     = 60.0f;  // aceleración suave, evita perder pasos

// ---- ESTADO ----
bool habilitado = false;
bool girando = false;
bool sentido = true;
float rpmObjetivo = RPM_INICIAL;
float rpmActual = 0.0f;
long pasosRestantes = 0;      // 0 = giro libre, >0 = cuenta de pasos
unsigned long ultimoPaso = 0;
unsigned long tRampa = 0;

void fijarEnable(bool encendido) {
  // activo en bajo: encendido -> LOW. Si EN_ACTIVO_BAJO es false, se invierte.
  digitalWrite(PIN_EN, (encendido == EN_ACTIVO_BAJO) ? LOW : HIGH);
  habilitado = encendido;
}

void parar() {
  girando = false;
  rpmActual = 0.0f;
  pasosRestantes = 0;
}

void ayuda() {
  Serial.println(F("e=habilitar x=deshabilitar g=girar s=parar d=sentido +/-=5 rpm v=una vuelta h=ayuda"));
}

void estado() {
  Serial.print(F("habilitado=")); Serial.print(habilitado);
  Serial.print(F(" girando=")); Serial.print(girando);
  Serial.print(F(" sentido=")); Serial.print(sentido ? F("A") : F("B"));
  Serial.print(F(" rpm objetivo=")); Serial.println(rpmObjetivo, 0);
}

void setup() {
  // Primero el nivel de ENABLE en "deshabilitado", después se hace salida:
  // así no hay un instante con el motor habilitado al arrancar.
  digitalWrite(PIN_EN, EN_ACTIVO_BAJO ? HIGH : LOW);
  pinMode(PIN_EN, OUTPUT);
  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_DIR, sentido ? HIGH : LOW);
  if (USAR_STOP) pinMode(PIN_STOP, INPUT_PULLUP);
  fijarEnable(false);

  Serial.begin(115200);
  Serial.println(F("Prueba motor A4988. Motor DESHABILITADO."));
  ayuda();
  estado();
}

void leerComandos() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r' || c == ' ') continue;
    switch (c) {
      case 'e':
        fijarEnable(true);
        Serial.println(F("Habilitado: el eje debe quedar firme. Si queda libre, ENABLE va al revés: pon EN_ACTIVO_BAJO = false."));
        break;
      case 'x':
        parar();
        fijarEnable(false);
        Serial.println(F("Deshabilitado: el eje debe girar casi libre."));
        break;
      case 'g':
        if (!habilitado) { Serial.println(F("Primero habilita con e.")); break; }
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
        if (!habilitado) { Serial.println(F("Primero habilita con e.")); break; }
        rpmActual = RPM_INICIAL;                       // sin rampa, a velocidad baja
        pasosRestantes = (long)PASOS_VUELTA * MICROPASO;
        girando = true;
        Serial.println(F("Una vuelta (800 micropasos)."));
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

  if (!habilitado || rpmActual < 1.0f) return;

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
  // El pulsador STOP es normalmente cerrado a GND: si se abre, se lee HIGH.
  if (USAR_STOP && habilitado && digitalRead(PIN_STOP) == HIGH) {
    parar();
    fijarEnable(false);
    Serial.println(F("STOP: motor deshabilitado."));
  }
  leerComandos();
  generarPasos();
}
