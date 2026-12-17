# Câblage

Le schéma complet est dans le [README](../README.md). Cette page détaille chaque bloc et l'ordre dans lequel le câbler.

## Les trois blocs

LED, avec sa résistance en série. L'anode est la patte longue, la cathode la patte courte.

```
GPIO 23 ──[ 220 Ω ]──►|── GND
                     anode → cathode
```

Bouton, entre la broche et la masse. Le pull-up interne fait le reste.

```
GPIO 32 ──┤ bouton ├── GND        pinMode(32, INPUT_PULLUP)
```

Buzzer passif, branché directement sur la broche.

```
GPIO 27 ──(+) buzzer (–)── GND
```

Les quatre LEDs ont leur propre résistance, elles ne la partagent pas. Toutes les masses reviennent sur un même rail GND de la platine, relié à une broche GND de la carte.

## Conseils pour la platine

Un bouton à 4 pattes a ses pattes reliées deux par deux. Placé à cheval sur le sillon central de la platine, chaque côté est isolé : une patte va au fil du GPIO, l'autre au rail GND. Mal orienté, il est en permanence fermé et la broche lit un appui constant.

Une LED qui ne s'allume pas est presque toujours à l'envers. Une résistance peut se placer côté anode ou côté cathode, le résultat est le même.

Le câble USB doit transporter des données, pas seulement du courant, sinon la carte s'alimente mais n'apparaît pas comme port série.

## Ordre de câblage et de test

On câble et on teste un bloc à la fois, avec le sketch de test qui correspond (voir [tests.md](tests.md)).

| Étape | On câble | On lance | On doit voir |
|---|---|---|---|
| 1 | LED rouge et sa résistance | `test_led_rouge` | La LED clignote, `ON` et `OFF` dans le moniteur |
| 2 | Les trois autres LEDs | `test_leds` | Les 4 LEDs clignotent ensemble |
| 3 | Les 4 boutons | `test_boutons` | Chaque bouton allume sa LED, une seule ligne par appui |
| 4 | Le buzzer | `test_sequence` | Une note différente par couleur |
| 5 | Rien de plus | `simon_solo` | Une partie complète |
