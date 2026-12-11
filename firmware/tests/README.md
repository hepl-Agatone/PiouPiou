# Codes de test, palier par palier

Chaque palier valide un bloc avant de passer au firmware complet. Carte Arduino IDE :
**esp32 → M5Stack-Timer-CAM**. Un sketch doit être dans un dossier du même nom.

| Palier | Sketch | Branchement | Attendu | Statut |
|---|---|---|---|---|
| 1 | `palier1_bascule` | TimerCam sur USB ; Grove G13 (jaune) → SET2, G4 (blanc) → RESET2, GND (noir) → masse, rouge non branché ; pull-down 2,2 kΩ sur G13 et G4 ; breadboard alimentée par la LiPo | Moniteur série 115200 : `b` bloque (la main n'allume rien), `r` réarme (la main allume la LED témoin) | ✅ 04/12/2026 |
| 2 | `test_rtc_reveil` | TimerCam seule, LiPo sur son connecteur, **sans USB** ; appui 2 s sur PWR | 3 clignotements bleus, coupure, puis rallumage seul (compte à rebours BM8563) | ✅ 04/12/2026 (réveil après 32 s) |
| 3 | `palier3_cycle` | Tout branché, fil soudé USER_SWC → drain de Q1 (23c), LED témoin retirée, **sans USB** ; LiPo 1 sur la TimerCam, LiPo 2 sur la breadboard, masses reliées par le Grove | 1 clignotement = PIR ou bouton PWR, 2 = fin du délai, 3 = heartbeat (≈ 3 min après le dernier réveil PIR) ; aucun réveil pendant le délai | ✅ 11/12/2026 (PIR → réarmement → heartbeat → PIR) |
| 4 | `../nichoir_firmware` | Comme le palier 3, Raspberry Pi allumé | Événement + photo sur `mosquitto_sub -v -t 'nichoir/#'` et dans la galerie | ✅ 11/12/2026 (1 photo par passage sur LiPo, aucune pendant le délai) |

## À savoir

- Sur USB, la carte ne peut pas se couper (elle est alimentée par VUSB) : les tests d'extinction se font sur batterie.
- Le compte à rebours du BM8563 en source 1/60 Hz a une première période comprise entre 0 et 60 s
  (32 s mesurées au palier 2) : le firmware utilise la valeur 6 pour garantir au moins 5 min.
- Le bouton PWR passe par USER_SWC comme le PIR : la carte ne peut pas les distinguer (séquence A).
- Ne jamais mettre G13 et G4 à 1 en même temps (SET2 = RESET2 = 1 : état interdit du CD4013).
