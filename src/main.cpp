/***************************************************************************************
//
//                         L o L i n   3 2   A c c e s s   P o i n t  
//            SPIFFS (  S erial P eripheral I nterface F lash F ile S ystem   )
//                              oder LittleFS (kleines Filsystem)
//
//                                                                      қuran feb 2026
***************************************************************************************/

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
//#include <SPIFFS.h>   ...  Derzeit auf LittleFS umgestellt... 
#include <LittleFS.h>

#define LED 5

const char* ssid = "LoLin32AP SPIFFS";
const char* pw   = "";                 // leer = offen, sonst zB "123456789"

IPAddress lclIP(192,168,2,219);
IPAddress gateway(192,168,2,1);
IPAddress subnet(255,255,255,0);

WebServer server(80);

String ledStatus = "off";              // "on" oder "off"

// --- Hilfsfunktionen ---------------------------------------------------------

static void sendFile(const char* path, const char* contentType)
{
/*  if (!SPIFFS.exists(path)) 
  {
    server.send(404, "text/plain", "File not found: " + String(path));
    return;
  }

  File f = SPIFFS.open(path, "r");
*/

  if (!LittleFS.exists(path)) 
  {
    server.send(404, "text/plain", "File not found: " + String(path));
    return;
  }

  File f = LittleFS.open(path, "r");

  if (!f) {
    server.send(500, "text/plain", "Failed to open: " + String(path));
    return;
  }

  server.streamFile(f, contentType);
  f.close();
}

static void redirectToRoot()
{
  server.sendHeader("Location", "/");
  server.send(303); // See Other
  Serial.println("redirectToRoot");
}

// --- HTTP Handler ------------------------------------------------------------

void handleRoot()
{
  sendFile("/index.html", "text/html; charset=utf-8");
  Serial.println("handle Root");

}

void handleCSS()
{
  sendFile("/style.css", "text/css; charset=utf-8");
  Serial.println("handle css");
}

void handleLedOn()   // wie bei dir: LOW = LED an
{
  digitalWrite(LED, LOW);
  ledStatus = "on";
  Serial.println("on");
  redirectToRoot();
}

void handleLedOff()  // HIGH = LED aus
{
  digitalWrite(LED, HIGH);
  ledStatus = "off";
  Serial.println("off");
  redirectToRoot();
}

// Status für die Webseite (JS)
void handleStatus()
{
  int sec = (millis() / 1000) % 60;
  int min = (millis() / (1000 * 60)) % 60;

  Serial.println("handle Status");


  // kleines JSON
  String json = "{";
  json += "\"led\":\"" + ledStatus + "\",";
  json += "\"min\":" + String(min) + ",";
  json += "\"sec\":" + String(sec);
  json += "}";

  server.send(200, "application/json; charset=utf-8", json);
}

void handleNotFound()
{
  server.send(404, "text/plain", "404 - Not found");
  Serial.println("handle Not Found");

}

// --- Setup / Loop ------------------------------------------------------------

void setup()
{
  Serial.begin(115200);
  
  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH); // LED aus (bei dir: on = LOW)

  Serial.println("start: LoLin 32 Access Point! now !");

  // AP starten
  WiFi.softAP(ssid, pw, 1, 0, 5); // Kanal 1, sichtbar, max 5 Clients
  delay(300);

  WiFi.softAPConfig(lclIP, gateway, subnet);

  Serial.print("AP IP-Adresse: ");
  Serial.println(lclIP);

  // SPIFFS mounten
/*  if (!SPIFFS.begin(true)) {
    Serial.println("SPIFFS mount failed!");
  } else {
    Serial.println("SPIFFS mounted.");
  }
*/
  // Little FS:
  if (!LittleFS.begin(true)) {
     Serial.println("LittleFS mount failed!");
  } else {
    Serial.println("LittleFS mounted.");
  }

  // Routen   
  server.on("/", HTTP_GET, handleRoot);

  // oder mit Lambdafunktion:
  // server.on("/", HTTP_GET, [](){
  // sendFile("/index.html", "text/html; charset=utf-8");
  // Serial.println("handle Root");
  //                              });


  server.on("/style.css", HTTP_GET, handleCSS);

  // wie bei dir: /L = LED an, /H = LED aus
  server.on("/L", HTTP_GET, handleLedOn);
  server.on("/H", HTTP_GET, handleLedOff);

  // Status endpoint fürs HTML
  server.on("/status", HTTP_GET, handleStatus);

  server.onNotFound(handleNotFound);

  server.begin();
  Serial.println("Server startet");
}

void loop()
{
  server.handleClient();
  delay(1);
}