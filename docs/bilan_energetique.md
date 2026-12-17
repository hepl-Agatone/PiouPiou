# Bilan énergétique

Objectif du cahier des charges : **au moins 6 mois** sur une LiPo 3,7 V 2000 mAh.

> Mesures réalisées le 16 et le 17/12/2026 avec un **Nordic Power Profiler Kit II** en mode
> *Source meter* (3,9 V, 100 kéch./s), qui remplace la LiPo et alimente tout le montage :
> TimerCam, PIR, CD4013 et transistors.

## 1. Capacité réellement disponible

| Poste | Calcul | Reste |
|---|---|---|
| Capacité nominale | | 2000 mAh |
| Arrêt des photos à 3,3 V (CD4013 garanti ≥ 3 V) | × 0,95 *(h)* | 1900 mAh |
| Hiver dehors (≈ 0 °C) : capacité réduite | × 0,80 *(h)* | 1520 mAh |
| Autodécharge ≈ 3 %/mois pendant 6 mois *(h)* | − 360 mAh | **1160 mAh** |

Sur 182 jours : **≈ 6,4 mAh par jour** au maximum.

## 2. Consommation mesurée

| État | Courant | Durée | Charge |
|---|---|---|---|
| **Veille** (carte coupée : PIR + CD4013 + BM8563 + fuites) | **18,7 µA** | 24 h/jour | **0,45 mAh/jour** |
| **Cycle photo** (firmware optimisé) | ≈ 150 mA en moyenne, pics à 550 mA | ≈ 3,5 s | **0,53 C = 0,147 mAh** |
| Cycle photo (premier firmware) | ≈ 140 mA, pics à 600 mA | ≈ 5 s | 0,75 C = 0,21 mAh |
| Fin de délai (réveil RTC, réarmement du PIR, sans Wi-Fi) | ≈ 90 mA | ≈ 0,85 s | 78 mC = 0,022 mAh |
| 1er réveil après perte de l'heure (tentative NTP) | | ≈ 6,6 s | ≈ 1,0 C, une seule fois |

La veille ne pèse que **≈ 80 mAh sur 6 mois** (≈ 7 % de la capacité utile) :
**c'est le nombre de réveils et leur durée qui décident de l'autonomie.**

## 3. Combien de photos par jour pour tenir 6 mois ?

Budget : 6,4 mAh/jour − veille 0,45 − heartbeat ≈ 0,15 ≈ **5,8 mAh/jour**.
Une visite = une photo + le réveil de fin de délai = 0,147 + 0,022 ≈ **0,17 mAh**.

| Firmware | Charge par visite | Visites photographiées par jour sur 6 mois |
|---|---|---|
| Premier firmware (mesuré) | 0,23 mAh | ≈ 25 |
| **Firmware optimisé (mesuré)** | **0,17 mAh** | **≈ 34** |
| Estimation de conception (hypothèses) | 0,087 mAh | ≈ 66 |

Sans aucune visite, la batterie tiendrait plusieurs années (≈ 0,6 mAh/jour).

**Pire cas** : délai de 5 min saturé (nourrissage, 288 photos/jour) : 288 × 0,17 ≈ 49 mAh/jour.
Cette période ne dure que quelques semaines, et le délai est **allongé automatiquement quand la
batterie baisse** :

| Batterie | Délai entre photos | Photos/jour max |
|---|---|---|
| > 50 % | 5–6 min | 288 |
| 20–50 % | 10–11 min | 144 |
| < 20 % | 30–31 min | 48 |

## 4. Profilage du cycle photo

Le firmware publie la durée de chaque étape sur `nichoir/<id>/timing` (ms depuis le début de
`setup`, démarrage de l'ESP32 non compris). Mesures typiques :

| Étape | Premier firmware | Optimisé |
|---|---|---|
| Init caméra + capture | 0,8 s | 0,8 s (le Wi-Fi se connecte en parallèle) |
| Wi-Fi prêt | 2,3 s | ≈ 2,0 s |
| Connexion MQTT | 1,1–1,3 s | 0,15–0,4 s |
| Envoi de l'événement (100 o) | 0,48 s | 1 ms |
| Envoi de la photo (11–23 ko) | 1,9–5,4 s | 0,1–0,7 s |
| **Total (temps logiciel)** | **6–9 s** | **≈ 2,4–2,9 s** |

Corrections qui ont fait la différence :

| Problème mesuré | Cause | Correction |
|---|---|---|
| Photo de 11 ko envoyée en 2 à 5 s | Blocs de 1 ko + algorithme de Nagle et ACK retardés (≈ 200 ms par bloc) | `setNoDelay(true)` après la connexion, blocs de 8 ko |
| 0,48 s entre MQTT et l'événement | LED de debug (3 éclats) | Retirée |
| +3 s à **chaque** réveil après un changement de batterie | RTC sans heure → tentative NTP, qui échoue (réseau sans accès à Internet) et recommence au réveil suivant | Une seule tentative ; en cas d'échec, heure provisoire écrite dans la RTC |
| +8 s de temps en temps | Canal mémorisé périmé → recherche complète du réseau | Déjà géré : nouveau canal mémorisé ; cas rare |
| Pi injoignable après redémarrage | IP du Pi attribuée par DHCP, différente | La cam retrouve `PiouPiou.local` (mDNS) et mémorise la nouvelle IP |

## 5. Pistes d'amélioration (non nécessaires pour 6 mois)

D'après la courbe du PPK2, les 3,5 s se répartissent en ≈ 1 s à 80 mA (démarrage, caméra),
≈ 2 s à 150–200 mA (Wi-Fi, envoi) et ≈ 0,4 s avant la coupure.

| Piste | Gain estimé |
|---|---|
| IP fixe pour la cam (pas de DHCP) | − 0,3 à 0,5 s |
| Attente avant coupure réduite de 300 à 100 ms | − 0,2 s |
| Une seule image capturée (exposition figée) au lieu de 3 | − 0,2 s |
| Résolution VGA au lieu de SVGA | envoi plus court |
| ESP-NOW vers un ESP32 relié au Pi au lieu du Wi-Fi + MQTT | − 70 % ou plus, mais architecture différente |

## 6. Leviers de conception, du plus efficace au moins efficace

| Levier | Effet | Où |
|---|---|---|
| Carte **coupée** (FET3) plutôt qu'en deep sleep | Veille mesurée à 18,7 µA ; le pont R28/R29 seul consommerait ≈ 1 mA en deep sleep | Hardware |
| PIR bloqué pendant le délai (bascule 2 du CD4013) | Pas de réveils répétés quand l'oiseau reste dans le nid | Hardware |
| Wi-Fi lancé avant la photo | ≈ 1 s par réveil | Firmware |
| Canal + BSSID mémorisés | Pas de recherche du réseau | Firmware |
| Envoi immédiat (Nagle désactivé), gros blocs | Envoi 5 à 10× plus rapide | Firmware |
| Délai adaptatif selon la batterie | Plafonne la consommation en période d'activité intense | Firmware |
