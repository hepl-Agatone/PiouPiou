/*
 * nichoir_firmware.ino — Nichoir connecté, M5Stack TimerCam (ESP32 + OV3660)
 *
 * Matériel (schéma de câblage V2) :
 *   - PIR -> CLK1 du CD4013 ; Q1 -> Q1 (2N7000) = faux appui sur le bouton PWR
 *   - Q2 (bascule 2) -> RESET1 : quand Q2 = 1, le PIR est bloqué
 *   - G13 -> SET2   : impulsion = PIR bloqué + faux appui relâché
 *   - G4  -> RESET2 : impulsion = PIR réarmé ; G4 commande aussi la LED IR (IRLZ44N)
 *   - G33 = maintien de l'alimentation, G38 = mesure batterie (VBAT / 1,51)
 *   - RTC BM8563 (I2C G12/G14) : compte à rebours = fin du délai de 5 min,
 *                                alarme quotidienne = heartbeat
 *
 * Chaque réveil exécute UNE séquence dans setup(), puis coupe l'alimentation.
 * loop() n'est jamais atteinte.
 *
 *   Cause du réveil (registre 0x01 du BM8563) :
 *     aucun drapeau -> A : PIR (ou bouton PWR)  -> photo + délai de 5 min
 *     TF = 1        -> B : fin du délai         -> réarmement du PIR
 *     AF = 1        -> C : heartbeat quotidien  -> niveau batterie
 *
 * Économies d'énergie (voir docs/bilan_energetique.md) :
 *   - Wi-Fi lancé AVANT la photo : la connexion se fait pendant la capture
 *   - reconnexion rapide : canal + BSSID du routeur mémorisés en NVS, IP fixe optionnelle
 *   - délai entre photos allongé quand la batterie baisse
 *   - G37 lit la sortie INT de la RTC : réveil RTC ou PIR sans attendre l'I2C
 *
 * Bibliothèques : PubSubClient (Nick O'Leary), WiFiManager (tzapu).
 * La caméra et la RTC sont pilotées directement (esp_camera + Wire),
 * sans la bibliothèque M5, pour contrôler les registres de la RTC.
 */
#include <WiFi.h>
#include <Wire.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <WiFiManager.h>
#include <ESPmDNS.h>
#include "esp_camera.h"
#include "time.h"

// ------------------------------------------------------------- broches
#define PIN_HOLD      33   // maintien de l'alimentation (FET4)
#define PIN_RTC_INT   37   // RTC_ALM : 0 = la RTC a allumé la carte (D4 isole le bouton)
#define PIN_BAT_ADC   38   // pont diviseur VBAT / 1,51
#define PIN_BLOCK      4   // G4 (fil blanc de TON câble) -> SET2 du CD4013 (mesuré le 18/12)
#define PIN_REARM_IR  13   // G13 (fil jaune de TON câble) -> RESET2 + grille de l'IRLZ44N (LED IR)
#define RTC_SDA       12
#define RTC_SCL       14
#define RTC_ADDR    0x51

// ------------------------------------------------------------- réglages
const uint16_t MQTT_PORT       = 1883;
const char*    PI_HOSTNAME     = "PiouPiou";   // nom du Pi (mDNS) : retrouve le broker si son IP a changé
char           brokerIp[16]    = "";
// Délai entre photos (timer 1/60 Hz : la 1re période peut être plus courte, d'où +1 min).
// Allongé quand la batterie baisse : moins de photos, mais le nichoir tient plus longtemps.
uint8_t cooldownMin(uint8_t pct) {
    if (pct > 50) return 6;    // 5 à 6 min (cahier des charges : au moins 5 min)
    if (pct > 20) return 11;   // 10 à 11 min
    return 31;                 // 30 à 31 min
}
const uint8_t  HB_HOUR         = 12;     // heure du heartbeat quotidien (heure locale)
const uint8_t  HB_MIN          = 0;
const float    BAT_DIV         = 1.51f;  // à calibrer avec le multimètre
const float    BAT_LOW_V       = 3.30f;  // sous ce seuil : pas de photo (CD4013 garanti >= 3 V)
const uint32_t WIFI_TIMEOUT_MS = 8000;
const uint32_t WIFI_FAST_MS    = 3000;   // essai rapide avec canal + BSSID mémorisés
const size_t   CHUNK_SIZE      = 8192;   // gros blocs : moins d'allers-retours TCP
const char*    TZ_INFO         = "CET-1CEST,M3.5.0,M10.5.0/3";  // Belgique

