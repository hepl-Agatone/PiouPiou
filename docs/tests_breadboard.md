# Tests sur breadboard – méthode V4

Validation progressive, un bloc à la fois. Alimentation : LiPo. Mesures au voltmètre, LED témoin
(1 kΩ depuis le rail +, cathode sur le drain de Q1) qui s'allume quand le « bouton » est appuyé.
Câblage : [`hardware/cablage_v4.md`](../hardware/cablage_v4.md).

## T1–T10 : circuit seul (sans TimerCam)

| Test | Action | Attendu | Statut |
|---|---|---|---|
| T1 | Alimentation, CD4013 seul | VDD = VBAT (broche 14), VSS = 0 V | ✅ |
| T2 | SET2 (16j) à + puis retiré | Q̄2 = 0 V | ✅ |
| T3 | RESET2 (14j) à + puis retiré | Q̄2 ≈ VBAT | ✅ |
| T4 | PIR seul, main devant | OUT ≈ 3 V pendant ≈ 2 s, puis 0 V | ✅ |
| T5 | Grille Q1 avec 1,2 kΩ / 2,2 kΩ | Suit la sortie du PIR | ✅ |
| T6 | Q1 seul (source à la masse), PIR actif | LED témoin allumée | ✅ |
| T7 | Q1 + Q3 en série, armé (Q̄2 = 1) | Source Q1 ≈ 0 V, LED allumée | ✅ |
| T8 | Bloqué (Q̄2 = 0), main devant | LED éteinte | ✅ |
| T9 | Réarmement, main devant | LED allumée de nouveau | ✅ |
| T10 | Cycle complet : armé → bloqué → réarmé | Conforme aux 3 états | ✅ |

## Paliers avec la TimerCam

Codes : [`firmware/tests/`](../firmware/tests/).

| Palier | Objectif | Statut |
|---|---|---|
| 1 | L'ESP32 pilote la bascule (G13 = bloquer, G4 = réarmer) | ✅ |
| 2 | Extinction (G33 = 0) et réveil par le timer du BM8563, sur LiPo | ✅ réveil après 32 s |
| 3 | Cycle complet sans Wi-Fi : réveil PIR → blocage → réarmement RTC → heartbeat | ✅ cycle complet sur 2 LiPo |
| 4 | Firmware final : photo, Wi-Fi, MQTT vers le Pi | ✅ photo ≈ 17 ko reçue et affichée dans la galerie |

## Matériel final

| Test | Résultat | Statut |
|---|---|---|
| Une seule LiPo pour la TimerCam, le PIR et le CD4013 | Une photo toutes les 5 min avec du mouvement, aucun redémarrage | ✅ 11/12/2026 |
| Résistances finales (1 MΩ grille Q1, 120 kΩ sur G4 et G13) | Même comportement, blocage tenu pendant le délai | ✅ 11/12/2026 |
| Éclairage par Q4 (IRLZ44N) sur G4, LED rouge de test | Flash ≈ 0,3 s pendant la photo, après l'allumage de la carte | ✅ 14/12/2026 |
| Consommation (Nordic PPK2, source 3,9 V) | Veille 18,7 µA ; cycle photo 0,53 C (3,5 s) ; fin de délai 78 mC ([bilan](bilan_energetique.md)) | ✅ 17/12/2026 |
| La caméra voit-elle l'infrarouge (télécommande dans le noir) | | ⏳ |

## Problèmes rencontrés et solutions

| Problème | Cause | Solution |
|---|---|---|
| Reset sans effet, SET1 à 4 V | Fil de SET1 relié au rail + | Entrées de la bascule 1 à la masse |
| Q à 3,25 V malgré RESET = 1 | CD4013 monté en miroir (broche 1 en 13e) | Repérage de l'encoche, plan recalé |
| V3 : PIR muet, sortie à 0,8 V | PIR alimenté par Q̄2 : la sortie du CD4013 ne fournit pas le courant | Abandon de V3, passage à la porte ET V4 |
| LED témoin inversée | Patte de résistance contre la languette (drain) de l'IRLZ44N | IRLZ44N redressé, languette dégagée |
| 1,5 V entre les deux transistors | Fil de pontage 22g → rail − oublié, 2N7000 mal orienté | Fil retiré, 2N7000 remis S-G-D |
| Aucune détection | PIR défectueux (OUT bloqué à 0 V) | PIR remplacé |
| Mesures incohérentes | Mauvais trou mesuré (13d au lieu de 13g) | Mesure au plus près de la broche |
| Grille ≈ 2,1 V seulement | Pont 1,2 kΩ / 2,2 kΩ divise la sortie du PIR | Pull-down de 1 MΩ dans la version finale |
| Palier 3 : 3 clignotements à chaque passage, PIR jamais bloqué | Le code du palier 2 était encore dans la carte | Téléversement de `palier3_cycle` |
| Palier 3 : pas de heartbeat | Alarme programmée une seule fois (drapeau en NVS conservé d'un ancien téléversement) | Alarme reprogrammée à chaque réveil PIR |
| Palier 4 : rien n'arrive sur le Pi | Adresse MQTT par défaut d'un autre broker (192.168.2.106) | IP du Pi par défaut, portail rouvert après effacement de la flash |
| Palier 4 : événement reçu, photo jamais | Wi-Fi coupé juste après l'envoi : la fin du JPEG restait dans le tampon TCP | Attente de 300 ms (`netDrain`) avant la coupure |
| Palier 4 : `Unknown column 'event_id'` | Ancienne table `photos` gardée par `CREATE TABLE IF NOT EXISTS` | Ancienne table renommée, schéma rechargé |
| Palier 4 : `Access denied for user 'nichoir'` | Utilisateur MariaDB existant avec un autre mot de passe | `ALTER USER` |
| Plus aucune photo, rail + débranché un moment | CD4013 sans alimentation : réarmement perdu, état aléatoire au retour | Fil rebranché, appui PWR, réarmement RTC 5 min plus tard |
| Sur batterie, un appui bref sur PWR ne fait rien | La carte doit rester alimentée le temps que l'ESP32 démarre et tienne G33 | Appui d'≈ 2 s (le PIR, lui, reste actif plusieurs secondes) |
| Photos envoyées mais jamais reçues | Faute de frappe dans le portail : broker 192.168.2.44 au lieu du Pi | Trace `WiFi … -> broker …` au démarrage, portail refait |
| PPK2 : 1,5 A en continu à la mise sous tension | Connecteur de la TimerCam branché à l'envers | Sortie coupée aussitôt ; la cam a survécu |
| Cycles photo de 7 à 9 s sous PPK2 | RTC sans heure après coupure → tentative NTP de 3 s à chaque réveil | Une seule tentative, heure provisoire en cas d'échec |
| Pi injoignable après avoir fixé son IP | Adresse 192.168.2.25 déjà prise par un autre appareil du labo | Retour au DHCP ; la cam retrouve le Pi par mDNS (`PiouPiou.local`) |
| Palier 2 ne démarre pas sur LiPo | La TimerCam ne s'allume que via le bouton PWR | Premier démarrage par le bouton, ensuite la RTC prend le relais |

Historique des tests de la méthode V2 (deux bascules) : voir l'historique Git de ce fichier.
