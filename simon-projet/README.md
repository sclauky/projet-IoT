# Simon connecté

Jeu Simon sur ESP32 (4 LEDs, 4 boutons, 1 buzzer) piloté par un serveur qui tourne sur un Mac. L'objet ne fait que de l'entrée/sortie. Le Mac héberge le broker MQTT, la logique du jeu, les scores et la page web. Une partie peut se jouer sur les boutons de la carte ou à distance depuis la page.

Tout passe par le partage de connexion de l'iPhone (« iPhone Mayel »), sans box ni Internet.

## Architecture

```
 ESP32 (objet)  --MQTT-->  Mosquitto (Mac, port 1883)  <--MQTT--  serveur Node (Mac)
 boutons, LEDs, buzzer                                                  |
                                                                        | HTTP :3000 + WebSocket /web
                                                                        v
                                                                  page web (navigateur)
```

L'ESP32 et le serveur sont deux clients MQTT du même broker. Ils ne se parlent jamais directement. Le détail des messages est dans [`protocole.md`](protocole.md).

## Contenu du dossier

```
simon-projet/
├── protocole.md          contrat MQTT (topics, payloads, règles du jeu)
├── broker/
│   └── mosquitto.conf    config Mosquitto (écoute sur toutes les interfaces)
├── serveur/
│   ├── server.js         client MQTT, serveur HTTP et WebSocket
│   ├── game.js           logique du jeu et scores
│   ├── simulateur.js     faux objet pour tester sans la carte
│   └── public/index.html page web
└── simon_objet/
    ├── simon_objet.ino   firmware ESP32
    └── secrets.h         Wi-Fi et broker (non versionné)
```

## Brochage

| Fonction | GPIO | Remarque |
|---|---|---|
| LED rouge | 23 | résistance en série |
| LED verte | 22 | résistance en série |
| LED bleue | 21 | résistance en série (100 Ω conseillé, la bleue est la moins lumineuse) |
| LED jaune | 19 | résistance en série |
| Bouton rouge | 32 | entre le GPIO et GND, pull-up interne |
| Bouton vert | 33 | idem |
| Bouton bleu | 25 | idem |
| Bouton jaune | 26 | idem |
| Buzzer passif | 27 | PWM (LEDC) |

Les boutons n'ont pas de résistance externe : le firmware active la pull-up interne (`INPUT_PULLUP`), un appui lit donc `LOW`. Schéma complet et choix des broches : [`../doc/brochage.md`](../doc/brochage.md).

## Prérequis

