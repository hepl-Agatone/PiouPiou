# Hardware – méthode de réveil V4

Au repos, la TimerCam est **réellement hors tension** (FET3 bloqué). Le PIR la rallume en tirant
**USER_SWC** (le bouton PWR) à la masse, mais seulement si la bascule 2 du CD4013 l'autorise :
les deux transistors en série forment une **porte ET**.

```
VBAT ── PIR ──OUT──[1,2 kΩ]──┬── grille Q1 IRLZ44N        drain Q1 ── USER_SWC (bouton PWR TimerCam)
                             └─[2,2 kΩ → 1 MΩ]── GND        source Q1 ── drain Q3 2N7000
CD4013 bascule 2 : Q̄2 ──────────────────────────────────── grille Q3, source Q3 ── GND
                   SET2 ← G4 (bloquer)   RESET2 ← G13 (réarmer)
```

| Q̄2 | PIR | Bouton | Résultat |
|---|---|---|---|
| 1 (armé) | 0 | relâché | veille |
| 1 (armé) | 1 | **appuyé** | **la TimerCam s'allume** |
| 0 (bloqué) | 1 | relâché | mouvement ignoré (délai de 5 min) |

## Séquence

1. Un oiseau bouge : PIR = 1, Q1 et Q3 conduisent, la carte s'allume.
2. L'ESP32 maintient l'alimentation (G33 = 1) puis envoie une impulsion **G4 → SET2** : Q̄2 = 0, le bouton est relâché.
3. Photo (G13 = 1 pour la LED rouge, ce qui réarme la bascule), puis nouvelle impulsion G4 pour rebloquer.
4. Envoi MQTT, compte à rebours de 5 min dans le BM8563, G33 = 0.
5. Fin du délai : le BM8563 rallume la carte (GPIO37 = 0), impulsion **G13 → RESET2** : Q̄2 = 1, PIR réarmé.

## Nomenclature

| Réf. | Composant | Rôle |
|---|---|---|
| U1 | PIR SR602 | Détection, alimenté en permanence (≈ 20 µA) |
| U2 | CD4013 | Bascule 2 = mémoire armé / bloqué ; bascule 1 inutilisée (entrées à la masse) |
| Q1 | IRLZ44N (TO-220, G-D-S, languette = drain) | Commandé par le PIR, drain sur USER_SWC ; logic-level |
| Q3 | 2N7000 (TO-92, S-G-D) | En série sous Q1, commandé par Q̄2 |
| R1 | 1,2 kΩ | Sortie du PIR → grille de Q1 |
| R2 | **1 MΩ** (validé) | Pull-down de la grille de Q1 ; la grille monte à ≈ 3 V au lieu de 2,1 V avec 2,2 kΩ |
| R3, R4 | **100 à 120 kΩ** (validé avec 120 kΩ) | Pull-down de G4 et G13 quand l'ESP32 est coupé |
| Q4 | IRLZ44N | Commande de la LED d'éclairage, grille sur G13 |
| R5 | 150 Ω | Limite le courant de la LED rouge (≈ 13 mA à 4 V) |
| D1 | LED rouge 5 mm | Éclairage pendant la photo (choix final : la caméra voit l'IR, mais LED rouge retenue) |

Câblage trou par trou sur la breadboard : [`cablage_v4.md`](cablage_v4.md).
Carte soudée (plaque A–R × 1–24) : [`soudure_v4.md`](soudure_v4.md), schéma [`schema_v4.svg`](schema_v4.svg), netlist [`nichoir_v4.NET`](nichoir_v4.NET).

> **Carte soudée : G4 et G13 sont inversés par rapport à la breadboard.** Fil jaune = G13 → RESET2 (broche 10) + grille de Q4 ;
> fil blanc = G4 → SET2 (broche 8). Choisi au lieu de dessouder ; le firmware suit (`PIN_REARM_IR = 13`, `PIN_BLOCK = 4`), testé le 18/12.

Boîtier imprimé en 3D posé sur les tasseaux du nichoir : [`boitier/`](boitier/).

## Éclairage de la photo

La LED ne doit **pas** être branchée directement sur G13 : 50 à 100 mA, contre ≈ 20 mA admissibles par une sortie
de l'ESP32, et G13 passe par les 22 Ω du Grove ; la tension s'effondrerait et RESET2 pourrait ne plus être reconnu.
G13 commande donc seulement la grille d'un IRLZ44N (aucun courant), qui alimente la LED depuis la batterie :

```
VBAT ── R5 ── LED (anode → cathode) ── drain Q4      source Q4 ── GND      grille Q4 ── G13 (pull-down 120 kΩ)
```

Le firmware met G13 à 1 pendant la capture (≈ 0,3 s) : la LED flashe au moment de la photo et la bascule est
réarmée, puis rebloquée par G4 juste après. L'impulsion de 10 µs de fin de délai allume la LED trop brièvement
pour consommer.

Variante écartée (alimenter le PIR par un MOSFET sur sa masse, LED commandée par la sortie du PIR) :
masse coupée → toute la carte PIR flotte à VBAT, OUT compris, ce qui réveille la cam ; stabilisation et fausse
détection à chaque remise sous tension ; LED allumée à chaque mouvement, même pendant le délai, et pas
synchronisée avec la capture (la cam démarre en ≈ 1 s).

## Historique des versions

| Version | Principe | Résultat |
|---|---|---|
| Deep sleep | ESP32 en veille, PIR sur une broche de réveil | Écartée : carte alimentée, ≥ 1 mA (pont R28/R29 seul ≈ 1 mA) |
| V2 | Deux bascules : mémoire du front + blocage ([schéma](schema_cablage_v2.png)) | Fonctionne, remplacée par plus simple |
| V3 | PIR alimenté par la sortie Q̄2 | Échec : la sortie du CD4013 tombe à 0,8 V |
| **V4** | **Porte ET IRLZ44N + 2N7000** | **Validée sur breadboard (T1–T10)** |

## Points d'attention

- IRLZ44N debout, languette isolée : une patte de résistance contre la languette relie l'entrée au drain.
- Ne jamais mettre G4 et G13 à 1 en même temps (SET2 = RESET2 = 1 : état interdit).
- CD4013 alimenté à 3 V minimum : le firmware ne prend plus de photo sous 3,3 V de batterie.
- Broche « 5V » du Grove = VSYS : jamais branchée.
- Avec l'USB branché, la carte ne peut pas se couper.
- Recommandé : un condensateur céramique de 100 nF entre les broches 14 (VDD) et 7 (VSS) du CD4013, au plus près.
  En cas de réveils fantômes : 10 µF + 100 nF sur l'alimentation du PIR, 47 µF céramique sur la batterie près de la TimerCam.

## Datasheets

- [M5Stack TimerCam](https://docs.m5stack.com/en/unit/TimerCamera)
- [CD4013B (Texas Instruments)](https://www.ti.com/lit/ds/symlink/cd4013b.pdf)
- [2N7000 (onsemi)](https://www.onsemi.com/download/data-sheet/pdf/2n7000-d.pdf)
- [BM8563](https://www.framboise314.fr/wp-content/uploads/2024/11/BM8563.pdf)
