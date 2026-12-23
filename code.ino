#include <WiFiS3.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <ArduinoJson.h>
#include <time.h>

// --- CONFIGURA TU WIFI ---
const char* ssid = "TU_RED_WIFI";
const char* password = "TU_CONTRASENA";

// Monterrey es UTC-6 (-21600 segundos)
const long utcOffsetInSeconds = -21600;
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", utcOffsetInSeconds, 60000);

// --- SERVIDOR DEL CLIMA (Open-Meteo, coords de Monterrey) ---
const char* weatherHost = "api.open-meteo.com";
const String weatherPath = "/v1/forecast?latitude=25.6866&longitude=-100.3161&current_weather=true";

// --- PINES DE TU DISPLAY ---
const int segA = 9;
const int segB = 2;
const int segC = 3;
const int segD = 5;
const int segE = 6;
const int segF = 8;
const int segG = 7;
const int segDP = 4;

const int dig1 = 10;
const int dig2 = 11;
const int dig3 = 12;
const int dig4 = 13;

// Ánodo común confirmado
const bool CATODO_COMUN = false;

int segmentos[] = {segA, segB, segC, segD, segE, segF, segG, segDP};
int digitos[] = {dig1, dig2, dig3, dig4};
int ON_SEG, OFF_SEG, ON_DIG, OFF_DIG;

// Números 0-9 (A, B, C, D, E, F, G, DP)
byte numeros[10][8] = {
  {1,1,1,1,1,1,0,0}, // 0
  {0,1,1,0,0,0,0,0}, // 1
  {1,1,0,1,1,0,1,0}, // 2
  {1,1,1,1,0,0,1,0}, // 3
  {0,1,1,0,0,1,1,0}, // 4
  {1,0,1,1,0,1,1,0}, // 5
  {1,0,1,1,1,1,1,0}, // 6
  {1,1,1,0,0,0,0,0}, // 7
  {1,1,1,1,1,1,1,0}, // 8
  {1,1,1,1,0,1,1,0}  // 9
};

byte apagado[8]      = {0,0,0,0,0,0,0,0};
byte signoMenos[8]   = {0,0,0,0,0,0,1,0}; // -
byte simboloGrado[8] = {1,1,0,0,0,1,1,0}; // °
byte letraC[8]       = {1,0,0,1,1,1,0,0}; // C

int horaActual = 0;
int minutoActual = 0;
int diaActual = 1;
int mesActual = 1;
int tempActual = 0;
bool climaObtenido = false;

unsigned long ultimaHora = 0;
unsigned long ultimoClima = 0;
unsigned long inicioCiclo = 0;

// Tiempos de pantalla en milisegundos
const unsigned long TIEMPO_HORA  = 5000; // 5 segundos
const unsigned long TIEMPO_CLIMA = 3000; // 3 segundos
const unsigned long TIEMPO_FECHA = 3000; // 3 segundos
const unsigned long CICLO_TOTAL  = TIEMPO_HORA + TIEMPO_CLIMA + TIEMPO_FECHA;

void setup() {
  Serial.begin(9600);

  if (CATODO_COMUN) {
    ON_SEG = HIGH; OFF_SEG = LOW;
    ON_DIG = LOW;  OFF_DIG = HIGH;
  } else {
    ON_SEG = LOW;  OFF_SEG = HIGH;
    ON_DIG = HIGH; OFF_DIG = LOW;
  }

  for (int i = 0; i < 8; i++) {
    pinMode(segmentos[i], OUTPUT);
    digitalWrite(segmentos[i], OFF_SEG);
  }
  for (int i = 0; i < 4; i++) {
    pinMode(digitos[i], OUTPUT);
    digitalWrite(digitos[i], OFF_DIG);
  }

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado");

  timeClient.begin();
  actualizarHoraYFecha();
  actualizarClima();

  ultimaHora = millis();
  ultimoClima = millis();
  inicioCiclo = millis();
}

void loop() {
  unsigned long ahora = millis();

  // Actualizar hora y fecha cada 10 segundos
  if (ahora - ultimaHora >= 10000) {
    actualizarHoraYFecha();
    ultimaHora = ahora;
  }

  // Si aún no logra bajar el clima, reintenta cada 10 seg; si ya lo tiene, cada 15 min
  unsigned long intervaloClima = climaObtenido ? 900000 : 10000;
  if (ahora - ultimoClima >= intervaloClima) {
    actualizarClima();
    ultimoClima = ahora;
  }

  // Alternar entre Hora (5s) -> Clima (3s) -> Fecha (3s)
  unsigned long tiempoEnCiclo = (ahora - inicioCiclo) % CICLO_TOTAL;

  if (tiempoEnCiclo < TIEMPO_HORA) {
    mostrarHora();
  } else if (tiempoEnCiclo < TIEMPO_HORA + TIEMPO_CLIMA) {
    mostrarTemperatura();
  } else {
    mostrarFecha();
  }
}

