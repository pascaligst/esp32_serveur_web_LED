/*
 * Test décisif : la LED du GPIO 2 clignote-t-elle avec le WiFi actif ?
 *
 * Ce sketch démarre le WiFi (même pile que le programme principal), puis
 * fait clignoter la LED du GPIO 2 en continu (1 s allumée / 1 s éteinte).
 *
 * À observer : LA LED BLEUE qui clignotait au démarrage de led_server.
 *   - Elle clignote ici aussi  -> le GPIO 2 fonctionne, le serveur web aussi
 *     (prouvé par vos logs) : la LED "toujours allumée" que vous regardez
 *     est la LED d'alimentation de la carte (non pilotable).
 *   - Elle ne clignote plus dès que le WiFi démarre -> problème carte ;
 *     on déplacera la LED sur un autre GPIO.
 */

#include <WiFi.h>

#define LED_PIN 2
#define LED_ACTIVE_LOW true

const char* WIFI_SSID = "VOTRE_SSID";
const char* WIFI_PASS = "VOTRE_MOT_DE_PASSE";

void setLed(bool on) {
  digitalWrite(LED_PIN, (on ^ LED_ACTIVE_LOW) ? HIGH : LOW);
  Serial.printf("GPIO 2 = %s\n", ((on ^ LED_ACTIVE_LOW) ? "HIGH" : "LOW"));
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  Serial.println("--- Phase 1 : clignotement SANS WiFi (5 fois) ---");
  for (int i = 0; i < 5; i++) {
    setLed(true);
    delay(500);
    setLed(false);
    delay(500);
  }

  Serial.println("--- Phase 2 : demarrage du WiFi ---");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("--- Phase 2 : clignotement AVEC WiFi actif (illimite) ---");
}

void loop() {
  setLed(true);
  delay(1000);
  setLed(false);
  delay(1000);
}
