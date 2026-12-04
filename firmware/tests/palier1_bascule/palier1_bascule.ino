/*
 * palier1_bascule.ino — Palier 1 : la TimerCam pilote la bascule 2 du CD4013.
 *
 * Branchement : TimerCam sur USB.
 *   Grove G13 -> 16j (SET2 = BLOCAGE)    Grove G4 -> 14j (RESET2 = RÉARMEMENT)
 *   Grove GND -> rail −                  Grove « 5V » : NON branché
 *   Pull-down 2,2 kΩ : 16i -> rail − et 14i -> rail −
 *   Fils manuels 14j/16j vers le rail − retirés.
 *
 * Moniteur série à 115200 bauds :
 *   b = bloquer   r = réarmer   a = mode automatique (alterne toutes les 5 s)
 *
 * Attendu : LED témoin et tension en 12h suivent les commandes
 *   bloqué  -> 12h = 0 V, la main ne fait rien
 *   réarmé  -> 12h = tension LiPo, la main allume la LED
 */
#define PIN_BLOCK 13   // G13 -> SET2
#define PIN_REARM  4   // G4  -> RESET2

bool autoMode = true;
bool blocked = false;
uint32_t lastToggle = 0;

void pulse(uint8_t pin) {
    digitalWrite(pin, HIGH);
    delayMicroseconds(10);                // largeur mini datasheet : 180 ns
    digitalWrite(pin, LOW);
}

void block() {
    pulse(PIN_BLOCK);
    blocked = true;
    Serial.println("BLOQUÉ  : 12h doit être à 0 V, la main ne doit rien allumer");
}

void rearm() {
    pulse(PIN_REARM);
    blocked = false;
    Serial.println("RÉARMÉ  : 12h doit être à la tension LiPo, la main allume la LED");
}

void setup() {
    pinMode(33, OUTPUT);                  // maintien de l'alimentation (utile sur batterie)
    digitalWrite(33, HIGH);
    pinMode(PIN_BLOCK, OUTPUT);  digitalWrite(PIN_BLOCK, LOW);
    pinMode(PIN_REARM, OUTPUT);  digitalWrite(PIN_REARM, LOW);
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== Palier 1 : pilotage de la bascule ===");
    Serial.println("b = bloquer, r = réarmer, a = automatique (5 s)");
    rearm();
    lastToggle = millis();
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();
        if (c == 'b') { autoMode = false; block(); }
        if (c == 'r') { autoMode = false; rearm(); }
        if (c == 'a') { autoMode = true;  Serial.println("Mode automatique"); }
    }
    if (autoMode && millis() - lastToggle >= 5000) {
        lastToggle = millis();
        if (blocked) rearm(); else block();
    }
}
