# Bilan énergétique

Objectif du cahier des charges : **au moins 6 mois** sur une LiPo 3,7 V 2000 mAh.

> Les courants et durées marqués *(h)* sont des hypothèses de conception.
> Ils sont à remplacer par les mesures (multimètre en µA pour la veille,
> shunt R9 de 1 Ω + oscilloscope pour les réveils, 1 mV = 1 mA).

## 1. Capacité réellement disponible

| Poste | Calcul | Reste |
|---|---|---|
| Capacité nominale | | 2000 mAh |
| Arrêt des photos à 3,3 V (CD4013 garanti ≥ 3 V) | × 0,95 *(h)* | 1900 mAh |
| Hiver dehors (≈ 0 °C) : capacité réduite | × 0,80 *(h)* | 1520 mAh |
| Autodécharge ≈ 3 %/mois pendant 6 mois *(h)* | − 360 mAh | **1160 mAh** |

Sur 182 jours : **≈ 6,4 mAh par jour** au maximum.

## 2. Consommation par état

| État | Ce qui consomme | Courant | Durée | Charge |
|---|---|---|---|---|
| Veille (carte coupée) | PIR ≈ 20 µA + BM8563 ≈ 0,5 µA + CD4013 ≈ 1 µA + fuites *(h)* | ≈ 23 µA | 24 h/jour | **0,55 mAh/jour** |
| Photo, firmware V1 | Démarrage, caméra puis Wi-Fi DHCP, envoi | ≈ 150 mA *(h)* | ≈ 4,5 s *(h)* | 0,19 mAh |
| Photo, firmware V2 | Wi-Fi rapide **pendant** la photo | ≈ 150 mA *(h)* | ≈ 2,0 s *(h)* | **0,083 mAh** |
| Réarmement du PIR | Démarrage + impulsion G4, sans Wi-Fi | ≈ 50 mA *(h)* | ≈ 0,3 s *(h)* | 0,004 mAh |
| Heartbeat quotidien | Wi-Fi rapide + 1 message | ≈ 120 mA *(h)* | ≈ 1,5 s *(h)* | 0,05 mAh/jour |

La veille ne pèse que **≈ 100 mAh sur 6 mois** (≈ 8 % de la capacité utile) :
**c'est le nombre de réveils et leur durée qui décident de l'autonomie.**

## 3. Combien de photos par jour pour tenir 6 mois ?

Budget pour les photos : 6,4 − 0,55 − 0,05 ≈ **5,8 mAh/jour**.

| Firmware | Charge par photo (+ réarmement) | Photos par jour possibles |
|---|---|---|
| V1 | 0,19 mAh | ≈ 30 |
| **V2** | **0,087 mAh** | **≈ 66** |

**Pire cas** : délai de 5 min saturé (oiseaux qui nourrissent, 288 photos/jour) :
288 × 0,087 ≈ 25 mAh/jour, soit ≈ 45 jours. Cette période ne dure que quelques semaines,
et le délai est **allongé automatiquement quand la batterie baisse** :

| Batterie | Délai entre photos | Photos/jour max |
|---|---|---|
| > 50 % | 5–6 min | 288 |
| 20–50 % | 10–11 min | 144 |
| < 20 % | 30–31 min | 48 |

## 4. Leviers utilisés, du plus efficace au moins efficace

| Levier | Gain estimé | Où |
|---|---|---|
| Carte **coupée** (FET3) plutôt qu'en deep sleep | ≥ 1 mA en moins en permanence : le pont R28/R29 seul consomme 4,2 V / 4,04 kΩ ≈ 1 mA, et la caméra n'a pas de PWDN câblé | Hardware |
| PIR bloqué pendant le délai (bascule 2 du CD4013) | Pas de réveils répétés quand l'oiseau reste dans le nid | Hardware |
| Wi-Fi lancé avant la photo | ≈ 1 s par réveil | Firmware |
| Canal + BSSID mémorisés, IP fixe (pas de scan, pas de DHCP) | ≈ 1 à 2 s par réveil | Firmware |
| Délai adaptatif selon la batterie | Plafonne la consommation en période d'activité intense | Firmware |
| Filtres RC sur le PIR (R7/C3, R8/C5) | Moins de faux réveils pendant le Wi-Fi | Hardware |
| Pas de LED témoin dans la version finale | ≈ 2 mA quand Q1 = 1 | Hardware |

## 5. Mesures à faire

| Mesure | Méthode | Valeur |
|---|---|---|
| Courant de veille | Multimètre en µA à la place de JP1 | |
| Charge d'un réveil photo | Oscilloscope sur R9, aire sous la courbe | |
| Durée d'un réveil photo | Oscilloscope | |
| Charge d'un réarmement | Oscilloscope sur R9 | |
| Charge d'un heartbeat | Oscilloscope sur R9 | |
| Nombre de réveils sur 24 h | Base de données (table `events`) | |

**Conclusion à rédiger après les mesures** : autonomie calculée avec les valeurs réelles,
et réponse à « l'objectif de 6 mois est-il tenable ? ».
