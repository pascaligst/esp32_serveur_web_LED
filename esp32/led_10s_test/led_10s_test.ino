/*
 * TEST 10 SECONDES - arbitre definitif du GPIO 2.
 *
 * Aucun WiFi. Aucun message serie pendant les phases (silence total).
 * Cycle repete 3 fois :
 *   - LED FORCUREMENT ALLUMEE pendant 10 s
 *   - LED FORCUREMENT ETEINTE pendant 10 s
 *
 * Regardez UNIQUEMENT la LED bleue pres des boutons EN/BOOT :
 *   - Elle suit les phases 10 s  -> le GPIO 2 pilote bien cette LED :
 *     le materiel est sain, le probleme est ailleurs (et on saura ou chercher).
 *   - Elle reste dans le meme etat pendant tout le test -> cette LED
 *     n'est PAS reliee au GPIO 2 (malgre le scan precedent), et il faudra
 *     la cabler sur un autre GPIO ou identifier le vrai pin.
 *
 * Le moniteur serie n'affiche que le debut et la fin de chaque phase,
 * jamais pendant : aucune LED "TX" ne peut fausser l'observation.
 */

#define LED_PIN 2
#define LED_ACTIVE_LOW false

void rawWrite(bool on) {
  digitalWrite(LED_PIN, (on ^ LED_ACTIVE_LOW) ? HIGH : LOW);
}

void phase(const char* label, bool on) {
  Serial.print(">>> DEBUT : LED ");
  Serial.print(label);
  Serial.println(" pendant 10 s --- silence serie ---");
  Serial.flush();
  rawWrite(on);
  delay(10000);
  Serial.print("<<< FIN : LED ");
  Serial.println(label);
  Serial.flush();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  rawWrite(false);
  delay(2000);

  Serial.println();
  Serial.println("===== TEST 10 SECONDES x3 - regardez la LED bleue (EN/BOOT) =====");
  for (int cycle = 1; cycle <= 3; cycle++) {
    Serial.printf("--- CYCLE %d ---\n", cycle);
    phase("ALLUMEE (10 s)", true);
    phase("ETEINTE (10 s)", false);
  }
  Serial.println("===== TEST TERMINE =====");
  Serial.println("La LED a-t-elle suivi les phases de 10 s ? Repondez a l'assistant.");
}

void loop() {
  rawWrite(true);
  delay(500);
  rawWrite(false);
  delay(500);
}
