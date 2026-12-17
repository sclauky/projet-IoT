# Brochage

Carte visée : ESP32 DevKit à 30 broches (type DevKit V1), où les broches portent l'étiquette `D23`, `D22`, etc. Les numéros ci-dessous sont des numéros de GPIO, ceux du code.

## Tableau des broches

| GPIO | Étiquette | Composant | Fonction | Remarque |
|---|---|---|---|---|
| 23 | D23 | LED rouge | Sortie | Résistance 220 Ω en série |
| 22 | D22 | LED verte | Sortie | idem |
| 21 | D21 | LED bleue | Sortie | idem, 100 Ω si elle brille trop peu |
| 19 | D19 | LED jaune | Sortie | idem |
| 32 | D32 | Bouton rouge | Entrée | `INPUT_PULLUP`, l'autre patte au GND |
| 33 | D33 | Bouton vert | Entrée | idem |
| 25 | D25 | Bouton bleu | Entrée | idem |
| 26 | D26 | Bouton jaune | Entrée | idem |
| 27 | D27 | Buzzer passif (+) | Sortie PWM | LEDC, le (–) va au GND |
| GND | GND | Cathodes, boutons, buzzer | Masse | Un rail GND commun sur la platine |

Dans le code, les couleurs sont numérotées de 0 à 3 dans l'ordre rouge, vert, bleu, jaune, et chaque bouton allume la LED de même numéro :

```cpp
constexpr uint8_t LEDS[4]    = {23, 22, 21, 19};   // rouge, verte, bleue, jaune
constexpr uint8_t BOUTONS[4] = {32, 33, 25, 26};   // même ordre
constexpr uint8_t PIN_BUZZER = 27;
```

## Broches évitées

| GPIO | Raison |
|---|---|
| 6 à 11 | Reliées à la mémoire flash, inutilisables |
| 0, 2, 12, 15 | Broches de démarrage (strapping) : un niveau forcé au boot peut empêcher la carte de démarrer ou de se programmer |
| 34 à 39 | Entrées seulement, sans pull-up interne : impossible de les utiliser pour des boutons sans résistance externe |
| 1 et 3 | Liaison série USB, utilisée par le moniteur série |
| 16 et 17 | Libres sur un module WROOM, mais prises par la PSRAM sur un module WROVER. Laissées libres |

Les GPIO 25, 26 et 27 font partie de l'ADC2, qui ne marche pas en lecture analogique quand le Wi-Fi est actif. Ça ne gêne pas ici, ces broches sont lues et écrites en numérique.

## Pourquoi pas de résistance sur les boutons

Un bouton est câblé entre la broche et le GND, et `pinMode(pin, INPUT_PULLUP)` active une résistance de pull-up interne d'environ 45 kΩ. Bouton relâché, elle tire la broche vers 3,3 V : on lit `HIGH`. Bouton appuyé, la broche est reliée au GND : on lit `LOW`. Le courant pendant l'appui est d'environ 70 µA, rien à protéger. C'est pourquoi la logique est inversée dans le code : `LOW` veut dire appuyé.

Sans pull-up, une broche laissée en l'air capte du bruit et lit des appuis au hasard. Une résistance externe n'est utile que sur les GPIO 34 à 39 (pas de pull-up interne) ou avec de très longs fils.

## Broches libres pour la suite

GPIO 4, 5, 13, 14, 16, 17 et 18 ne sont pas utilisées. Si on ajoute un écran I2C, les broches I2C par défaut (21 et 22) sont déjà prises par les LEDs : il faut appeler `Wire.begin(SDA, SCL)` avec deux broches libres, par exemple 13 et 14.
