/*
 * Outil de diagnostic : identifie le GPIO de la LED intégrée.
 *
 * Téléversez ce sketch à la place du programme principal, ouvrez le
 * moniteur série à 115200 bauds, et regardez la carte : chaque GPIO
 * candidat clignote 5 fois, avec son numéro affiché dans la console.
 * Notez le numéro qui fait clignoter LA LED de la carte, puis remettez
 * LED_PIN à cette valeur dans led_server.ino et re-téléversez celui-ci.
 *
 * (Les pins 0, 6-11 et 12 sont exclus : flash / strapping.)
 */

const int pins[] = {2, 4, 5, 8, 9, 10, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33, 47, 48};
const int count = sizeof(pins) / sizeof(pins[0]);

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("=== Scan des GPIO : regardez quelle LED clignote ===");
  for (int i = 0; i < count; i++) {
    Serial.printf("Test du GPIO %d ...\n", pins[i]);
    pinMode(pins[i], OUTPUT);
    for (int j = 0; j < 5; j++) {
      digitalWrite(pins[i], HIGH);
      delay(200);
      digitalWrite(pins[i], LOW);
      delay(200);
    }
    pinMode(pins[i], INPUT);
  }
  Serial.println("=== Scan termine ===");
}

void loop() {}
