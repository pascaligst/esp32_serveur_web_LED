# ESP32 - Provisioning WiFi + Contrôle LED (application Android incluse)

Système complet en deux parties :

1. **Firmware ESP32** (`esp32/led_server/led_server.ino`)
   - Démarre un point d'accès WiFi `ESP32-Setup` (mot de passe : `12345678`).
   - Reçoit le SSID et le mot de passe du réseau WiFi depuis l'application Android (`POST /configure`).
   - Se connecte au réseau, enregistre les identifiants en mémoire (NVS) et renvoie son adresse IP.
   - Bascule en serveur web : page HTML de contrôle de la LED intégrée (GPIO 2), accessible aussi depuis n'importe quel navigateur.
   - Reconnexion automatique au réseau mémorisé au démarrage et en cas de coupure.
   - mDNS : la page est aussi joignable via `http://esp32-led.local`.

2. **Application Android** (`android/`) — projet Android Studio (Kotlin, sans dépendance externe)
   - Ouvre les réglages WiFi pour connecter le téléphone au réseau `ESP32-Setup`.
   - Envoie le SSID/mot de passe à l'ESP32 et affiche l'adresse IP de connexion.
   - Pilote ensuite la LED (Allumer / Éteindre / État) sur le réseau WiFi.

## Matériel

- Carte ESP32 (DevKit, WROOM...) — LED intégrée sur **GPIO 2** pour la plupart des cartes
  (modifiable via `LED_PIN` dans le sketch).
- Un téléphone Android 8.0+ pour l'application.

## 1. Flasher l'ESP32

1. Installer l'IDE Arduino et le support des cartes ESP32
   (Boards Manager : « esp32 by Espressif Systems »).
2. Ouvrir `esp32/led_server/led_server.ino`.
3. Sélectionner la carte **ESP32 Dev Module** et le port série.
4. Téléverser, puis ouvrir le Moniteur série à **115200 bauds** pour suivre les logs.

Au premier démarrage, la console affiche :

> Note : l'AP de l'ESP32 utilise le sous-réseau dédié `192.168.94.x` pour éviter tout
> conflit avec le LAN de votre box (souvent `192.168.0.x`, `192.168.1.x` ou `192.168.4.x`).
```
Point d'acces "ESP32-Setup" actif, IP : 192.168.94.1
Pas de connexion WiFi. Ouvrez http://192.168.94.1/setup pour configurer.
```

## 2. Compiler l'application Android

Un APK ne peut pas être fourni directement : il se compile avec le projet Android Studio :

1. Installer [Android Studio](https://developer.android.com/studio) (qui inclut le JDK et le SDK).
2. **File > Open** et sélectionner le dossier `android/`.
3. Laisser la synchronisation Gradle se terminer (Android Studio télécharge Gradle 8.7 et l'AGP 8.5.2 automatiquement).
4. **Build > Build Bundle(s) / APK(s) > Build APK(s)** → l'APK est généré dans
   `android/app/build/outputs/apk/debug/app-debug.apk`.
5. Transférer l'APK sur le téléphone et l'installer (autoriser « sources inconnues » si demandé).

## 3. Utilisation

1. Alimenter l'ESP32 : il diffuse le réseau `ESP32-Setup`.
2. Dans l'application, appuyer sur **« Connecter le téléphone à l'ESP32 »** et rejoindre
   `ESP32-Setup` (mot de passe `12345678`).
3. Saisir le SSID et le mot de passe de votre box, puis **« Envoyer les identifiants »**.
   (La page de configuration de l'ESP32 est accessible à `http://192.168.94.1/setup`
   dès que le téléphone est connecté au réseau `ESP32-Setup`.)
4. L'application affiche l'**adresse IP** de l'ESP32 (ex. `192.168.1.42`).
5. Reconnecter le téléphone à votre box, saisir/valider l'IP dans la section
   **« Contrôle de la LED »** et piloter la LED. La page est également ouvrable dans un
   navigateur à la même adresse (ou `http://esp32-led.local`).

> Astuce : si l'envoi échoue alors que le téléphone est bien sur `ESP32-Setup`,
> désactiver temporairement les données mobiles (Android peut router le trafic HTTP
> vers la 4G quand le WiFi n'a pas d'accès Internet).

## API du serveur ESP32

| Route | Méthode | Description |
|---|---|---|
| `/` | GET | Page web de contrôle de la LED |
| `/setup` | GET | Page de configuration (formulaire WiFi) |
| `/configure` | POST | `ssid` + `pass` (form-urlencoded) → connexion au réseau |
| `/led?state=on\|off` | GET | Allume/éteint la LED |
| `/status` | GET | JSON : `{led, ip, ssid, connected}` |

## Structure du dépôt

```
esp32-led-provisioning/
├── esp32/led_server/led_server.ino    # Firmware Arduino ESP32
├── android/                           # Projet Android Studio (Kotlin)
└── README.md
```
