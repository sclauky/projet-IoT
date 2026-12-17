# Mise en route

Les commandes ci-dessous utilisent arduino-cli sur Mac. L'IDE Arduino marche aussi, voir la fin de la page.

## Installer les outils

```bash
brew install arduino-cli
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
```

Le téléchargement du core esp32 est long (plusieurs centaines de Mo), il ne se fait qu'une fois.

## Trouver le port de la carte

Branche la carte, puis :

```bash
ls /dev/cu.*
```

Le port ressemble à `/dev/cu.usbserial-XXXX`, `/dev/cu.SLAB_USBtoUART` ou `/dev/cu.wchusbserial-XXXX`. Si tu hésites entre plusieurs lignes, débranche la carte et relance la commande : celle qui disparaît est la bonne.

Si aucun port n'apparaît, vérifie d'abord le câble (données et pas seulement charge). Ensuite, regarde la puce USB écrite sur la carte : une CP2102 demande le pilote Silicon Labs, une CH340 le pilote WCH.

## Compiler et envoyer un sketch

Le dossier d'un sketch porte le même nom que son fichier `.ino`, sinon la compilation échoue. Depuis la racine du dépôt :

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 simon_solo
arduino-cli upload -p /dev/cu.usbserial-XXXX --fqbn esp32:esp32:esp32 simon_solo
```

Pour un sketch de test, le chemin inclut `test/` :

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 test/test_boutons
arduino-cli upload -p /dev/cu.usbserial-XXXX --fqbn esp32:esp32:esp32 test/test_boutons
```

## Lire le moniteur série

```bash
arduino-cli monitor -p /dev/cu.usbserial-XXXX -c baudrate=115200
```

Ctrl + C pour quitter. Tous les sketches parlent à 115200 bauds.

## Avec l'IDE Arduino

Ouvre le fichier `.ino`, choisis la carte « ESP32 Dev Module » et le port, puis Téléverser. Ouvre le moniteur série à 115200 bauds.

## Versions du core esp32

Le son passe par le périphérique LEDC, dont l'écriture change entre le core 2.x et le core 3.x. Les sketches testent `ESP_ARDUINO_VERSION_MAJOR` et utilisent la bonne syntaxe dans les deux cas.