// ------------------------------------------------------------- BM8563 (registres PCF8563)
#define REG_CS2    0x01
#define REG_SEC    0x02
#define REG_ALM_MIN 0x09
#define REG_TMR_CTL 0x0E
#define REG_TMR_VAL 0x0F
#define CS2_TIE 0x01
#define CS2_AIE 0x02
#define CS2_TF  0x04
#define CS2_AF  0x08

// ---- PROFILAGE : temps de chaque étape (ms depuis le démarrage de setup) ----
uint32_t tSetup, tCam, tCap, tWifi, tNtp, tMqtt, tEvt, tPhoto;
bool ntpDone = false;
#define MARK(v) (v = millis())

RTC_DATA_ATTR uint8_t aliveCount = 0;   // perdu à chaque vraie coupure d'alimentation

Preferences  prefs;
WiFiClient   net;
PubSubClient mqtt(net);
String       devId;
char         mqttHost[40] = "192.168.2.25";   // IP du Raspberry Pi (modifiable dans le portail)
char         staticIp[16] = "";          // vide = DHCP
char         gatewayIp[16] = "";
uint8_t      battPct = 100;

// ============================================================= RTC
static uint8_t bcd(uint8_t v)   { return ((v / 10) << 4) | (v % 10); }

uint8_t rtcRead(uint8_t reg) {
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)RTC_ADDR, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0;
}

void rtcWrite(uint8_t reg, uint8_t v) {
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(reg);
    Wire.write(v);
    Wire.endTransmission();
}

bool rtcTimeValid() { return !(rtcRead(REG_SEC) & 0x80); }   // bit VL

void rtcSetTime(const tm& t) {
    rtcWrite(0x00, 0x00);                       // horloge en marche
    rtcWrite(0x02, bcd(t.tm_sec));              // efface aussi VL
    rtcWrite(0x03, bcd(t.tm_min));
    rtcWrite(0x04, bcd(t.tm_hour));
    rtcWrite(0x05, bcd(t.tm_mday));
    rtcWrite(0x06, t.tm_wday);
    rtcWrite(0x07, bcd(t.tm_mon + 1));
    rtcWrite(0x08, bcd(t.tm_year % 100));
}

// Alarme quotidienne : minute + heure actives, jour et jour de semaine ignorés (bit AE = 1)
void rtcArmHeartbeat() {
    rtcWrite(REG_ALM_MIN,     bcd(HB_MIN));
    rtcWrite(REG_ALM_MIN + 1, bcd(HB_HOUR));
    rtcWrite(REG_ALM_MIN + 2, 0x80);
    rtcWrite(REG_ALM_MIN + 3, 0x80);
}

// Compte à rebours en minutes (source 1/60 Hz). Limité à 255 min : pas pour le heartbeat.
void rtcStartCooldown() {
    rtcWrite(REG_TMR_CTL, 0x03);                // TE = 0, source 1/60 Hz
    rtcWrite(REG_TMR_VAL, cooldownMin(battPct));
    rtcWrite(REG_TMR_CTL, 0x83);                // TE = 1
}

void rtcStopCooldown() { rtcWrite(REG_TMR_CTL, 0x03); }

// Écrit 0 dans AF et TF (efface les drapeaux -> la sortie INT relâche PWR_EN)
void rtcSetIrq(bool timerIrq) {
    rtcWrite(REG_CS2, CS2_AIE | (timerIrq ? CS2_TIE : 0));
}

