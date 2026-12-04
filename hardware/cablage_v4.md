# Câblage breadboard V4, trou par trou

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
| 2,2 kΩ (1 MΩ en final) | 22c – rail − |
| LED témoin + 1 kΩ (tests seulement) | 1 kΩ rail + – 27b ; LED 27c (+) / 28c (−) |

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
| 14i, 16i | rail − via 2,2 kΩ (100 kΩ final) | Pull-down de G4 et G13 |
| Grove GND (noir) | rail − | Masse commune |
| 3b / 4b | rail + / rail − | Alimentation du PIR |
| 2b | 19a | Sortie du PIR |
| 24c | 22g | Source Q1 → drain Q3 |
| 20g | rail − | Source Q3 |
| 12h | 21g | Q̄2 (broche 12) → grille Q3 |
| 28d | 23c | LED témoin → drain Q1 (tests) |
| USER_SWC (fil soudé sur le bouton PWR) | 23c | Faux appui (palier 3 et suivants) |
| rail + / rail − | connecteur batterie TimerCam (SH1.0-2P) | Une seule LiPo pour tout |

Broche rouge « 5V » du Grove : **non branchée** (VSYS).
