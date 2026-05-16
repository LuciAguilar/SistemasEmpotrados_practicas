#include <WiFi.h>
#include <WebSocketsServer.h>

// ---- DATOS WIFI ----
const char* ssid     = ""; // ssid del router
const char* password = ""; // pass de tu router

// ---- WEBSOCKET ----
WebSocketsServer webSocket = WebSocketsServer(81);

// ---- PINES BOTONES ----
const int BTN_ALIMENTAR = 18;
const int BTN_JUGAR     = 19;
const int BTN_DORMIR    = 23;

// ---- PIN BUZZER PASIVO ----
#define BUZZER_PIN 21
#define BUZZER_CHANNEL 0   // Canal LEDC del ESP32 (0-15 disponibles)

// ---- ESTADO ----
int hambre    = 100;
int felicidad = 100;
int energia   = 100;
bool estaDormiendo = false;

unsigned long tiempoAnterior = 0;
unsigned long tiempoMensaje  = 0;
const long intervalo         = 4000;
const long duracionMensaje   = 1500;

// Para botones con debounce no bloqueante
unsigned long ultimoBoton = 0;
const long debounceDelay = 300;

String mensajeAccion = "";
bool gameOver = false;

// ========== BUZZER (usando LEDC para ESP32) ==========
// El ESP32 no soporta tone() directamente.
// Usamos LEDC que es el sistema PWM del ESP32.

void buzzerTono(int frecuencia, int duracion_ms) {
  if (frecuencia == 0) {
    ledcWrite(BUZZER_PIN, 0);
    delay(duracion_ms);
    return;
  }
  ledcWriteTone(BUZZER_PIN, frecuencia);
  ledcWrite(BUZZER_PIN, 128);  // Volumen al 50% (duty cycle)
  delay(duracion_ms);
  ledcWrite(BUZZER_PIN, 0);    // Apagar
  delay(20);
}

void beepComer() {
  buzzerTono(1200, 80);
  buzzerTono(1700, 80);
}

void beepJugar() {
  buzzerTono(1500, 60);
  buzzerTono(900,  50);
  buzzerTono(1800, 60);
}

void beepDormir() {
  buzzerTono(600, 200);
  buzzerTono(400, 250);
}

void beepGameOver() {
  buzzerTono(300, 400);
  buzzerTono(200, 500);
}

// ---- CARITA Y MENSAJE ----
String obtenerCaraTamagotchi() {
  if (hambre <= 0)
    return "(x_x )";
  else if (hambre < 20)
    return "( º﹃º )";
  else if (felicidad < 20)
    return "(╥﹏╥)";
  else if (energia < 20)
    return "(－_－)";
  else if (estaDormiendo)
    return "(－_－)zzZ";
  else
    return "(ﾉ◕ヮ◕)ﾉ✧";
}

String obtenerMensajeTamagotchi() {
  if (hambre <= 0)    return "GAME OVER";
  if (hambre < 20)    return "Tengo hambre!";
  if (felicidad < 20) return "Estoy triste";
  if (energia < 20)   return "Tengo sueno";
  if (estaDormiendo)  return "ZzZz...";
  return "Estoy bien!";
}

void enviarStatsWebSocket() {
  String cara    = obtenerCaraTamagotchi();
  String mensaje = mensajeAccion != "" ? mensajeAccion : obtenerMensajeTamagotchi();
  String stats =
    "{\"hambre\":"    + String(hambre)    +
    ",\"felicidad\":" + String(felicidad) +
    ",\"energia\":"   + String(energia)   +
    ",\"dormido\":"   + String(estaDormiendo ? "true" : "false") +
    ",\"cara\":\""    + cara    + "\"" +
    ",\"mensaje\":\"" + mensaje + "\"}";
  webSocket.broadcastTXT(stats);
}

void imprimirEstado() {
  Serial.println("----------------------");
  Serial.print("Hambre: ");    Serial.println(hambre);
  Serial.print("Felicidad: "); Serial.println(felicidad);
  Serial.print("Energia: ");   Serial.println(energia);
  Serial.print("Durmiendo: "); Serial.println(estaDormiendo ? "SI" : "NO");
  Serial.println("----------------------");
}