// ============================================================= CD4013
void pulse(uint8_t pin) {                       // ~10 µs, largeur mini datasheet : 180 ns à 5 V
    digitalWrite(pin, HIGH);
    delayMicroseconds(10);
    digitalWrite(pin, LOW);
}

// ============================================================= batterie
float readBattery() {
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BAT_ADC);
    return (sum / 16.0f) * BAT_DIV / 1000.0f;
}

uint8_t batteryPercent(float v) {               // courbe LiPo simplifiée, à repérer en mesure
    const float V[] = {3.30, 3.60, 3.70, 3.80, 3.90, 4.00, 4.20};
    const float P[] = {0,    10,   30,   50,   65,   80,   100};
    if (v <= V[0]) return 0;
    for (int i = 1; i < 7; i++)
        if (v <= V[i]) return P[i - 1] + (v - V[i - 1]) / (V[i] - V[i - 1]) * (P[i] - P[i - 1]);
    return 100;
}

// ============================================================= caméra
bool cameraInit() {
    camera_config_t c = {};
    c.pin_pwdn = -1;  c.pin_reset = 15;  c.pin_xclk = 27;
    c.pin_sccb_sda = 25;  c.pin_sccb_scl = 23;
    c.pin_d7 = 19; c.pin_d6 = 36; c.pin_d5 = 18; c.pin_d4 = 39;
    c.pin_d3 = 5;  c.pin_d2 = 34; c.pin_d1 = 35; c.pin_d0 = 32;
    c.pin_vsync = 22; c.pin_href = 26; c.pin_pclk = 21;
    c.xclk_freq_hz = 20000000;
    c.ledc_timer = LEDC_TIMER_0;  c.ledc_channel = LEDC_CHANNEL_0;
    c.pixel_format = PIXFORMAT_JPEG;
    c.frame_size = FRAMESIZE_SVGA;              // 800x600, ~30-60 ko
    c.jpeg_quality = 12;
    c.fb_count = 1;
    c.fb_location = CAMERA_FB_IN_PSRAM;
    c.grab_mode = CAMERA_GRAB_LATEST;
    if (esp_camera_init(&c) != ESP_OK) return false;
    sensor_t* s = esp_camera_sensor_get();
    s->set_vflip(s, 1);                         // selon l'orientation dans le nichoir
    return true;
}

// LED IR allumée, 2 images jetées (exposition), 3e image gardée
camera_fb_t* capture() {
    camera_fb_t* fb = nullptr;
    digitalWrite(PIN_REARM_IR, HIGH);           // LED IR ON (met aussi RESET2 à 1 : PIR réarmé)
    for (int i = 0; i < 3; i++) {
        if (fb) esp_camera_fb_return(fb);
        fb = esp_camera_fb_get();
    }
    digitalWrite(PIN_REARM_IR, LOW);            // LED IR OFF
    return fb;
}

// ============================================================= réseau
bool syncClock() {
    configTzTime(TZ_INFO, brokerIp, "pool.ntp.org");   // 1er serveur : le Pi (chrony), le réseau du labo bloque Internet
    tm t;
    if (getLocalTime(&t, 3000)) { rtcSetTime(t); return true; }
    return false;
}

// Lance la connexion sans attendre (WiFi.begin est asynchrone) :
// elle progresse pendant la photo.
void netStart() {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    IPAddress ip, gw;
    if (ip.fromString(staticIp) && gw.fromString(gatewayIp))
        WiFi.config(ip, gw, IPAddress(255, 255, 255, 0), gw);   // IP fixe : pas de DHCP
    String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
    uint8_t bssid[6];
    int32_t chan = prefs.getInt("chan", 0);
    if (ssid.length() && chan > 0 && prefs.getBytes("bssid", bssid, 6) == 6)
        WiFi.begin(ssid.c_str(), pass.c_str(), chan, bssid);   // pas de scan des canaux
    else if (ssid.length())
        WiFi.begin(ssid.c_str(), pass.c_str());
    else
        WiFi.begin();                                         // identifiants du portail
}

