# Sketches de test

Les sketches de `test/` vérifient le câblage bloc par bloc. On les lance dans l'ordre : si une étape échoue, on corrige avant de passer à la suivante. Chaque sketch se compile avec la commande de [mise-en-route.md](mise-en-route.md), en remplaçant `simon_solo` par son chemin, par exemple `test/test_leds`.

| Sketch | Ce qu'il vérifie | Ce qu'on doit voir |
|---|---|---|
| `test_led_rouge` | LED rouge et sa résistance | La LED clignote toutes les 500 ms |
| `test_leds` | Les 4 LEDs | Les 4 LEDs clignotent ensemble toutes les 500 ms |
| `test_boutons` | Les 4 boutons et l'anti-rebond | Chaque bouton allume la LED de sa couleur |
| `test_sequence` | LEDs, boutons et buzzer ensemble | Une séquence de 5 pas à rejouer, une note par couleur |

## test_led_rouge

La LED rouge (GPIO 23) s'allume et s'éteint toutes les 500 ms. Le moniteur série affiche `ON` et `OFF` en alternance. Si le moniteur affiche les lignes mais que la LED reste éteinte, le code marche et le défaut est dans le câblage : sens de la LED, résistance, fil de masse.

## test_leds

Même principe avec les 4 LEDs en même temps. Si une seule reste éteinte, le problème vient de son câblage, pas du code.

## test_boutons

Un appui allume la LED de la même couleur tant que le bouton est tenu. Le moniteur série affiche une ligne `Bouton rouge : APPUYE` à l'appui, puis `relache` au relâchement, une seule fois chacune. L'état n'est validé que s'il reste stable pendant 30 ms, ce qui supprime les rebonds du contact. Si une ligne apparaît en double, passer `T_ANTIREBOND` à 50.

## test_sequence

La carte joue une séquence fixe de 5 LEDs : rouge, bleu, vert, jaune, rouge. Le joueur la rejoue avec les boutons, chaque appui allume la LED avec sa note.

- Séquence réussie : petite gamme montante, puis la séquence est rejouée.
- Mauvais bouton : les 4 LEDs clignotent 3 fois avec un son grave, puis la séquence est rejouée.

Pour changer la séquence, modifier le tableau `SEQUENCE` (0 rouge, 1 vert, 2 bleu, 3 jaune) et `LONGUEUR` en conséquence. Le moniteur série affiche la séquence, chaque bouton appuyé, puis `Mauvais bouton !` ou `Bravo ! On relance.`.

Quand ces quatre tests passent, `simon_solo` doit marcher sans autre réglage.
