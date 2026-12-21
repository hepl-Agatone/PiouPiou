# Plan de soudure V4 – plaque à pastilles A–R × 1–24

Plaque vue **côté composants** : **colonnes A à R** (lettres, A à gauche), **lignes 1 à 24** (chiffres, 1 en haut).
Une pastille se note colonne + ligne : **F5** = colonne F, ligne 5.
Rails : **colonne A = VBAT (+)**, **colonne R = GND (−)**, chacun fait d'un fil nu soudé de A2 à A23 et de R2 à R23.

> « Pont » = deux pastilles voisines reliées par une goutte de soudure (ou une chute de patte).
> « Fil » = fil isolé, côté soudures.

## 1. Placement

| Élément | Pastilles | Remarques |
|---|---|---|
| **Support DIP-14** du CD4013 | broches 1→7 en **F5→F11**, broches 14→8 en **I5→I11** | Encoche côté ligne 5. Ne mettre le CD4013 qu'après les tests (§ 4) |
| **Q1** IRLZ44N | **G N14, D N15, S N16** | Inscription vers soi ; la languette (= drain) ne touche rien |
| **Q3** 2N7000 | **S P14, G P15, D P16** | Face plate vers soi |
| **Q4** IRLZ44N (LED) | **G N20, D N21, S N22** | Inscription vers soi |
| R1 1,2 kΩ | H14 – M14 | Sortie du PIR → grille de Q1 |
| R2 1 MΩ | M13 – Q13 | Pull-down de la grille de Q1 |
| R3 120 kΩ | L9 – Q9 | Pull-down de G13 |
| R4 120 kΩ | K11 – P11 | Pull-down de G4 |
| R5 47 Ω (IR) / 150 Ω (LED rouge) | B20 – F20 | Courant de la LED |

**Connecteurs** (barrettes 2,54 mm, pour pouvoir démonter), sur la ligne 1 (haut) et la ligne 24 (bas) :

| Connecteur | Pastilles | Câble |
|---|---|---|
| X1 LiPo | **C1 (+)**, **D1 (−)** | Vers la batterie |
| X2 TimerCam batterie | **F1 (+)**, **G1 (−)** | Vers le connecteur SH1.0 de la cam : **rouge = +** |
| X3 Grove | **K1 GND (noir)**, **L1 G13 (jaune)**, **M1 G4 (blanc)** | Fil rouge (VSYS) **non branché** |
| X4 USER_SWC | **O1** | Fil soudé sur le bouton PWR |
| X5 PIR | **D24 OUT**, **E24 +**, **F24 −** | Câble vers le PIR (entrée du nichoir) |
| X6 LED | **L24 anode (+)**, **M24 cathode (−)** | Câble vers la LED, à côté de l'objectif |

## 2. Connexions par signal

| Signal | Liaisons |
|---|---|
| **VBAT** | rail A ; fils **C1→A2**, **F1→A3**, **I5→A5** (VDD), **E24→A23** ; pont **B20–A20** (haut de R5) |
| **GND** | rail R ; fils **D1→R2**, **G1→R3**, **K1→R4**, **F24→R23** ; ponts **F7–F8–F9–F10–F11–F12** puis fil **F12→R12** (CLK1, RST1, D1, SET1, VSS) ; fils **I8→R8** (CLK2) et **I10→R10** (D2) |
| G13 (réarmement + LED) | fil **L1→L8** ; ponts **L8–L9** et **I9–J9–K9–L9** (RST2) ; R3 en L9 ; fil **L9→N20** (grille Q4) |
| G4 (blocage) | fil **M1→J11** ; ponts **I11–J11–K11** (SET2) ; R4 en K11 |
| Bas de R3 et R4 | ponts **Q9–R9** et **P11–Q11–R11** |
| Sortie du PIR | fil **D24→H14** (haut de R1) |
| Grille de Q1 | ponts **M13–M14–N14** (R1, R2, G de Q1) ; pont **Q13–R13** (bas de R2) |
| Q1 → USER_SWC | fil **N15→O1** (drain de Q1) |
| Q1 → Q3 | ponts **N16–O16–P16** (source Q1 = drain Q3) |
| Q̄2 → Q3 | fil **I7→P15** (broche 12 → grille Q3) |
| Source de Q3 | ponts **P14–Q14–R14** |
| LED | fil **F20→L24** (bas de R5 → anode) ; fil **N21→M24** (drain Q4 → cathode) ; ponts **N22–O22–P22–Q22–R22** (source Q4) |

Broches libres du CD4013 : 1 (F5), 2 (F6) et 13 (I6) : **ne rien souder dessus**.

## 3. Ordre de montage

1. Rails (colonnes A et R), support DIP-14, connecteurs.
2. Résistances, puis transistors.
3. Ponts, puis fils.
4. Contrôle visuel à la loupe : aucun pont entre **I8, I9 et I10** (GND / RST2 / GND), ni entre **I11** et une pastille voisine.

## 4. Tests avant de brancher la cam (CD4013 retiré)

| Test | Mesure | Attendu |
|---|---|---|
| Court-circuit | Ohmmètre entre rail A et rail R | > 100 kΩ |
| Masse | Continuité R ↔ F11, I8, I10, P14, N22 | ≈ 0 Ω |
| VBAT | Continuité A ↔ I5, E24, B20 | ≈ 0 Ω |
| Pull-downs | Résistance L1 ↔ R, M1 ↔ R | ≈ 120 kΩ |
| Grille Q1 | Résistance N14 ↔ R | ≈ 1 MΩ |

Puis : CD4013 dans le support (encoche côté ligne 5), LiPo sur X1, et les tests T7 à T10
de [tests_breadboard.md](../docs/tests_breadboard.md) avec la LED rouge sur X6.
Enfin, la cam sur X2, X3, X4 et un cycle complet : PIR → photo → délai → réarmement.
