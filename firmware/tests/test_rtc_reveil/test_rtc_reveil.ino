/*
 * test_rtc_reveil.ino — Étape 6 : la TimerCam se coupe et se rallume seule grâce au BM8563.
 * À tester SUR BATTERIE, USB débranché (sur USB la carte ne peut pas se couper).
 *
 * Attendu : la LED bleue (G2) clignote 3 fois, la carte se coupe,
 * puis se rallume toute seule ~1 minute plus tard, et recommence.
 */
#include <Wire.h>

#define PIN_HOLD 33   // maintien de l'alimentation (FET4)
#define PIN_LED   2   // LED bleue
#define RTC_ADDR 0x51 // BM8563 sur G12 (SDA) / G14 (SCL)

void rtcWrite(uint8_t reg, uint8_t v) {
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(reg);
    Wire.write(v);
    Wire.endTransmission();
}

uint8_t rtcRead(uint8_t reg) {
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)RTC_ADDR, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0;
}

void setup() {
    pinMode(PIN_HOLD, OUTPUT);
    digitalWrite(PIN_HOLD, HIGH);           // 1. garder la carte allumée
    pinMode(PIN_LED, OUTPUT);
    Serial.begin(115200);
    Wire.begin(12, 14);

    uint8_t cs2 = rtcRead(0x01);            // registre Control/Status 2
    Serial.printf("Réveil : TF=%d (timer) AF=%d (alarme)\n", (cs2 >> 2) & 1, (cs2 >> 3) & 1);

    for (int i = 0; i < 3; i++) {           // 2. signe de vie
        digitalWrite(PIN_LED, HIGH); delay(200);
        digitalWrite(PIN_LED, LOW);  delay(200);
    }

    // 3. Compte à rebours de 1 minute (source 1/60 Hz)
    rtcWrite(0x0E, 0x03);                   // timer arrêté, source 1/60 Hz
    rtcWrite(0x0F, 1);                      // valeur : 1 période = 1 min (la 1re peut être plus courte)
    rtcWrite(0x0E, 0x83);                   // timer démarré (TE = 1)

    // 4. Interruption timer active (TIE = 1) et drapeaux TF/AF effacés.
    //    Sans cet effacement, INT reste à 0, PWR_EN aussi, et la carte ne s'éteint jamais.
    rtcWrite(0x01, 0x01);

    Serial.println("Extinction");
    Serial.flush();
    digitalWrite(PIN_HOLD, LOW);            // 5. couper l'alimentation
    delay(1000);
    Serial.println("Toujours allumée : USB branché ?");
}

void loop() {}
