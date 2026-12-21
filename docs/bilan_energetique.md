# Bilan énergétique

Objectif du cahier des charges : **au moins 6 mois** sur une LiPo 3,7 V 2000 mAh.

**Résultat : objectif atteint.** Veille mesurée à **18,7 µA**, une visite (photo + réarmement)
coûte **≈ 0,17 mAh** : la batterie tient 6 mois avec **≈ 34 visites photographiées par jour** en moyenne.

> Mesures faites les 16 et 17/12/2026 au **Nordic Power Profiler Kit II** (PPK2), en mode source
> (alimentation 3,9 V à la place de la LiPo, enregistrements de 10 min), sur le montage breadboard
> avec les valeurs finales (1 MΩ sur la grille, 120 kΩ en pull-down) et le firmware `nichoir_v2`.
> La carte soudée V4 a les mêmes composants. Les valeurs marquées *(h)* restent des hypothèses.

## 1. Capacité réellement disponible

| Poste | Calcul | Reste |
|---|---|---|
| Capacité nominale | | 2000 mAh |
| Arrêt des photos à 3,3 V (CD4013 garanti ≥ 3 V) | × 0,95 *(h)* | 1900 mAh |
| Hiver dehors (≈ 0 °C) : capacité réduite | × 0,80 *(h)* | 1520 mAh |
| Autodécharge ≈ 3 %/mois pendant 6 mois *(h)* | − 360 mAh | **1160 mAh** |

Sur 182 jours : **≈ 6,4 mAh par jour** au maximum.

## 2. Consommation mesurée par état

