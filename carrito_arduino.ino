#include "BluetoothSerial.h"
#include <WiFi.h>
#include <WebServer.h>

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth no esta habilitado.
#endif

// --- CONFIGURACIÓN DE TU RED WI-FI (debe ser de 2.4 GHz) ---
const char* ssid = "TP-Link_R";
const char* password = "29288645";

BluetoothSerial SerialBT;
WebServer server(80);

// --- PINES DEL CARRITO 5 ---
const int IN1 = 12;  // amarillo
const int IN2 = 14;  // verde
const int IN3 = 27;  // azul
const int IN4 = 26;  // violeta
const int ENA = 13;  // naranja
const int ENB = 25;  // gris

// Frecuencia PWM a 20kHz y piso mínimo
const int freq = 20000;
const int resolucion = 8;
const int VELOCIDAD_MINIMA = 170;

int velocidadObjetivo = 210;
int velocidadActual = 0;

// Estados del sistema
enum ModoOperacion { MODO_BLUETOOTH, MODO_WIFI };
ModoOperacion modoActual = MODO_BLUETOOTH;

unsigned long ultimoComandoTiempo = 0;
const unsigned long TIMEOUT_SEGURIDAD = 1200;  // Watchdog 1.2 s (solo WiFi)

void setup() {
  Serial.begin(115200);
  Serial.println("\n==========================================");
  Serial.println(" ESP32 CARRO HIBRIDO (BLUETOOTH / WI-FI) ");
  Serial.println("==========================================");

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  ledcAttach(ENA, freq, resolucion);
  ledcAttach(ENB, freq, resolucion);

  detener();
  iniciarBluetooth();
}

void loop() {
  // --- MODO 1: BLUETOOTH (APP INVENTOR) ---
  if (modoActual == MODO_BLUETOOTH) {
    leerBluetooth();

    // Si se pierde la conexión Bluetooth, detener el carrito
    if (!SerialBT.hasClient() && velocidadActual > 0) {
      detener();
    }
  }
  // --- MODO 2: WI-FI (GESTOS / PYTHON) ---
  else if (modoActual == MODO_WIFI) {
    server.handleClient();

    // Watchdog: si dejan de llegar comandos, detener
    if (millis() - ultimoComandoTiempo > TIMEOUT_SEGURIDAD) {
      if (velocidadActual > 0) detener();
    }
  }

  delay(5);
}

// --- LECTURA BLUETOOTH ---
// Acepta formatos como "F:200", "S:0", "W" y dígitos sueltos '1'-'5'
void leerBluetooth() {
  if (!SerialBT.available()) return;

  delay(15);  // dejar que llegue el mensaje completo

  char cmd = 0;
  int valor = -1;
  bool leyendoNumero = false;

  while (SerialBT.available()) {
    char c = SerialBT.read();

    if (c == ':') {
      leyendoNumero = true;
      valor = 0;
      continue;
    }
    if (leyendoNumero && c >= '0' && c <= '9') {
      valor = valor * 10 + (c - '0');
      continue;
    }
    if (c == '\n' || c == '\r' || c == ' ') {
      leyendoNumero = false;
      continue;
    }

    // Llegó una letra o dígito suelto: ejecutar el comando anterior
    if (cmd != 0) {
      ejecutarBT(cmd, valor);
      if (modoActual != MODO_BLUETOOTH) return;
    }
    cmd = c;
    valor = -1;
    leyendoNumero = false;
  }

  if (cmd != 0) ejecutarBT(cmd, valor);
}

void ejecutarBT(char cmd, int valor) {
  ultimoComandoTiempo = millis();

  if (cmd >= 'a' && cmd <= 'z') cmd = cmd - 32;  // a mayúscula

  // Cambiar a Modo Wi-Fi / Gestos
  if (cmd == 'W') {
    cambiarAModoWiFi();
    return;
  }

  // Velocidades preestablecidas 1-5
  if (cmd == '1') velocidadObjetivo = 170;
  else if (cmd == '2') velocidadObjetivo = 190;
  else if (cmd == '3') velocidadObjetivo = 210;
  else if (cmd == '4') velocidadObjetivo = 230;
  else if (cmd == '5') velocidadObjetivo = 255;

  // Velocidad que viene del slider (ej. "F:200")
  if ((cmd == 'F' || cmd == 'B' || cmd == 'L' || cmd == 'R') && valor > 0) {
    velocidadObjetivo = constrain(valor, VELOCIDAD_MINIMA, 255);
  }

  switch (cmd) {
    case 'F': moverAdelante(); break;
    case 'B': moverAtras(); break;
    case 'L': girarIzquierda(); break;
    case 'R': girarDerecha(); break;
    case 'S': detener(); break;
  }
}

