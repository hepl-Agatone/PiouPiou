# Câblage breadboard V4, trou par trou

> Breadboard uniquement. Sur la carte soudée, G4 et G13 sont inversés : voir [`soudure_v4.md`](soudure_v4.md).

Breadboard de 30 colonnes, rangées a-e et f-j séparées par la rainure.
Rail du haut = côté rangée a, rail du bas = côté rangée j.

## Composants

| Composant | Trous |
|---|---|
| PIR SR602 | OUT 2a, + 3a, − 4a |
| CD4013 | broche 1 en 10e → broche 7 en 16e ; broche 14 en 10f → broche 8 en 16f (encoche côté colonne 10) |
| IRLZ44N (Q1) | G 22a, D 23a, S 24a (debout, inscription vers soi) |
| 2N7000 (Q3) | S 20f, G 21f, D 22f (face plate vers soi) |
| 1,2 kΩ | 19b – 22b |
| 1 MΩ | 22c – rail − |
| IRLZ44N (Q4, éclairage) | G 26f, D 27f, S 28f (inscription vers soi) |
| LED d'éclairage | cathode 27h, anode 29h |
| 47 Ω (IR) / 150 Ω (LED rouge de test) | 29i – rail + |

## Fils

| De | Vers | Rôle |
|---|---|---|
| LiPo + / − | rails + / − du haut | Alimentation |
| rail + haut / rail − haut | rail + bas / rail − bas | Ponts entre rails |
| 10j | rail + | VDD (broche 14) |
| 16a | rail − | VSS (broche 7) |
| 12a, 13a, 14a, 15a | rail − | CLK1, RESET1, D1, SET1 (bascule 1 inutilisée) |
| 13j, 15j | rail − | CLK2, D2 |
| 14j | Grove G4 (blanc) | RESET2 = réarmement |
| 16j | Grove G13 (jaune) | SET2 = blocage |
| 14i, 16i | rail − via 120 kΩ | Pull-down de G4 et G13 |
| 14h | 26g | G4 → grille de Q4 (éclairage) |
| 28g | rail − | Source de Q4 |
| Grove GND (noir) | rail − | Masse commune |
| 3b / 4b | rail + / rail − | Alimentation du PIR |
| 2b | 19a | Sortie du PIR |
| 24c | 22g | Source Q1 → drain Q3 |
| 20g | rail − | Source Q3 |
| 12h | 21g | Q̄2 (broche 12) → grille Q3 |
| USER_SWC (fil soudé sur le bouton PWR) | 23c | Faux appui (palier 3 et suivants) |
| rail + / rail − | connecteur batterie TimerCam (SH1.0-2P) | Une seule LiPo pour tout (validé) |

Broche rouge « 5V » du Grove : **non branchée** (VSYS).