- Mac avec Homebrew, Node.js 18 ou plus, Mosquitto, arduino-cli.
- Carte ESP32 DevKit V1 et son câble USB (câble de données, pas un câble de charge seul).
- iPhone avec le Partage de connexion, option « Maximiser la compatibilité » activée (l'ESP32 ne gère que le 2,4 GHz).

## Installation (une seule fois)

```bash
brew install mosquitto node arduino-cli
arduino-cli core install esp32:esp32
arduino-cli lib install "PubSubClient" "ArduinoJson"
cd serveur && npm install && cd ..
```

Crée ou complète `simon_objet/secrets.h` :

```cpp
#define WIFI_SSID "iPhone Mayel"
#define WIFI_PASS "<mot de passe du partage de connexion>"
#define BROKER_NOM "<nom du Mac>"          // scutil --get LocalHostName, sans .local
#define BROKER_IP_SECOURS ""               // IP du Mac si le nom ne se résout pas
#define MQTT_USER ""
#define MQTT_PASS ""
```

Ce fichier est ignoré par git. Ne le commite jamais.

## Lancer le projet

Le Mac doit être connecté en Wi-Fi à « iPhone Mayel » (voir le dépannage si ce n'est pas le cas).

1. Broker, dans un premier terminal :
   ```bash
   mosquitto -c broker/mosquitto.conf -v
   ```
   N'utilise pas `brew services` : sa config par défaut n'écoute que le Mac lui-même, l'ESP32 ne pourrait pas se connecter.
2. Serveur, dans un deuxième terminal :
   ```bash
   cd serveur && npm start
   ```
   La console affiche `Connecté au broker MQTT`.
3. Page web : http://localhost:3000
4. Firmware :
   ```bash
   arduino-cli board list                      # repère le port de la carte
   arduino-cli compile --fqbn esp32:esp32:esp32 simon_objet
   arduino-cli upload -p /dev/cu.usbserial-XXXX --fqbn esp32:esp32:esp32 simon_objet
   arduino-cli monitor -p /dev/cu.usbserial-XXXX -c baudrate=115200
   ```
   Le moniteur doit afficher `Wi-Fi OK`, puis `MQTT connecte`. La page passe à « Objet connecté ».

## Jouer

- Appuie sur un bouton de la carte, ou clique sur « Lancer une partie » : le jeu commence à 3 LEDs lentes, une LED de plus à chaque manche, avec une séquence de plus en plus rapide.
- Tu as 5 secondes pour chaque appui. Un mauvais bouton ou un délai dépassé met fin à la partie. Le score est le nombre de manches réussies.
- Les 4 pastilles de la page (ou les touches 1 à 4) font un appui à distance : la LED s'allume et la note sonne sur la carte.
- Meilleur score et 10 dernières parties sont gardés dans `serveur/donnees.json`.

## Tester sans la carte

```bash
cd serveur
npm run bot          # faux objet qui joue tout seul
npm run simulateur   # faux objet piloté au clavier (touches 1 à 4)
```

Observer et piloter en MQTT pur :

```bash
mosquitto_sub -h localhost -t 'simon/#' -v
mosquitto_pub -h localhost -t simon/jeu/cmd/lancer -m '{}'
mosquitto_pub -h localhost -t simon/jeu/cmd/appui -m '{"b":1}'
```

Variables d'environnement du serveur : `PORT` (3000), `MQTT_URL`, `MQTT_USER`, `MQTT_PASS`, `DONNEES` (chemin du fichier de scores).

## Dépannage

| Ce que tu vois | Cause probable | Solution |
|---|---|---|
| `Wi-Fi OK` n'apparaît jamais | Mauvais nom ou mot de passe, ou réseau en 5 GHz | Activer « Maximiser la compatibilité » et rester sur l'écran Partage de connexion pendant la première connexion |
| `Broker introuvable (….local)` | `BROKER_NOM` faux, ou mDNS bloqué | Renseigner `BROKER_IP_SECOURS` avec l'IP du Mac et renvoyer le firmware |
| `Broker x.x.x.x:1883 injoignable` | Mosquitto lancé sans la config, pare-feu, ou Mac et ESP32 pas sur le même réseau | Voir ci-dessous |
| La carte se connecte mais la page reste « Objet hors ligne » | Serveur et carte sur deux brokers différents | `mosquitto_sub -h localhost -t 'simon/#' -v` doit montrer `simon/objet/statut` |

Pour « injoignable », vérifie dans l'ordre :

```bash
lsof -iTCP:1883 -sTCP:LISTEN          # doit montrer *:1883, pas 127.0.0.1
ifconfig | grep "inet 172.20"         # IP du Mac sur le réseau du téléphone
nc -vz 172.20.10.x 1883               # avec l'IP trouvée : doit répondre succeeded
```

Le Mac et l'ESP32 doivent être dans le même sous-réseau, en `172.20.10.x`. Si le Mac affiche `192.0.0.2`, il est branché à l'iPhone par câble ou par un autre mode de partage : débranche le câble et reconnecte le Mac en Wi-Fi à « iPhone Mayel ». L'IP du Mac change à chaque reconnexion au partage : mets à jour `BROKER_IP_SECOURS` et renvoie le firmware si tu l'utilises.

## Sécurité

Le broker accepte les connexions anonymes (`allow_anonymous true`), ce qui convient pour un réseau de partage de connexion personnel. Pour l'utiliser ailleurs, active un fichier de mots de passe dans `broker/mosquitto.conf` (instructions en commentaire) et renseigne `MQTT_USER` et `MQTT_PASS`.