// --- GESTIÓN DE MODOS ---
void iniciarBluetooth() {
  modoActual = MODO_BLUETOOTH;
  SerialBT.begin("Carrito_ESP32");
  Serial.println("[MODO] Bluetooth ACTIVO ('Carrito_ESP32'). Listo para App Inventor.");
  ultimoComandoTiempo = millis();
}

void cambiarAModoWiFi() {
  Serial.println("\n[CAMBIO DE MODO] Intentando conectar a Wi-Fi...");
  detener();

  // 1. Notificar a la App por Bluetooth que está conectando
  SerialBT.println("Conectando a Wi-Fi...");

  // 2. Iniciar la conexión Wi-Fi (BT sigue vivo para enviar la IP)
  WiFi.begin(ssid, password);
  Serial.print("Conectando a red Wi-Fi");
  int intentos = 0;
  while (WiFi.status() != WL_CONNECTED && intentos < 20) {
    delay(500);
    Serial.print(".");
    intentos++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    String ipStr = WiFi.localIP().toString();

    Serial.println("\n[OK] Conectado a Wi-Fi exitosamente!");
    Serial.print("[IP DEL CARRITO]: ");
    Serial.println(ipStr);

    // 3. Enviar la IP a la App Inventor por Bluetooth
    SerialBT.print("IP:");
    SerialBT.println(ipStr);
    delay(300);  // pausa para asegurar la transmisión

    // 4. Liberar Bluetooth y configurar el servidor web
    SerialBT.end();

    server.on("/F", []() { procesarWeb('F'); });
    server.on("/B", []() { procesarWeb('B'); });
    server.on("/L", []() { procesarWeb('L'); });
    server.on("/R", []() { procesarWeb('R'); });
    server.on("/S", []() { procesarWeb('S'); });
    server.on("/BT", []() {
      server.send(200, "text/plain", "Volviendo a BT");
      detener();
      WiFi.disconnect(true);
      iniciarBluetooth();
    });

    server.begin();
    modoActual = MODO_WIFI;
    ultimoComandoTiempo = millis();
  } else {
    Serial.println("\n[ERROR] No se pudo conectar a Wi-Fi.");
    SerialBT.println("ERROR_WIFI");
    // Se queda en Bluetooth (no se llegó a cerrar)
  }
}

void procesarWeb(char comando) {
  ultimoComandoTiempo = millis();
  switch (comando) {
    case 'F': moverAdelante(); break;
    case 'B': moverAtras(); break;
    case 'L': girarIzquierda(); break;
    case 'R': girarDerecha(); break;
    case 'S': detener(); break;
  }
  server.send(200, "text/plain", "OK");
}

// --- FUNCIONES DE MOVIMIENTO ---
void aplicarVelocidadProgresiva(int meta) {
  if (meta > 0 && meta < VELOCIDAD_MINIMA) meta = VELOCIDAD_MINIMA;

  while (velocidadActual != meta) {
    if (velocidadActual < meta) {
      velocidadActual += 20;
      if (velocidadActual > meta) velocidadActual = meta;
    } else if (velocidadActual > meta) {
      velocidadActual -= 20;
      if (velocidadActual < meta) velocidadActual = meta;
    }
    ledcWrite(ENA, velocidadActual);
    ledcWrite(ENB, velocidadActual);
    delay(4);
  }
}

void moverAdelante() {
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  aplicarVelocidadProgresiva(velocidadObjetivo);
}

void moverAtras() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  aplicarVelocidadProgresiva(velocidadObjetivo);
}

void girarIzquierda() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  aplicarVelocidadProgresiva(velocidadObjetivo);
}

void girarDerecha() {
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  aplicarVelocidadProgresiva(velocidadObjetivo);
}

void detener() {
  aplicarVelocidadProgresiva(0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}