# 🌬️ Smart Air Monitor and Purifier

![Arduino](https://img.shields.io/badge/Arduino-Uno-00979D?logo=arduino&logoColor=white)
![Language](https://img.shields.io/badge/C%2B%2B-Arduino-blue)
![License](https://img.shields.io/badge/License-MIT-green)
![Version](https://img.shields.io/badge/version-1.0.0-orange)

Système intelligent de **surveillance et d'amélioration de la qualité de l'air intérieur**. Il détecte automatiquement les conditions défavorables (gaz combustibles, chaleur, humidité excessive) et active une ventilation pour renouveler l'air.

> 📷 *Ajoutez ici une photo ou une vidéo du montage : `docs/images/montage.jpg`*
>
> `![Montage](docs/images/montage.jpg)`

---

## ✨ Fonctionnalités

- **Mesure en continu** de la qualité de l'air (MQ-5), de la température et de l'humidité (DHT22), toutes les 2,5 secondes.
- **Ventilation automatique** par deux relais commandant les ventilateurs.
- **Hystérésis** : seuils d'activation et de désactivation différents pour éviter les démarrages et arrêts répétitifs.
- **Écran LCD I2C 16×2** : mesures et état de la ventilation en direct.
- **Deux LED** : verte (fonctionnement normal) et rouge (ventilation active).
- **Mode sécurité** : si le DHT22 ne répond plus, la ventilation est activée par précaution et un message d'erreur s'affiche.

## 🧰 Matériel

| Quantité | Composant | Rôle |
|---|---|---|
| 1 | Arduino Uno | Unité de traitement |
| 1 | Capteur de gaz MQ-5 | Détection de gaz combustibles |
| 1 | Capteur DHT22 | Température et humidité |
| 1 | Module relais 2 canaux (logique inversée) | Commande des ventilateurs |
| 1–2 | Ventilateurs + alimentation adaptée | Renouvellement de l'air |
| 1 | Écran LCD 16×2 avec module I2C | Affichage |
| 2 | LED (verte et rouge) | Signalisation |
| 2 | Résistances 220 Ω | Protection des LED |
| 1 | Résistance 10 kΩ | Rappel DHT22 (si capteur non monté sur module) |
| — | Breadboard et câbles | Câblage |

## 🔌 Câblage

| Composant | Broche Arduino |
|---|---|
| MQ-5 (AO) | A0 |
| DHT22 (DATA) | D2 |
| Relais IN1 / IN2 | D7 / D8 |
| LED verte / LED d'alarme | D5 / D6 |
| LCD I2C (SDA / SCL) | A4 / A5 |

Le tableau détaillé, l'alimentation des ventilateurs et les conseils pour l'écran sont dans [`docs/WIRING.md`](docs/WIRING.md).

## ⚙️ Logique de fonctionnement

| Grandeur | Activation de la ventilation | Désactivation |
|---|---|---|
| Gaz (valeur brute MQ-5) | ≥ 450 | ≤ 420 |
| Température | ≥ 31 °C | ≤ 29 °C |
| Humidité | ≥ 70 % | ≤ 65 % |

- La ventilation **démarre** dès qu'**une seule** condition d'activation est remplie.
- Elle **s'arrête** seulement quand **toutes** les grandeurs sont repassées sous leur seuil de désactivation.

```mermaid
flowchart TD
    A[Lecture MQ-5 + DHT22<br/>toutes les 2,5 s] --> B{DHT22 valide ?}
    B -- Non --> C[Ventilation ON<br/>Message DHT ERROR]
    B -- Oui --> D{Ventilation active ?}
    D -- Non --> E{Gaz ≥ 450 ou T ≥ 31 °C<br/>ou RH ≥ 70 % ?}
    E -- Oui --> F[Ventilation ON]
    E -- Non --> G[Affichage LCD]
    D -- Oui --> H{Gaz ≤ 420 et T ≤ 29 °C<br/>et RH ≤ 65 % ?}
    H -- Oui --> I[Ventilation OFF]
    H -- Non --> G
    F --> G
    I --> G
```

## 🚀 Installation

1. **Clonez** le dépôt :
   ```bash
   git clone https://github.com/<votre-utilisateur>/smart-air-monitor-purifier.git
   ```
2. **Installez les bibliothèques** via *Croquis ▸ Inclure une bibliothèque ▸ Gérer les bibliothèques* :
   - `LiquidCrystal I2C` (Frank de Brabander)
   - `DHT sensor library` (Adafruit)
   - `Adafruit Unified Sensor`
3. Ouvrez `src/air_system/air_system.ino` dans l'IDE Arduino.
4. Sélectionnez **Outils ▸ Type de carte ▸ Arduino Uno** et le bon port.
5. **Téléversez** le programme.

> Le dossier du croquis doit porter le même nom que le fichier `.ino` (`air_system`), comme l'exige l'IDE Arduino.

## 🎛️ Configuration

Les seuils se règlent au début du fichier `air_system.ino` :

```cpp
const int   AIR_ON_THRESHOLD   = 450;
const int   AIR_OFF_THRESHOLD  = 420;
const float TEMP_ON_C          = 31.0;
const float TEMP_OFF_C         = 29.0;
const float HUM_ON_PERCENT     = 70.0;
const float HUM_OFF_PERCENT    = 65.0;
const unsigned long SAMPLE_INTERVAL_MS = 2500;
```

La valeur du MQ-5 est une lecture brute (0–1023) qui varie d'un capteur à l'autre : suivez [`docs/CALIBRATION.md`](docs/CALIBRATION.md) avant l'usage.

## 🖥️ Affichage LCD

```
Air:312 T:24.5
RH:48% OK
```

| Message | Signification |
|---|---|
| `OK` | Air normal, ventilation arrêtée |
| `FANS ON` | Ventilation active |
| `DHT ERROR / FAN` | Capteur DHT22 illisible, ventilation forcée |

## 🛠️ Dépannage

| Problème | Piste de solution |
|---|---|
| Écran vide ou carrés noirs | Réglez le contraste (potentiomètre) ; essayez l'adresse `0x3F` |
| `DHT ERROR` permanent | Vérifiez le câblage de DATA (D2), l'alimentation et la résistance de rappel |
| Ventilateurs inversés (actifs au repos) | Votre relais est en logique directe : inversez `HIGH`/`LOW` dans `setVentilation()` |
| Valeur de gaz instable | Laissez le MQ-5 préchauffer ; voir `docs/CALIBRATION.md` |

## ⚠️ Avertissement de sécurité

Ce projet est un **outil pédagogique et de confort**. Le MQ-5 est un capteur économique, non étalonné et non certifié : il **ne remplace pas** un détecteur de gaz ou de monoxyde de carbone homologué. Ne vous en servez pas pour garantir la sécurité de personnes ou de biens. Tout branchement sur le secteur doit être réalisé par une personne qualifiée.

## 🗺️ Pistes d'amélioration

- Seuils réglables par potentiomètre ou boutons.
- Ajout d'un buzzer pour l'alarme sonore.
- Journalisation des données (carte SD, module RTC).
- Connectivité Wi-Fi/MQTT (ESP32) et tableau de bord à distance.
- Capteur de particules fines (PM2.5) ou de CO₂ (MH-Z19, SCD30).

## 📁 Structure du dépôt

```
smart-air-monitor-purifier/
├── src/air_system/air_system.ino   # Code source Arduino
├── docs/
│   ├── WIRING.md                   # Câblage détaillé
│   ├── CALIBRATION.md              # Calibration du MQ-5
│   └── images/                     # Photos et schémas
├── CHANGELOG.md
├── LICENSE
└── README.md
```

## 🤝 Contribuer

Les suggestions et corrections sont les bienvenues : ouvrez une *issue* ou proposez une *pull request* en décrivant clairement la modification et le matériel testé.

## 📄 Licence

Distribué sous licence **MIT**. Voir le fichier [`LICENSE`](LICENSE).

## 👤 Auteur

Greche Hamza : [@votre-utilisateur](https://github.com/HAmza13-g)