// ========== ACCIONES ==========
void accionAlimentar() {
  if (estaDormiendo || gameOver) return;
  hambre += 15;
  if (hambre > 100) hambre = 100;
  mensajeAccion = "Nam nam!";
  tiempoMensaje = millis();
  beepComer();
  imprimirEstado();
  enviarStatsWebSocket();
}

void accionJugar() {
  if (estaDormiendo || gameOver || energia <= 10) return;
  felicidad += 20;
  energia   -= 10;
  if (felicidad > 100) felicidad = 100;
  mensajeAccion = "A jugar!";
  tiempoMensaje = millis();
  beepJugar();
  imprimirEstado();
  enviarStatsWebSocket();
}

void accionDormir() {
  if (gameOver) return;
  estaDormiendo = !estaDormiendo;
  mensajeAccion = estaDormiendo ? "Zzz..." : "Buenos dias!";
  tiempoMensaje = millis();
  beepDormir();
  imprimirEstado();
  enviarStatsWebSocket();
}

void reiniciarJuego() {
  hambre = 100;
  felicidad = 100;
  energia = 100;
  estaDormiendo = false;
  gameOver = false;
  mensajeAccion = "Revivido!";
  tiempoMensaje = millis();
  buzzerTono(1500, 100);
  buzzerTono(2000, 150);
  imprimirEstado();
  enviarStatsWebSocket();
}

// ========== WEBSOCKET EVENTS ==========
void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_CONNECTED) {
    Serial.printf("[%u] Cliente conectado\n", num);
    enviarStatsWebSocket();
  }
  else if (type == WStype_TEXT) {
    String msg = (char*)payload;
    if (msg == "feed")       accionAlimentar();
    else if (msg == "play")  accionJugar();
    else if (msg == "sleep") accionDormir();
    else if (msg == "reset") reiniciarJuego();
  }
}

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(BTN_ALIMENTAR, INPUT_PULLUP);
  pinMode(BTN_JUGAR,     INPUT_PULLUP);
  pinMode(BTN_DORMIR,    INPUT_PULLUP);

  // Configurar buzzer con LEDC (PWM del ESP32)
  ledcAttach(BUZZER_PIN, 2000, 8);   // canal, freq base, resolucion 8 bits

  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  // Sonido de arranque
  buzzerTono(1000, 100);
  buzzerTono(1500, 100);
  buzzerTono(2000, 150);

  imprimirEstado();
  enviarStatsWebSocket();
}

// ========== LOOP ==========
void loop() {
  webSocket.loop();

  unsigned long tiempoActual = millis();

  // Bajar/subir stats cada cierto tiempo
  if (!gameOver && tiempoActual - tiempoAnterior >= intervalo) {
    tiempoAnterior = tiempoActual;

    if (!estaDormiendo) {
      hambre    -= 5;
      felicidad -= 3;
      energia   -= 2;
    } else {
      energia += 10;
      hambre  -= 2;
      if (energia > 100) energia = 100;
    }

    if (hambre < 0) hambre = 0;
    if (felicidad < 0) felicidad = 0;
    if (energia < 0) energia = 0;

    imprimirEstado();
    enviarStatsWebSocket();
  }

  // Limpiar mensaje de accion
  if (mensajeAccion != "" && (tiempoActual - tiempoMensaje > duracionMensaje)) {
    mensajeAccion = "";
    enviarStatsWebSocket();
  }

  // Botones fisicos con debounce NO bloqueante
  if (tiempoActual - ultimoBoton > debounceDelay) {
    if (digitalRead(BTN_ALIMENTAR) == LOW) {
      accionAlimentar();
      ultimoBoton = tiempoActual;
    }
    else if (digitalRead(BTN_JUGAR) == LOW) {
      accionJugar();
      ultimoBoton = tiempoActual;
    }
    else if (digitalRead(BTN_DORMIR) == LOW) {
      accionDormir();
      ultimoBoton = tiempoActual;
    }
  }

  // Detectar game over UNA sola vez (sin while(1))
  if (hambre <= 0 && !gameOver) {
    gameOver = true;
    Serial.println("GAME OVER");
    beepGameOver();
    mensajeAccion = "GAME OVER - manda 'reset'";
    tiempoMensaje = tiempoActual;
    enviarStatsWebSocket();
  }
}