void mostrarHora() {
  int h = horaActual % 12;
  if (h == 0) h = 12;

  int d1 = h / 10;
  int d2 = h % 10;
  int d3 = minutoActual / 10;
  int d4 = minutoActual % 10;

  bool punto = (millis() / 500) % 2 == 0;

  if (d1 == 0) {
    mostrarPatron(0, apagado, false);
  } else {
    mostrarPatron(0, numeros[d1], false);
  }
  mostrarPatron(1, numeros[d2], punto);
  mostrarPatron(2, numeros[d3], false);
  mostrarPatron(3, numeros[d4], false);
}

void mostrarTemperatura() {
  int t = abs(tempActual);
  int decena = (t / 10) % 10;
  int unidad = t % 10;

  if (tempActual < 0) {
    mostrarPatron(0, signoMenos, false);
    mostrarPatron(1, numeros[unidad], false);
  } else if (decena == 0) {
    mostrarPatron(0, apagado, false);
    mostrarPatron(1, numeros[unidad], false);
  } else {
    mostrarPatron(0, numeros[decena], false);
    mostrarPatron(1, numeros[unidad], false);
  }
  mostrarPatron(2, simboloGrado, false);
  mostrarPatron(3, letraC, false);
}

void mostrarFecha() {
  int d1 = diaActual / 10;
  int d2 = diaActual % 10;
  int m1 = mesActual / 10;
  int m2 = mesActual % 10;

  // Muestra DD.MM con el punto fijo para distinguirlo de la hora
  mostrarPatron(0, numeros[d1], false);
  mostrarPatron(1, numeros[d2], true);
  mostrarPatron(2, numeros[m1], false);
  mostrarPatron(3, numeros[m2], false);
}

void actualizarHoraYFecha() {
  timeClient.update();
  horaActual = timeClient.getHours();
  minutoActual = timeClient.getMinutes();

  // Convertir el tiempo epoch a día y mes
  time_t epochTime = timeClient.getEpochTime();
  struct tm *ptm = gmtime((time_t *)&epochTime);
  diaActual = ptm->tm_mday;
  mesActual = ptm->tm_mon + 1;
}

void actualizarClima() {
  WiFiClient client;
  if (!client.connect(weatherHost, 80)) {
    Serial.println("Error al conectar con Open-Meteo");
    return;
  }

  client.print(String("GET ") + weatherPath + " HTTP/1.1\r\n" +
               "Host: " + weatherHost + "\r\n" +
               "User-Agent: ArduinoUNO-R4\r\n" +
               "Connection: close\r\n\r\n");

  unsigned long timeout = millis();
  while (client.available() == 0) {
    if (millis() - timeout > 5000) {
      Serial.println("Timeout esperando respuesta");
      client.stop();
      return;
    }
  }

  String respuesta = "";
  while (client.connected() || client.available()) {
    if (client.available()) {
      respuesta += client.readString();
    }
  }
  client.stop();

  int inicioJson = respuesta.indexOf('{');
  int finJson = respuesta.lastIndexOf('}');
  if (inicioJson == -1 || finJson == -1 || finJson <= inicioJson) {
    Serial.println("No se encontro JSON en la respuesta");
    return;
  }

  String payload = respuesta.substring(inicioJson, finJson + 1);
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, payload);
  if (!error) {
    float temp = doc["current_weather"]["temperature"];
    tempActual = round(temp);
    climaObtenido = true;
    Serial.print("Temperatura actualizada: ");
    Serial.println(tempActual);
  } else {
    Serial.print("Error JSON: ");
    Serial.println(error.c_str());
  }
}

void apagarTodo() {
  for (int i = 0; i < 4; i++) digitalWrite(digitos[i], OFF_DIG);
  for (int i = 0; i < 8; i++) digitalWrite(segmentos[i], OFF_SEG);
}

void mostrarPatron(int posDigito, byte patron[8], bool encenderPunto) {
  apagarTodo();
  for (int s = 0; s < 7; s++) {
    digitalWrite(segmentos[s], patron[s] ? ON_SEG : OFF_SEG);
  }
  digitalWrite(segmentos[7], encenderPunto ? ON_SEG : OFF_SEG);
  digitalWrite(digitos[posDigito], ON_DIG);
  delay(3);
}
