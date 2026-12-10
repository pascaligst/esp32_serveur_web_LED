/*
 * ESP32 - Provisioning WiFi + Serveur web de contrôle LED
 *
 * Fonctionnement :
 *  1. Au démarrage, l'ESP32 tente de se connecter au réseau mémorisé (NVS).
 *  2. Si aucun réseau ou échec : il crée un point d'accès "ESP32-Setup" (mot de passe 12345678)
 *     et sert une page de configuration sur http://192.168.4.1
 *  3. L'application Android (ou un navigateur) envoie SSID + mot de passe en POST /configure.
 *  4. L'ESP32 se connecte au réseau en mode AP+STA et renvoie son adresse IP en JSON.
 *  5. Le serveur sert alors une page de contrôle de la LED (GET /led?state=on|off, GET /status).
 *
 * Carte : ESP32 Dev Module (LED intégrée sur GPIO 2 pour la plupart des cartes).
 *
 * ADAPTATION À VOTRE CARTE — deux réglages ci-dessous :
 *  - LED_PIN : GPIO de la LED intégrée.
 *      ESP32 DevKit v1 (WROOM-32) : 2
 *      ESP32-C3 Super Mini : 8
 *      ESP32-S3 DevKitC-1 : 47 ou 48 selon la révision
 *      (sinon brancher une LED + résistance 220 Ω sur un GPIO libre, ex. 5)
 *  - LED_ACTIVE_LOW : mettre true si la LED s'allume quand le GPIO est à LOW
 *      (cas des cartes où la LED est câblée entre 3V3 et le GPIO, ex. C3 Super Mini).
 *      Test simple : au démarrage la LED doit s'éteindre 1 s puis clignoter.
 */

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>

#define LED_PIN 2
// NodeMCU-32S : LED bleue cablée GPIO 2 -> résistance -> LED -> GND (active haute).
#define LED_ACTIVE_LOW false

const char* AP_SSID = "ESP32-Setup";
const char* AP_PASS = "12345678";

WebServer server(80);
Preferences prefs;

String staSSID = "";
String staPass = "";
bool ledState = false;

void setLed(bool on) {
  ledState = on;
  digitalWrite(LED_PIN, (on ^ LED_ACTIVE_LOW) ? HIGH : LOW);
  Serial.printf("LED %s (GPIO %d = %s)\n", on ? "ALLUMEE" : "ETEINTE", LED_PIN,
                ((on ^ LED_ACTIVE_LOW) ? "HIGH" : "LOW"));
}

/* ---------------------------- Pages HTML ---------------------------- */