bool waitWifi(uint32_t timeoutMs) {
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeoutMs) delay(20);
    return WiFi.status() == WL_CONNECTED;
}

bool netFinish() {
    if (!waitWifi(WIFI_FAST_MS)) {                            // routeur changé de canal ?
        prefs.remove("chan");
        WiFi.disconnect();
        String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
        if (ssid.length()) WiFi.begin(ssid.c_str(), pass.c_str()); else WiFi.begin();
        if (!waitWifi(WIFI_TIMEOUT_MS)) { Serial.println("WiFi: échec"); return false; }
    }
    if (prefs.getInt("chan", 0) != WiFi.channel()) {          // mémorise pour le prochain réveil
        prefs.putInt("chan", WiFi.channel());
        prefs.putBytes("bssid", WiFi.BSSID(), 6);
    }
    MARK(tWifi);
    prefs.getString("mqip", mqttHost).toCharArray(brokerIp, sizeof brokerIp);
    // Heure perdue (batterie débranchée) : une seule tentative NTP. En cas d'échec (réseau sans
    // accès Internet), on écrit une heure provisoire pour effacer le drapeau VL : sinon chaque
    // réveil retenterait le NTP (3 s de Wi-Fi). Le heartbeat quotidien retentera le recalage.
    if (!rtcTimeValid()) {
        ntpDone = true;
        if (!syncClock()) { tm t0 = {}; t0.tm_year = 126; t0.tm_mday = 1; rtcSetTime(t0); Serial.println("NTP : échec, heure provisoire"); }
    }
    MARK(tNtp);
    // Broker : dernière IP connue (NVS), sinon celle du portail. En cas d'échec, une seule
    // requête mDNS « PiouPiou.local » (≈ 0,5–1 s) retrouve le Pi et mémorise sa nouvelle IP :
    // aucun coût tant que l'IP ne change pas.
    Serial.printf("WiFi %s (IP %s) -> broker %s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), brokerIp);
    mqtt.setServer(brokerIp, MQTT_PORT);
    mqtt.setSocketTimeout(2);
    mqtt.connect(devId.c_str());
    if (!mqtt.connected() && MDNS.begin(devId.c_str())) {
        IPAddress ip = MDNS.queryHost(PI_HOSTNAME, 1500);
        if (ip != IPAddress(0, 0, 0, 0)) {
            ip.toString().toCharArray(brokerIp, sizeof brokerIp);
            prefs.putString("mqip", brokerIp);
            Serial.printf("mDNS : %s.local = %s\n", PI_HOSTNAME, brokerIp);
            mqtt.setServer(brokerIp, MQTT_PORT);
            mqtt.connect(devId.c_str());
        } else Serial.println("mDNS : Pi introuvable");
    }
    if (mqtt.connected()) net.setNoDelay(true);  // socket ouvert : désactive Nagle, chaque bloc part tout de suite
    MARK(tMqtt);
    if (!mqtt.connected()) Serial.printf("MQTT: échec rc=%d\n", mqtt.state());
    return mqtt.connected();
}

void netClose() {
    mqtt.disconnect();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}

void publishEvent(const char* type, float vbat, uint32_t seq, bool photo) {
    char topic[64], msg[160];
    snprintf(topic, sizeof topic, "nichoir/%s/event", devId.c_str());
    snprintf(msg, sizeof msg,
             "{\"type\":\"%s\",\"seq\":%lu,\"batt_mv\":%d,\"batt_pct\":%u,\"rssi\":%d,\"photo\":%s}",
             type, (unsigned long)seq, (int)(vbat * 1000), batteryPercent(vbat),
             WiFi.RSSI(), photo ? "true" : "false");
    mqtt.publish(topic, msg);
}

bool publishPhoto(uint32_t seq, const camera_fb_t* fb) {
    char topic[64];
    snprintf(topic, sizeof topic, "nichoir/%s/photo/%lu", devId.c_str(), (unsigned long)seq);
    if (!mqtt.beginPublish(topic, fb->len, false)) return false;
    for (size_t sent = 0; sent < fb->len;) {
        size_t w = mqtt.write(fb->buf + sent, min(CHUNK_SIZE, fb->len - sent));
        if (w == 0) return false;
        sent += w;
    }
    return mqtt.endPublish();
}

// Laisse partir les derniers paquets TCP avant de couper le Wi-Fi
// (sinon la fin de la photo est perdue : l'événement, court, passe ; la photo, non).
void netDrain() {
    uint32_t t0 = millis();
    while (millis() - t0 < 300) { mqtt.loop(); delay(10); }
}

// Première mise en service : point d'accès "Nichoir-Setup" + page web de configuration
void configPortal() {
    WiFiManager wm;
    WiFiManagerParameter pHost("mqtt", "Adresse du broker MQTT (Raspberry Pi)", mqttHost, sizeof mqttHost);
    WiFiManagerParameter pIp("ip", "IP fixe du nichoir (vide = DHCP)", staticIp, sizeof staticIp);
    WiFiManagerParameter pGw("gw", "Passerelle (box)", gatewayIp, sizeof gatewayIp);
    wm.addParameter(&pHost);
    wm.addParameter(&pIp);
    wm.addParameter(&pGw);
    wm.setConfigPortalTimeout(180);             // 3 min, puis on continue sans réseau
    if (wm.startConfigPortal("Nichoir-Setup")) {
        strlcpy(mqttHost, pHost.getValue(), sizeof mqttHost);
        prefs.putString("mqtt", mqttHost);
        prefs.remove("mqip");                     // nouvelle adresse saisie : oublie l'ancienne IP retrouvée
        prefs.putString("ip", pIp.getValue());
        prefs.putString("gw", pGw.getValue());
        prefs.putString("ssid", wm.getWiFiSSID());
        prefs.putString("pass", wm.getWiFiPass());
        prefs.remove("chan");
        prefs.putBool("cfg", true);
    }
}

// ============================================================= séquences
// A : réveil par le PIR (ou le bouton PWR)
void wakePir() {
    pulse(PIN_BLOCK);                           // PIR bloqué + faux appui relâché
    float vbat = readBattery();                 // mesure AVANT le Wi-Fi
    battPct = batteryPercent(vbat);
    uint32_t seq = prefs.getUInt("seq", 0) + 1;
    prefs.putUInt("seq", seq);

    netStart();                                 // la connexion avance pendant la photo
    camera_fb_t* fb = nullptr;
    bool camOk = (vbat >= BAT_LOW_V) && cameraInit();
    MARK(tCam);
    if (camOk) fb = capture();
    MARK(tCap);
    pulse(PIN_BLOCK);                           // rebloque : G4 a réarmé la bascule 2 pendant la photo

    if (netFinish()) {
        publishEvent(vbat < BAT_LOW_V ? "low_batt" : "pir", vbat, seq, fb != nullptr);
        MARK(tEvt);
        if (fb) {
            bool ok = publishPhoto(seq, fb);
            MARK(tPhoto);
            char js[220], tp[64];
            snprintf(js, sizeof js,
                "{\"seq\":%lu,\"setup\":%lu,\"cam_init\":%lu,\"capture\":%lu,\"wifi\":%lu,\"ntp\":%lu,\"ntp_fait\":%s,\"mqtt\":%lu,\"event\":%lu,\"photo\":%lu,\"octets\":%u}",
                (unsigned long)seq, (unsigned long)tSetup, (unsigned long)tCam, (unsigned long)tCap, (unsigned long)tWifi,
                (unsigned long)tNtp, ntpDone ? "true" : "false", (unsigned long)tMqtt, (unsigned long)tEvt, (unsigned long)tPhoto, (unsigned)fb->len);
            snprintf(tp, sizeof tp, "nichoir/%s/timing", devId.c_str());
            mqtt.publish(tp, js);
            Serial.println(js);
            Serial.printf("Photo %u octets : %s\n", (unsigned)fb->len, ok ? "envoyée" : "échec d'envoi");
        } else Serial.println("Pas de photo (caméra ou batterie)");
        netDrain();
        netClose();
    }
    if (fb) esp_camera_fb_return(fb);
    prefs.putBool("cool", true);                // délai de 5 min en cours
}

// B : fin du délai
void wakeCooldownEnd() {
    pulse(PIN_REARM_IR);                        // PIR réarmé (10 µs : LED IR invisible)
    prefs.putBool("cool", false);
}

// C : heartbeat quotidien
void wakeHeartbeat() {
    float vbat = readBattery();
    battPct = batteryPercent(vbat);
    if (!prefs.getBool("cool", false)) pulse(PIN_REARM_IR);   // réarmement de sécurité
    netStart();
    if (netFinish()) {
        syncClock();                            // recale la RTC une fois par jour
        publishEvent("heartbeat", vbat, prefs.getUInt("seq", 0), false);
        netDrain();
        netClose();
    }
}

// Programme les réveils, efface les drapeaux, coupe l'alimentation
void shutdown(bool startCooldown) {
    rtcArmHeartbeat();                          // TOUJOURS un réveil programmé
    bool cool = prefs.getBool("cool", false);
    if (startCooldown)  rtcStartCooldown();
    else if (!cool)     rtcStopCooldown();      // en heartbeat pendant un délai : timer conservé
    rtcSetIrq(cool);
    prefs.end();
    Serial.println("Extinction");
    Serial.flush();
    digitalWrite(PIN_HOLD, LOW);
    delay(500);

    // Toujours alimenté : USB branché, ou front PIR arrivé juste après le réarmement
    if (++aliveCount <= 2) ESP.restart();       // repasse par setup() -> séquence A
    esp_sleep_enable_timer_wakeup(60ULL * 1000000ULL);   // sur USB : évite une boucle de photos
    esp_deep_sleep_start();
}

// ============================================================= Arduino
void setup() {
    pinMode(PIN_HOLD, OUTPUT);
    digitalWrite(PIN_HOLD, HIGH);               // 1re action : maintenir l'alimentation
    MARK(tSetup);
    pinMode(PIN_BLOCK, OUTPUT);     digitalWrite(PIN_BLOCK, LOW);
    pinMode(PIN_REARM_IR, OUTPUT);  digitalWrite(PIN_REARM_IR, LOW);
    Serial.begin(115200);
    Wire.begin(RTC_SDA, RTC_SCL);
    prefs.begin("nichoir", false);
    devId = "cam-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    prefs.getString("mqtt", mqttHost).toCharArray(mqttHost, sizeof mqttHost);
    prefs.getString("ip", "").toCharArray(staticIp, sizeof staticIp);
    prefs.getString("gw", "").toCharArray(gatewayIp, sizeof gatewayIp);
    pinMode(PIN_RTC_INT, INPUT);                // GPIO37 : entrée seule, pull-up R24 sur la carte
    bool rtcWake = digitalRead(PIN_RTC_INT) == LOW;

    uint8_t cs2 = rtcRead(REG_CS2);
    bool tf = cs2 & CS2_TF;
    bool af = cs2 & CS2_AF;
    Serial.printf("\nRéveil : G37=%s TF=%d AF=%d\n", rtcWake ? "RTC" : "PIR/bouton", tf, af);

    if (!prefs.getBool("cfg", false)) {         // première mise en service
        pulse(PIN_BLOCK);                       // relâche le faux appui pendant le portail
        configPortal();
    }

    if (tf) wakeCooldownEnd();
    if (af) wakeHeartbeat();
    if (!tf && !af) {
        wakePir();
        shutdown(true);
    }
    shutdown(false);
}

void loop() {}
