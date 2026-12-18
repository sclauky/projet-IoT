# Simon : objet ESP32 + broker Mosquitto + serveur Mac

Tout passe par le partage de connexion du téléphone (« iPhone Mayel »). Le Mac héberge le broker MQTT, le serveur du jeu et la page web.

## Une seule fois
```bash
brew install mosquitto
cd serveur && npm install && cd ..
arduino-cli lib install "PubSubClient" "ArduinoJson"
```
Dans `simon_objet/secrets.h`, remplace `BROKER_NOM` par le résultat de `scutil --get LocalHostName`.

## À chaque session (3 terminaux)
1. Broker : `mosquitto -c broker/mosquitto.conf -v`
   (n'utilise pas `brew services` : sa config par défaut n'écoute que le Mac lui-même)
2. Serveur : `cd serveur && npm start`
3. Page web : http://localhost:3000

Le Mac doit être connecté au partage de connexion (iPhone : « Maximiser la compatibilité », l'ESP32 est en 2,4 GHz). Accepte les fenêtres du pare-feu macOS pour mosquitto et node.

## Envoyer le firmware
```bash
arduino-cli compile --fqbn esp32:esp32:esp32 simon_objet
arduino-cli upload -p /dev/cu.usbserial-XXXX --fqbn esp32:esp32:esp32 simon_objet
arduino-cli monitor -p /dev/cu.usbserial-XXXX -c baudrate=115200
```

## Observer et piloter en MQTT
```bash
mosquitto_sub -h localhost -t 'simon/#' -v                                  # tout voir passer
mosquitto_pub -h localhost -t simon/jeu/cmd/lancer -m '{}'                  # lancer une partie
mosquitto_pub -h localhost -t simon/jeu/cmd/appui  -m '{"b":1}'             # appui à distance (vert)
```

## Sans la carte
`cd serveur && npm run simulateur` (touches 1 à 4) ou `npm run bot` (joue tout seul).

Protocole et liste des topics : `protocole.md`.
