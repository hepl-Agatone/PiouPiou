/*
 * palier3_cycle.ino — Palier 3 : cycle complet SANS Wi-Fi ni caméra.
 * Vérifie toute la logique de réveil V4 sur batterie, avec la LED bleue (G2) comme témoin.
 *
 * Câblage : breadboard V4 + TimerCam, fil soudé USER_SWC -> 23c (drain IRLZ44N),
 *   Grove G13 (jaune) -> 16j, G4 (blanc) -> 14j, GND (noir) -> rail −, rouge non branché,
 *   pull-down 2,2 kΩ en 16i et 14i, LED témoin retirée, une seule LiPo (rails + connecteur TimerCam).
 *   USB DÉBRANCHÉ pendant le test.
 *
 * Code de clignotement de la LED bleue à chaque réveil :
 *   1 clignotement  = réveil par le PIR (séquence A : « photo » simulée, PIR bloqué, délai lancé)
 *   2 clignotements = fin du délai (séquence B : PIR réarmé)
 *   3 clignotements = heartbeat (séquence C, ~3 min après le 1er réveil, puis toutes les heures)
 *   clignotement rapide long = la carte ne se coupe pas (USB branché ?)
 */
#include <Wire.h>
#include <Preferences.h>

#define PIN_HOLD     33
#define PIN_LED       2
#define PIN_RTC_INT  37   // 0 = la RTC a allumé la carte
#define PIN_BLOCK    13   // G13 -> SET2
#define PIN_REARM     4   // G4  -> RESET2 (+ LED IR plus tard)
#define RTC_ADDR   0x51

const uint8_t COOLDOWN_MIN = 2;   // test : 1 à 2 min (firmware : 6 -> 5 à 6 min)
const uint8_t HB_OFFSET_MIN = 3;  // heartbeat de test : 3 min après le premier réveil PIR

RTC_DATA_ATTR uint8_t aliveCount = 0;   // gardé seulement à travers ESP.restart()
Preferences prefs;

uint8_t rtcRead(uint8_t reg) {
    Wire.beginTransmission(RTC_ADDR); Wire.write(reg); Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)RTC_ADDR, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0;
}
void rtcWrite(uint8_t reg, uint8_t v) {
    Wire.beginTransmission(RTC_ADDR); Wire.write(reg); Wire.write(v); Wire.endTransmission();
}
uint8_t bcd(uint8_t v)   { return ((v / 10) << 4) | (v % 10); }
uint8_t unbcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }

void blink(int n, int ms = 250) {
    for (int i = 0; i < n; i++) {
        digitalWrite(PIN_LED, HIGH); delay(ms);
        digitalWrite(PIN_LED, LOW);  delay(ms);
    }
}
void pulse(uint8_t pin) { digitalWrite(pin, HIGH); delayMicroseconds(10); digitalWrite(pin, LOW); }

bool timerRunning() { return rtcRead(0x0E) & 0x80; }   // TE = 1 : délai en cours

void startCooldown() {
    rtcWrite(0x0E, 0x03);            // timer arrêté, source 1/60 Hz
    rtcWrite(0x0F, COOLDOWN_MIN);
    rtcWrite(0x0E, 0x83);            // timer démarré
}
void stopCooldown() { rtcWrite(0x0E, 0x03); }

void armHeartbeatIfNeeded() {
    prefs.begin("palier3", false);
    bool done = prefs.getBool("hb", false);
    if (!done) {                       // une seule fois après le téléversement
        prefs.putBool("hb", true);
        uint8_t m = (unbcd(rtcRead(0x03) & 0x7F) + HB_OFFSET_MIN) % 60;
        rtcWrite(0x09, bcd(m));       // minute active
        rtcWrite(0x0A, 0x80);         // heure ignorée -> toutes les heures à cette minute
        rtcWrite(0x0B, 0x80);
        rtcWrite(0x0C, 0x80);
        Serial.printf("Heartbeat programmé à la minute %u\n", m);
    }
    prefs.end();
}

void shutdown() {
    bool timer = timerRunning();
    rtcWrite(0x01, 0x02 | (timer ? 0x01 : 0x00));   // AIE (+ TIE si délai), efface AF et TF
    Serial.println("G33 = 0 : extinction");
    Serial.flush();
    digitalWrite(PIN_HOLD, LOW);
    delay(500);
    // Toujours alimentée : bouton tenu (PIR + bascule armée) ou USB
    if (++aliveCount <= 2) { Serial.println("Toujours alimentée -> redémarrage"); ESP.restart(); }
    while (true) blink(1, 60);         // USB branché : clignotement rapide permanent
}

void setup() {
    pinMode(PIN_HOLD, OUTPUT); digitalWrite(PIN_HOLD, HIGH);   // 1re action : maintien
    pinMode(PIN_BLOCK, OUTPUT); digitalWrite(PIN_BLOCK, LOW);
    pinMode(PIN_REARM, OUTPUT); digitalWrite(PIN_REARM, LOW);
    pinMode(PIN_LED, OUTPUT);
    pinMode(PIN_RTC_INT, INPUT);
    Serial.begin(115200);
    Wire.begin(12, 14);

    bool rtcWake = digitalRead(PIN_RTC_INT) == LOW;
    uint8_t cs2 = rtcRead(0x01);
    bool tf = cs2 & 0x04, af = cs2 & 0x08;
    Serial.printf("\nRéveil : G37=%s TF=%d AF=%d\n", rtcWake ? "RTC" : "PIR/bouton", tf, af);

    if (tf) {                                  // B : fin du délai
        stopCooldown();
        pulse(PIN_REARM);                      // PIR réarmé
        Serial.println("Séquence B : PIR réarmé");
        blink(2);
    }
    if (af) {                                  // C : heartbeat
        Serial.println("Séquence C : heartbeat");
        if (!timerRunning()) pulse(PIN_REARM); // réarmement de sécurité hors délai
        blink(3);
    }
    if (!tf && !af) {                          // A : PIR ou bouton PWR
        pulse(PIN_BLOCK);                      // PIR bloqué, faux appui relâché
        Serial.println("Séquence A : PIR bloqué, photo simulée");
        blink(1, 400);
        digitalWrite(PIN_REARM, HIGH);         // simule la LED IR pendant la photo (réarme la bascule)
        delay(300);
        digitalWrite(PIN_REARM, LOW);
        pulse(PIN_BLOCK);                      // rebloque après la « photo »
        startCooldown();
        armHeartbeatIfNeeded();
        Serial.printf("Délai lancé : %u min\n", COOLDOWN_MIN);
    }
    shutdown();
}

void loop() {}
