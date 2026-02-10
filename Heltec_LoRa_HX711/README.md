# Système de pesée sans fil LoRa avec Heltec V3 et HX711

Ce projet permet de transmettre les données de poids d'un capteur HX711 via LoRa entre deux cartes Heltec WiFi LoRa 32 V3.

## 📦 Matériel requis

### Émetteur
- 1x Heltec WiFi LoRa 32 V3
- 1x Module HX711
- 1x Cellule de charge (1kg, 5kg, 10kg, etc.)
- Câbles de connexion
- Antenne LoRa 868MHz

### Récepteur
- 1x Heltec WiFi LoRa 32 V3
- Antenne LoRa 868MHz

## 🔌 Câblage

### Connexion HX711 → Heltec V3 (Émetteur)

```
HX711          Heltec LoRa V3
─────          ──────────────
VCC    ────────►  3.3V
GND    ────────►  GND
DT     ────────►  GPIO 7
SCK    ────────►  GPIO 6
```

### Connexion Cellule de charge → HX711

```
Cellule de charge (4 fils)    HX711
─────────────────────────     ─────
Rouge (E+)      ──────────►   E+
Noir  (E-)      ──────────►   E-
Blanc (A-)      ──────────►   A-
Vert  (A+)      ──────────►   A+
```

> **Note**: Les couleurs peuvent varier selon le fabricant. Consultez la documentation de votre cellule de charge.

### Schéma de câblage

```
                    ┌─────────────────┐
                    │   HELTEC V3     │
                    │                 │
   ┌────────┐       │  ┌──────────┐   │
   │ HX711  │       │  │   OLED   │   │
   │        │       │  │  128x64  │   │
   │ VCC ───┼───────┼──┤ 3.3V     │   │
   │ GND ───┼───────┼──┤ GND      │   │
   │ DT  ───┼───────┼──┤ GPIO 7   │   │
   │ SCK ───┼───────┼──┤ GPIO 6   │   │
   │        │       │  └──────────┘   │
   │ E+ E-  │       │                 │    ┌─────────┐
   │ A+ A-  │       │          LORA ──┼────┤ Antenne │
   └───┬────┘       │                 │    └─────────┘
       │            └─────────────────┘
   ┌───┴────┐
   │ Cellule│
   │  de    │
   │ charge │
   └────────┘
```

## ⚙️ Configuration Arduino IDE

### 1. Installation du support Heltec

1. Ouvrir **Arduino IDE**
2. Aller dans **Fichier > Préférences**
3. Ajouter cette URL dans "URL de gestionnaire de cartes supplémentaires":
   ```
   https://github.com/Heltec-Aaron-Lee/WiFi_Kit_series/releases/download/0.0.9/package_heltec_esp32_index.json
   ```
4. Aller dans **Outils > Type de carte > Gestionnaire de cartes**
5. Rechercher "Heltec" et installer **Heltec ESP32 Series Dev-boards**

### 2. Installation de la bibliothèque HX711

1. Aller dans **Outils > Gérer les bibliothèques**
2. Rechercher "HX711"
3. Installer **HX711 by Bogdan Necula** (ou "HX711 Arduino Library")

### 3. Configuration de la carte

| Paramètre | Valeur |
|-----------|--------|
| Carte | WiFi LoRa 32(V3) / Wireless Shell(V3) |
| Upload Speed | 921600 |
| CPU Frequency | 240MHz |
| Core Debug Level | None |
| Erase All Flash | Disabled |
| LoRaWAN Region | REGION_EU868 |

## 🚀 Utilisation

### Téléversement

1. **Émetteur**: Ouvrir `Transmitter_HX711/Transmitter_HX711.ino` et téléverser sur la première carte
2. **Récepteur**: Ouvrir `Receiver/Receiver.ino` et téléverser sur la seconde carte

### Calibration du capteur

Le facteur de calibration par défaut est `420.0`. Pour le calibrer précisément:

1. Téléverser le code émetteur
2. Ouvrir le moniteur série (115200 baud)
3. Sans charge, la lecture devrait être ~0g
4. Placer un poids connu (ex: 100g)
5. Ajuster `CALIBRATION_FACTOR` dans le code:
   - Si lecture trop haute → augmenter le facteur
   - Si lecture trop basse → diminuer le facteur

```cpp
#define CALIBRATION_FACTOR  420.0  // À ajuster
```

## 📡 Configuration LoRa

Les paramètres LoRa sont configurés pour l'Europe (868 MHz):

| Paramètre | Valeur | Description |
|-----------|--------|-------------|
| Fréquence | 868 MHz | Bande ISM Europe |
| Bandwidth | 125 kHz | Largeur de bande |
| Spreading Factor | SF7 | Compromis vitesse/portée |
| Coding Rate | 4/5 | Correction d'erreurs |
| TX Power | 14 dBm | Puissance d'émission |

### Changement de fréquence (autres régions)

```cpp
// Europe
#define RF_FREQUENCY 868E6

// USA
#define RF_FREQUENCY 915E6

// Asie
#define RF_FREQUENCY 433E6
```

## 📊 Format des données

Les données sont transmises au format texte:

```
W:123.45;C:001
```

| Champ | Description |
|-------|-------------|
| W | Poids en grammes |
| C | Numéro de paquet |

## 🖥️ Affichage OLED

### Émetteur
```
┌────────────────────────┐
│ EMETTEUR LoRa HX711    │
│────────────────────────│
│                        │
│      123.4 g           │
│                        │
│ Pkt: 15 │ Pret         │
└────────────────────────┘
```

### Récepteur
```
┌────────────────────────┐
│ RECEPTEUR LoRa      OK │
│────────────────────────│
│                        │
│      123.4 g           │
│                        │
│ RSSI:-45 SNR:8         │
│ Pkt#15 │ Total:15      │
└────────────────────────┘
```

## 🔧 Dépannage

### HX711 non détecté
- Vérifier le câblage (DT/SCK)
- Vérifier l'alimentation 3.3V
- Essayer d'inverser DT et SCK

### Pas de réception LoRa
- Vérifier que les antennes sont connectées
- S'assurer que les paramètres LoRa sont identiques
- Réduire la distance pour tester
- Vérifier la fréquence (868 MHz EU / 915 MHz US)

### Valeurs de poids instables
- Stabiliser mécaniquement la cellule de charge
- Augmenter le nombre de moyennes (`scale.get_units(20)`)
- Vérifier les connexions du HX711

### Écran OLED ne s'allume pas
- Le pin Vext doit être mis à LOW pour alimenter l'écran
- Vérifier que le code d'initialisation est exécuté

## 📝 Licence

Ce projet est sous licence MIT - voir le fichier LICENSE pour plus de détails.

## 🙏 Crédits

- [Heltec Automation](https://heltec.org/) - Fabricant de la carte
- [HX711 Library](https://github.com/bogde/HX711) - Bibliothèque du capteur
