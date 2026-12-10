/*
 * Test TRANCANT : la LED bleue est-elle sur le GPIO 2 ou sur la ligne TX (UART) ?
 *
 * Principe : les clignotements de la phase 2 s'executent SANS AUCUN message
 * serie. Si la LED bleue reste allumee fixe pendant cette phase, elle est
 * cablee sur la ligne TX (elle suit le trafic serie, pas le GPIO 2).
 * La phase 3 refait clignoter AVEC des messages serie : si la LED "clignote"
 * a nouveau, c'est la demonstration qu'elle suit le port serie.
 *
 * A regler : WIFI_SSID / WIFI_PASS.
 */

#include <WiFi.h>

#define LED_PIN 2
#define LED_ACTIVE_LOW true

const char* WIFI_SSID = "VOTRE_SSID";
const char* WIFI_PASS = "VOTRE_MOT_DE_PASSE";

void rawWrite(bool on) {
  digitalWrite(LED_PIN, (on ^ LED_ACTIVE_LOW) ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  rawWrite(false);

  Serial.println();
  Serial.println("=== PHASE 1 (5 s) : silence serie total. ===");
  Serial.println("Observez la LED bleue : allumee fixe = LED TX, eteinte = LED GPIO 2.");
  Serial.flush();
  delay(5000);

  Serial.println("=== PHASE 2 : 3 clignotements GPIO 2, sans aucun log pendant. ===");
  Serial.println("Comptez les clignotements sur la LED bleue...");
  Serial.flush();
  delay(1500);
  for (int i = 0; i < 3; i++) {
    rawWrite(true);
    delay(700);
    rawWrite(false);
    delay(700);
  }
  delay(1000);
  Serial.println("PHASE 2 TERMINEE. La LED bleue a-t-elle clignote 3 fois lentement ?");
  Serial.println("  - NON (restee allumee fixe) -> c'est la LED TX : le GPIO 2 n'a pas de LED sur cette carte.");
  Serial.println("  - OUI -> le GPIO 2 pilote bien cette LED.");

  Serial.println("=== PHASE 3 : 3 clignotements AVEC log serie a chaque changement. ===");
  for (int i = 0; i < 3; i++) {
    rawWrite(true);
    Serial.println(">>> GPIO 2 = LOW (led 'on')");
    delay(700);
    rawWrite(false);
    Serial.println(">>> GPIO 2 = HIGH (led 'off')");
    delay(700);
  }
  Serial.println("=== COMPARAISON : si la LED ne clignote qu'en phase 3, elle suit le port serie. ===");

  Serial.println("=== PHASE 4 : demarrage WiFi puis clignotement continu. ===");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
}

void loop() {
  rawWrite(true);
  Serial.println("[blink] on");
  delay(1000);
  rawWrite(false);
  Serial.println("[blink] off");
  delay(1000);
}
