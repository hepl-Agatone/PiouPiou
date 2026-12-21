# PiouPiou : nichoir connecté

Projet SmartCities 2026-2027 (HEPL). Un nichoir qui photographie les oiseaux à chaque passage,
pour **moins de 50 €** et **6 mois d'autonomie** sur batterie.

Un capteur PIR rallume une caméra ESP32 **complètement éteinte** au repos. La photo, prise avec un éclairage
infrarouge, part en MQTT vers un Raspberry Pi qui la stocke dans MariaDB et l'affiche dans une galerie web.

## Architecture

```mermaid
flowchart LR
    subgraph N["Nœud (dans le nichoir)"]
        PIR[PIR SR602] --> AND[IRLZ44N + 2N7000<br/>porte ET]
        FF[CD4013<br/>armé / bloqué] -->|Q̄2| AND
        AND -->|faux appui PWR| CAM[TimerCam<br/>ESP32 + OV3660 + RTC]
        CAM -->|G4 bloque / G13 réarme| FF
        CAM -->|G13| IR[LED IR]
        BAT[LiPo 2000 mAh] -.-> PIR & FF & CAM
    end
    subgraph P["Raspberry Pi"]
        MQ[Mosquitto] --> L[listener.py] --> DB[(MariaDB)]
        L --> FS[photos .jpg]
        DB --> W[app.py Flask]
        FS --> W
    end
    CAM -->|Wi-Fi / MQTT| MQ
    W -->|HTTP :5000| U[Navigateur]
```

## Fonctionnement

1. **Repos** : l'ESP32 est hors tension. Seuls la RTC, le PIR et le CD4013 consomment (≈ 23 µA).
2. **Un oiseau bouge** : si la bascule est armée, le PIR et Q̄2 rendent passants les deux transistors en série,
   qui « appuient » électroniquement sur le bouton d'allumage (USER_SWC).
3. **Photo** : l'ESP32 bloque le PIR, prend la photo avec la LED IR, l'envoie en MQTT avec le niveau de batterie.
4. **Délai de 5 min** : la carte se coupe ; le PIR reste bloqué par la 2ᵉ bascule, même si l'oiseau reste dans le nid.
5. **Réarmement** : la RTC rallume la carte un instant pour réactiver le PIR.
6. **Heartbeat** : une fois par jour, la RTC rallume la carte pour envoyer le niveau de batterie.

## Contenu du dépôt

| Dossier | Contenu |
|---|---|
| [`firmware/`](firmware/) | Code de la TimerCam (Arduino) et codes de test par palier |
| [`server/`](server/) | Raspberry Pi : listener MQTT, base MariaDB, galerie Flask |
| [`hardware/`](hardware/) | Méthode de réveil V4, nomenclature, câblage breadboard, plan de soudure, boîtier 3D |
| [`docs/`](docs/) | Tests sur breadboard, mesures, rapport |
| [`labs/pico/`](labs/pico/) | Labos du cours sur Raspberry Pi Pico |

## Messages MQTT

| Topic | Contenu |
|---|---|
| `nichoir/<id>/event` | `{"type":"pir","seq":42,"batt_mv":3920,"batt_pct":78,"rssi":-61,"photo":true}` |
| `nichoir/<id>/photo/<seq>` | JPEG binaire, même `seq` que l'événement |

`type` vaut `pir`, `heartbeat` ou `low_batt`.

## Démarrage rapide

1. **Serveur** : suivre [`server/README.md`](server/README.md) (Mosquitto, MariaDB, Flask).
2. **Firmware** : suivre [`firmware/README.md`](firmware/README.md), puis se connecter au Wi-Fi **Nichoir-Setup**
   pour choisir le réseau et l'adresse du Pi.
3. **Hardware** : câbler selon [`hardware/`](hardware/), batterie branchée, USB débranché.

## Avancement

- [x] Méthode de réveil V4 validée sur breadboard, tests T1–T10 ([détails](docs/tests_breadboard.md))
- [x] Firmware : séquences PIR / fin du délai / heartbeat, Wi-Fi rapide ([bilan](docs/bilan_energetique.md))
- [x] Serveur : listener, base de données, galerie
- [x] Palier 1 : l'ESP32 pilote la bascule
- [x] Palier 2 : extinction et réveil par la RTC sur LiPo
- [x] Palier 3 : cycle complet sans Wi-Fi (USER_SWC soudé)
- [x] Palier 4 : firmware final et Raspberry Pi (photo reçue dans la galerie, sur batterie)
- [x] Une seule LiPo pour tout, résistances finales
- [x] Commande de l'éclairage par MOSFET sur G13 (LED de test)
- [x] Choix de la LED (IR si la caméra voit l'infrarouge, sinon blanche)
- [x] Mesures de consommation et bilan d'autonomie
- [x] Breakout soudée (test OK le 18/12)
- [ ] Boîtier imprimé et intégration dans le nichoir (STL prêt)
- [ ] Rapport

## Équipe

- Oscar Agatone
- Mathéo Waauf