const char PAGE_SETUP[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 - Configuration</title>
<style>
 body{font-family:sans-serif;background:#12141a;color:#eee;display:flex;justify-content:center;padding-top:8vh}
 form{background:#1d2130;padding:24px;border-radius:12px;min-width:280px}
 h2{margin-top:0;text-align:center}
 input{width:100%;padding:10px;margin:8px 0;box-sizing:border-box;border-radius:6px;border:1px solid #444;background:#0f1117;color:#eee}
 button{width:100%;padding:12px;margin-top:10px;border:0;border-radius:6px;background:#3b82f6;color:#fff;font-size:16px}
 p{font-size:13px;color:#9aa}
</style>
</head>
<body>
<form action="/configure" method="POST">
  <h2>Configuration WiFi</h2>
  <input name="ssid" placeholder="Nom du reseau (SSID)" required>
  <input name="pass" type="password" placeholder="Mot de passe WiFi">
  <button type="submit">Connecter</button>
  <p>Les identifiants sont enregistres dans la memoire de l'ESP32.</p>
</form>
</body>
</html>
)rawliteral";

const char PAGE_CONTROL[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 - Controle LED</title>
<style>
 body{font-family:sans-serif;background:#12141a;color:#eee;display:flex;flex-direction:column;align-items:center;padding-top:8vh}
 h2{margin-bottom:4px}
 .card{background:#1d2130;padding:24px;border-radius:12px;margin-top:16px;text-align:center;min-width:260px}
 #dot{width:64px;height:64px;border-radius:50%;background:#333;margin:12px auto;transition:background .2s}
 button{padding:12px 26px;margin:6px;border:0;border-radius:6px;font-size:15px;color:#fff}
 #on{background:#22c55e}#off{background:#ef4444}
 #ip{color:#9aa;font-size:13px}
</style>
</head>
<body>
<h2>Controle de la LED</h2>
<div id="ip"></div>
<div class="card">
  <div id="dot"></div>
  <button id="on" onclick="setLed('on')">Allumer</button>
  <button id="off" onclick="setLed('off')">Eteindre</button>
  <button id="test" onclick="blinkTest()" style="background:#64748b">Test clignotement</button>
  <p id="msg" style="color:#9aa;font-size:13px;min-height:18px"></p>
</div>
<script>
function refresh(){
  fetch('/status').then(r=>r.json()).then(s=>{
    document.getElementById('dot').style.background = s.led ? '#22c55e' : '#333';
    document.getElementById('ip').textContent = 'IP : ' + s.ip + ' | GPIO2 reel : ' + (s.pin ? 'HIGH' : 'LOW');
  });
}
function setLed(v){
  fetch('/led?state='+v)
    .then(r=>r.json()).then(refresh)
    .catch(()=>{ document.getElementById('msg').textContent = 'Requete echouee : la commande n a pas atteint l ESP32'; });
}
function blinkTest(){
  document.getElementById('msg').textContent = 'Test en cours : la LED doit clignoter 5 fois...';
  fetch('/ledtest').then(r=>r.json()).then(s=>{
    document.getElementById('msg').textContent = 'Test termine. La LED a-t-elle clignote ?';
    refresh();
  }).catch(()=>{ document.getElementById('msg').textContent = 'Requete echouee'; });
}
refresh();
</script>
</body>
</html>
)rawliteral";

/* ---------------------------- Handlers HTTP ---------------------------- */

void logRequest() {
  Serial.printf("[%s] %s %s\n",
                server.client().remoteIP().toString().c_str(),
                server.method() == HTTP_GET ? "GET" : "POST",
                server.uri().c_str());
}

void handleSetupPage() {
  logRequest();
  server.send_P(200, "text/html", PAGE_SETUP);
}

void handleControlPage() {
  logRequest();
  server.send_P(200, "text/html", PAGE_CONTROL);
}

void handleLedTest() {
  logRequest();
  bool initial = ledState;
  for (int i = 0; i < 5; i++) {
    setLed(true);
    delay(250);
    setLed(false);
    delay(250);
  }
  setLed(initial);
  sendJson(200, "{\"ok\":true,\"message\":\"test effectue\"}");
}

void sendJson(int code, const String& body) {
  server.send(code, "application/json", body);
}

void handleConfigure() {
  logRequest();
  String ssid = server.arg("ssid");
  String pass = server.arg("pass");

  if (ssid.length() == 0) {
    sendJson(400, "{\"ok\":false,\"error\":\"ssid manquant\"}");
    return;
  }

  sendJson(200, "{\"ok\":true,\"message\":\"Connexion en cours...\"}");
  delay(200);

  // Déconnexion du mode STA précédent puis tentative de connexion.
  WiFi.disconnect(false, true);
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());

  Serial.printf("Tentative de connexion a \"%s\"", ssid.c_str());
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    staSSID = ssid;
    staPass = pass;
    prefs.begin("wifi", false);
    prefs.putString("ssid", staSSID);
    prefs.putString("pass", staPass);
    prefs.end();
    Serial.printf("Connecte ! IP : %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("Echec de connexion, retour au mode configuration.");
    WiFi.disconnect();
    WiFi.softAP(AP_SSID, AP_PASS);
  }
}

void handleLed() {
  logRequest();
  String state = server.arg("state");
  if (state == "on") setLed(true);
  else if (state == "off") setLed(false);
  else { sendJson(400, "{\"ok\":false,\"error\":\"state attendu: on|off\"}"); return; }
  sendJson(200, String("{\"ok\":true,\"led\":") + (ledState ? "true" : "false") + "}");
}

void handleStatus() {
  logRequest();
  String ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  int level = digitalRead(LED_PIN);
  sendJson(200, String("{\"led\":") + (ledState ? "true" : "false") +
                 ",\"pin\":" + level +
                 ",\"ip\":\"" + ip + "\"" +
                 ",\"ssid\":\"" + staSSID + "\"" +
                 ",\"connected\":" + (WiFi.status() == WL_CONNECTED ? "true" : "false") + "}");
}

void startServer() {
  server.on("/", HTTP_GET, handleControlPage);
  server.on("/setup", HTTP_GET, handleSetupPage);
  server.on("/configure", HTTP_POST, handleConfigure);
  server.on("/led", HTTP_GET, handleLed);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/ledtest", HTTP_GET, handleLedTest);
  server.onNotFound([]() {
    logRequest();
    server.send(404, "text/plain", "Introuvable");
  });
  server.begin();
  Serial.println("Serveur HTTP demarre sur le port 80");
}

/* ---------------------------- Setup / Loop ---------------------------- */

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  setLed(false);

  // Test visuel au démarrage : la LED intégrée doit clignoter.
  // Si elle ne bouge pas, ajustez LED_PIN / LED_ACTIVE_LOW ci-dessus.
  for (int i = 0; i < 3; i++) {
    setLed(true);
    delay(300);
    setLed(false);
    delay(300);
  }

  prefs.begin("wifi", true);
  staSSID = prefs.getString("ssid", "");
  staPass = prefs.getString("pass", "");
  prefs.end();

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.printf("Point d'acces \"%s\" actif, IP : %s\n", AP_SSID, WiFi.softAPIP().toString().c_str());

  if (staSSID.length() > 0) {
    Serial.printf("Connexion au reseau memorise \"%s\"...\n", staSSID.c_str());
    WiFi.begin(staSSID.c_str(), staPass.c_str());
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
      delay(250);
      Serial.print(".");
    }
    Serial.println();
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("Connecte ! IP locale : %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("Pas de connexion WiFi. Ouvrez http://192.168.4.1/setup pour configurer.");
  }

  if (MDNS.begin("esp32-led")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS actif : http://esp32-led.local");
  }

  startServer();
}

void loop() {
  server.handleClient();

  // Reconnexion automatique si le lien WiFi tombe.
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 5000) {
    lastCheck = millis();
    if (staSSID.length() > 0 && WiFi.status() != WL_CONNECTED) {
      WiFi.begin(staSSID.c_str(), staPass.c_str());
    }
  }
}
