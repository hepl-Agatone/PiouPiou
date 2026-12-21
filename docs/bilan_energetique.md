# Bilan énergétique

Objectif du cahier des charges : **au moins 6 mois** sur une LiPo 3,7 V 2000 mAh.

> Les courants et durées marqués *(h)* sont des hypothèses de conception.
> Ils sont à remplacer par les mesures. La carte soudée V4 n'a pas de shunt : on mesure au connecteur
> batterie X1, multimètre en µA en série pour la veille, et pour les réveils une résistance de 1 Ω
> insérée temporairement en série + oscilloscope (1 mV = 1 mA).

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
| Veille (carte coupée) | PIR ≈ 20 µA + BM8563 ≈ 0,5 µA + CD4013 ≈ 1 µA + fuites *(h)* ; pull-down R2 (1 MΩ), R3/R4 (120 kΩ) : 0 au repos (PIR et GPIO à 0) | ≈ 23 µA | 24 h/jour | **0,55 mAh/jour** |
| Photo, firmware V1 | Démarrage, caméra puis Wi-Fi DHCP, envoi | ≈ 150 mA *(h)* | ≈ 4,5 s *(h)* | 0,19 mAh |
| Photo, firmware V2 | Wi-Fi rapide **pendant** la photo ; LED d'éclairage ≈ 50 mA pendant ≈ 0,3 s (+ 0,004 mAh) | ≈ 150 mA *(h)* | ≈ 2,0 s *(h)* | **0,083 mAh** |
| Réarmement du PIR | Démarrage + impulsion G13 (carte soudée), sans Wi-Fi | ≈ 50 mA *(h)* | ≈ 0,3 s *(h)* | 0,004 mAh |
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
| LED d'éclairage commandée par MOSFET (Q4) seulement pendant la capture | ≈ 50 mA limités à ≈ 0,3 s par photo | Hardware + firmware |
| Arrêt des photos sous 3,3 V | Protège la LiPo et garde le CD4013 au-dessus de 3 V | Firmware |

Non montés sur la carte V4 : filtres RC du PIR et shunt de mesure. Si des réveils fantômes apparaissent pendant le Wi-Fi,
ajouter 100 nF sur le CD4013 (broches 14–7), puis 10 µF + 100 nF sur le PIR : condensateurs céramiques, fuite négligeable.

## 5. Mesures à faire

| Mesure | Méthode | Valeur |
|---|---|---|
| Courant de veille | Multimètre en µA en série au connecteur X1 | |
| Charge d'un réveil photo | Oscilloscope sur 1 Ω en série (X1), aire sous la courbe | |
| Durée d'un réveil photo | Oscilloscope | |
| Charge d'un réarmement | Oscilloscope sur 1 Ω en série (X1) | |
| Charge d'un heartbeat | Oscilloscope sur 1 Ω en série (X1) | |
| Nombre de réveils sur 24 h | Base de données (table `events`) | |

**Conclusion à rédiger après les mesures** : autonomie calculée avec les valeurs réelles,
et réponse à « l'objectif de 6 mois est-il tenable ? ».