| État | Ce qui consomme | Courant | Durée | Charge |
|---|---|---|---|---|
| **Veille** (carte coupée) | PIR + BM8563 + CD4013 ; pull-down à 0 au repos | **18,7 µA** (18,6 µA le 16/12) | 24 h/jour | **0,45 mAh/jour** |
| **Cycle photo** (firmware optimisé) | Démarrage, caméra, Wi-Fi, MQTT, photo, extinction | ≈ 150 mA moyen, pics à 500 mA | **≈ 3,5 s** | **0,53 C = 0,147 mAh** |
| Cycle photo (firmware avant optimisation, 16/12) | idem | ≈ 140 mA moyen, pics à 600 mA | ≈ 5 s | 0,75 C = 0,21 mAh |
| **Réarmement** (réveil RTC de fin de délai) | Démarrage + impulsion, sans Wi-Fi | ≈ 90 mA | ≈ 0,85 s | **78 mC = 0,022 mAh** |
| 1er réveil après coupure batterie | Tentative NTP unique (l'heure de la RTC est perdue) | ≈ 150 mA | ≈ 6,5 s | ≈ 1,0 C, une seule fois |
| Heartbeat quotidien | Wi-Fi + 1 message | ≈ 120 mA *(h)* | ≈ 2 s *(h)* | ≈ 0,07 mAh/jour *(h)* |
| LED d'éclairage rouge (carte V4, Q4, R5 = 150 Ω) | | ≈ 13 mA | ≈ 0,3 s | + 0,001 mAh par photo |

Répartition du cycle photo d'après la courbe du PPK2 :
- ≈ 1 s à 80 mA : démarrage, initialisation de la caméra et capture ;
- ≈ 2 s à 150–200 mA (pics à 500 mA) : connexion Wi-Fi et envoi ;
- ≈ 0,4 s à 120 mA : attente avant coupure, puis extinction.

La veille ne pèse que **≈ 82 mAh sur 6 mois** (≈ 7 % de la capacité utile) :
**c'est le nombre de réveils et leur durée qui décident de l'autonomie.**

## 3. Combien de visites par jour pour tenir 6 mois ?

Budget : 1160 / 182 ≈ 6,4 mAh/jour, moins la veille (0,45) et le heartbeat (≈ 0,07) : **≈ 5,8 mAh/jour**.

| Firmware | Charge par visite (photo + réarmement) | Visites par jour possibles |
|---|---|---|
| Avant optimisation (16/12) | 0,21 + 0,022 ≈ 0,23 mAh | ≈ 25 |
| **Optimisé (17/12)** | **0,147 + 0,022 ≈ 0,17 mAh** | **≈ 34** |
| Estimation théorique de départ | 0,087 mAh | ≈ 66 |

L'écart avec la théorie vient du démarrage et de l'extinction (≈ 1,4 s) que l'estimation ignorait.

**Sans aucun oiseau**, la consommation est de ≈ 0,5 mAh/jour : la batterie n'est plus limitée
que par son autodécharge.

**Pire cas** : délai de 5 min saturé toute la journée (288 visites/jour) :
288 × 0,17 ≈ 49 mAh/jour, soit ≈ 24 jours. Cette période (nourrissage) ne dure que quelques semaines,
et le délai est **allongé automatiquement quand la batterie baisse** :

| Batterie | Délai entre photos | Visites/jour max | Charge/jour max |
|---|---|---|---|
| > 50 % | 5–6 min | 288 | ≈ 49 mAh |
| 20–50 % | 10–11 min | 144 | ≈ 25 mAh |
| < 20 % | 30–31 min | 48 | ≈ 8 mAh |

## 4. Durée des étapes du cycle photo (topic `nichoir/<id>/timing`)

Temps en ms depuis le démarrage du programme, publiés par la cam à chaque photo (17/12).

| Étape | Avant (seq 483) | Après (seq 505–508) | Correction |
|---|---|---|---|
| Caméra prête + capture | 0,8 s | 0,8 s | — |
| Wi-Fi connecté | 2,3 s | ≈ 2,0 s | — |
| Connexion MQTT | 1,3 s | 0,15 à 0,38 s | `setNoDelay` (Nagle désactivé) |
| Envoi de l'événement | 0,48 s | 1 ms | LED de debug (3 × 160 ms) retirée |
| Envoi de la photo (12–23 ko) | 1,9 à 5,4 s | 0,15 à 0,7 s | blocs de 8 ko au lieu de 1 ko + `setNoDelay` |
| **Total mesuré par le firmware** | **6 à 9,4 s** | **≈ 2,4 à 2,9 s** | |

Cas particuliers observés :
- **Canal Wi-Fi changé** (seq 503) : recherche complète, Wi-Fi prêt à 8,4 s au lieu de 2 s. Rare.
- **RTC sans heure valide** (après coupure totale de l'alimentation) : chaque réveil tentait le NTP
  pendant 3 s (le réseau electroProjectWifi ne le permet pas). Corrigé : une seule tentative, puis heure
  provisoire écrite dans la RTC ; le heartbeat retente la synchro. Le Pi date les photos.

## 5. Leviers utilisés

| Levier | Gain | Où |
|---|---|---|
| Carte **coupée** (FET3) plutôt qu'en deep sleep | ≥ 1 mA en moins en permanence (pont R28/R29 ≈ 1 mA, caméra sans PWDN) | Hardware |
| PIR bloqué pendant le délai (bascule 2 du CD4013) | Pas de réveils répétés quand l'oiseau reste dans le nid | Hardware |
| Wi-Fi lancé pendant la capture | ≈ 1 s par réveil | Firmware |
| Envoi TCP immédiat + blocs de 8 ko | Cycle de 6–9 s à ≈ 3 s, **− 30 % de charge mesurée** | Firmware |
| Une seule tentative NTP | Évite 3 s par réveil après un changement de batterie | Firmware |
| Délai adaptatif selon la batterie | Plafonne la consommation en période d'activité intense | Firmware |
| LED d'éclairage par MOSFET (Q4) seulement pendant la capture | ≈ 13 mA limités à ≈ 0,3 s | Hardware + firmware |
| Arrêt des photos sous 3,3 V | Protège la LiPo et garde le CD4013 au-dessus de 3 V | Firmware |

Non montés sur la carte V4 : filtres RC du PIR et shunt de mesure. Si des réveils fantômes apparaissent pendant le Wi-Fi,
ajouter 100 nF sur le CD4013 (broches 14–7), puis 10 µF + 100 nF sur le PIR : condensateurs céramiques, fuite négligeable.

## 6. Pistes d'amélioration (non nécessaires pour les 6 mois)

| Piste | Gain estimé |
|---|---|
| IP fixe (pas de DHCP) | − 0,3 à 0,5 s par photo |
| Attente avant coupure réduite de 300 à 100 ms | − 0,2 s |
| Une seule image capturée au lieu de 3 | − 0,2 à 0,3 s |
| Résolution VGA au lieu de SVGA | envoi plus court |
| Photos regroupées et envoyées par paquets | − 50 % ou plus, mais plus de temps réel |
| ESP-NOW vers un ESP32 relié au Pi au lieu du Wi-Fi + MQTT | − 70 % ou plus, change l'architecture |

## 7. Mesures restantes

| Mesure | Méthode |
|---|---|
| Charge d'un heartbeat | PPK2, 24 h d'enregistrement ou déclenchement forcé |
| Veille de la carte soudée V4 | PPK2 au connecteur X1 (attendu ≈ 19 µA) |
| Nombre de visites réelles par jour | Base de données (table `events`) une fois le nichoir installé |

## 8. Problèmes rencontrés pendant les mesures

- **Fils + / − du connecteur batterie de la cam inversés** au premier branchement du PPK2 (16/12) :
  rien ne démarrait. Remis dans le bon sens, la cam a fonctionné normalement. Toujours vérifier la polarité
  (rouge = +) avant d'activer la sortie du PPK2.
- Passage LiPo → PPK2 = coupure totale : la RTC perd l'heure (voir NTP ci-dessus).
