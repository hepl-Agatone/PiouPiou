# Firmware TimerCam

Firmware du nœud : M5Stack TimerCam (ESP32 + OV3660 + RTC BM8563).

## Principe

Chaque réveil exécute **une seule séquence** dans `setup()`, puis coupe l'alimentation (G33 = 0).
`loop()` n'est jamais atteinte.

| Cause du réveil (registre 0x01 du BM8563) | Séquence | Action |
|---|---|---|
| Aucun drapeau | A : PIR ou bouton | Bloque le PIR (G4), photo avec LED rouge, MQTT, lance le délai de 5 min |
| `TF = 1` | B : fin du délai | Réarme le PIR (impulsion G13) |
| `AF = 1` | C : heartbeat quotidien | Niveau batterie en MQTT, recalage de la RTC (NTP) |

## Compilation

- Carte : M5Stack > **M5TimerCAM** (paquet de cartes M5Stack pour Arduino IDE)
- Bibliothèques : **PubSubClient** (Nick O'Leary), **WiFiManager** (tzapu)
- Caméra (`esp_camera`) et RTC (`Wire`) pilotées directement, sans la bibliothèque M5

## Économies d'énergie

- Wi-Fi lancé **avant** la photo : la connexion avance pendant la capture.
- Canal et BSSID du routeur mémorisés en NVS : pas de scan au réveil suivant.
- IP fixe optionnelle (saisie dans le portail) : pas de DHCP.
- Délai entre photos allongé quand la batterie baisse.
- GPIO37 lit la sortie INT de la RTC : 0 = réveil par la RTC, 1 = PIR ou bouton.

Calculs détaillés : [`docs/bilan_energetique.md`](../docs/bilan_energetique.md).

## Première mise en service

1. Téléverser par USB.
2. Au premier démarrage, la carte ouvre le point d'accès **Nichoir-Setup** :
   choisir le Wi-Fi, saisir l'adresse IP du broker MQTT (Raspberry Pi) et, pour gagner du temps
   à chaque réveil, une IP fixe libre et l'adresse de la box.
3. Débrancher l'USB : sur USB la carte ne peut pas se couper (elle passe alors en deep sleep).

## Réglages (haut du fichier)

| Constante | Rôle | Valeur |
|---|---|---|
| `cooldownMin()` | Délai entre deux photos selon la batterie (timer RTC 1/60 Hz) | 6 / 11 / 31 min (> 50 % / > 20 % / reste) ; mettre 1 pour les tests |
| `HB_HOUR`, `HB_MIN` | Heure du heartbeat quotidien | 12:00 |
| `BAT_DIV` | Rapport du pont diviseur sur G38 | 1,51, à calibrer au multimètre |
| `BAT_LOW_V` | Seuil sous lequel aucune photo n'est prise | 3,30 V |

## Messages MQTT

| Topic | Contenu |
|---|---|
| `nichoir/<id>/event` | JSON : `{"type":"pir","seq":42,"batt_mv":3920,"batt_pct":78,"rssi":-61,"photo":true}` (`type` = `pir`, `heartbeat` ou `low_batt`) |
| `nichoir/<id>/photo/<seq>` | JPEG binaire (800×600), même `seq` que l'événement |
