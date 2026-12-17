# Composants

## Liste du matériel

| Composant | Quantité | Remarque |
|---|---|---|
| ESP32 DevKit 30 broches | 1 | Étiquettes `D23`, `D22`, etc. |
| LED 5 mm | 4 | Rouge, verte, bleue, jaune |
| Résistance 220 Ω | 4 | Une par LED |
| Bouton poussoir 6 mm, 4 pattes | 4 | Un par couleur |
| Buzzer passif | 1 | Voir plus bas : pas un buzzer actif |
| Platine d'essai | 1 | |
| Fils dupont | une vingtaine | |
| Câble USB de données | 1 | Pas un câble de charge seule |

## Résistances des LEDs

La résistance se calcule avec R = (3,3 V − Vf) / I, où Vf est la tension de seuil de la LED. Les valeurs de Vf sont des ordres de grandeur, elles varient selon le modèle.

| LED | Vf typique | Courant avec 220 Ω | Résultat |
|---|---|---|---|
| Rouge | 2,0 V | environ 6 mA | Bonne luminosité |
| Jaune | 2,1 V | environ 5,5 mA | Bonne luminosité |
| Verte | 2,1 à 3,0 V | 1,5 à 5,5 mA | Dépend du modèle |
| Bleue | 3,0 à 3,2 V | moins de 2 mA | Faible, passer à 100 Ω |

Quelques mA par LED, c'est très loin de ce qu'une broche de l'ESP32 peut fournir. Une seule LED est allumée à la fois pendant le jeu, sauf pendant l'animation de défaite.

## Buzzer passif

Le jeu joue une note différente par couleur, ce qui demande de fixer la fréquence : c'est le rôle d'un buzzer passif, piloté en PWM (LEDC). Un buzzer actif a son oscillateur intégré et ne sait jouer qu'une seule note. Pour les distinguer, un buzzer actif émet un bip dès qu'on lui applique 3,3 V, un buzzer passif fait seulement un clic.

## Alimentation

La carte est alimentée par l'USB (5 V), son régulateur fournit les 3,3 V des LEDs. La consommation du montage reste de l'ordre de quelques dizaines de mA, bien dans ce que fournit un port USB d'ordinateur.
