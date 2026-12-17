# Simon sur ESP32

Un jeu Simon construit sur un ESP32 avec 4 LEDs, 4 boutons et un buzzer : la carte joue une séquence de LEDs et de notes, le joueur la rejoue, et la séquence s'allonge d'une LED à chaque manche réussie. Projet IoT, Ynov.

Le jeu complet tourne aujourd'hui sur la carte seule (`simon_solo`). La suite relie la carte à un PC par MQTT, pour afficher les scores sur une page web et pouvoir appuyer sur les boutons à distance (voir [l'architecture](doc/architecture.md)).

## Schéma de câblage

<img src="https://github.com/user-attachments/assets/e3ee0f0f-f8c7-4b86-a1e1-a36beb6526f1" alt="Schéma de câblage de Simon sur ESP32" width="100%">

## Brochage

| Broche ESP32 | Composant | Fonction | Remarque |
|---|---|---|---|
| GPIO 23 | LED rouge | Sortie | Résistance 220 Ω en série |
| GPIO 22 | LED verte | Sortie | idem |
| GPIO 21 | LED bleue | Sortie | idem |
| GPIO 19 | LED jaune | Sortie | idem |
| GPIO 32 | Bouton rouge | Entrée | `INPUT_PULLUP`, l'autre patte va au GND |
| GPIO 33 | Bouton vert | Entrée | idem |
| GPIO 25 | Bouton bleu | Entrée | idem |
| GPIO 26 | Bouton jaune | Entrée | idem |
| GPIO 27 | Buzzer passif (+) | Sortie PWM | Le (–) va au GND |
| GND | Cathodes des LEDs, boutons, buzzer | Masse | |

Le détail (broches évitées, valeurs des résistances, schémas par composant) est dans [doc/brochage.md](doc/brochage.md) et [doc/cablage.md](doc/cablage.md).

## Démarrage rapide

```bash
brew install arduino-cli
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index && arduino-cli core install esp32:esp32

ls /dev/cu.*   # repérer le port de la carte
arduino-cli compile --fqbn esp32:esp32:esp32 simon_solo
arduino-cli upload -p /dev/cu.usbserial-XXXX --fqbn esp32:esp32:esp32 simon_solo
```

Si le câblage est neuf, commence par les sketches de [test/](test/README.md) : LED rouge, 4 LEDs, boutons, séquence. Le détail des étapes est dans [doc/mise-en-route.md](doc/mise-en-route.md).

## Contenu du dépôt

```
simon_solo/     jeu complet sur l'ESP32 seul
test/           sketches de test, un par composant puis la séquence
doc/            documentation
```

## Documentation

| Fichier | Contenu |
|---|---|
| [doc/brochage.md](doc/brochage.md) | tableau des broches, broches évitées et pourquoi |
| [doc/cablage.md](doc/cablage.md) | schéma de chaque composant, ordre de câblage et de test |
| [doc/composants.md](doc/composants.md) | liste du matériel, valeurs des résistances |
| [doc/mise-en-route.md](doc/mise-en-route.md) | installer les outils, envoyer un sketch |
| [doc/jeu-solo.md](doc/jeu-solo.md) | règles, vitesse, sons, animations, réglages |
| [doc/tests.md](doc/tests.md) | les 4 sketches de test et ce qu'ils doivent donner |
| [doc/depannage.md](doc/depannage.md) | problèmes courants et solutions |
| [doc/architecture.md](doc/architecture.md) | la carte seule aujourd'hui, la version MQTT ensuite |
