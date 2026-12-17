# Jeu solo

Le sketch `simon_solo/simon_solo.ino` contient un Simon complet qui tourne sur l'ESP32 seul, sans Wi-Fi ni serveur.

## Règles

Au repos, les LEDs font un chenillard. Un appui sur n'importe quel bouton lance la partie. La carte joue une séquence de 3 LEDs, chacune avec sa note, puis le joueur la rejoue avec les boutons. À chaque manche réussie, une LED tirée au hasard est ajoutée à la fin de la séquence et le tout accélère. La partie s'arrête sur un mauvais bouton ou après 5 secondes sans appui, puis le chenillard reprend.

Le score est le nombre de manches réussies. Il s'affiche dans le moniteur série, avec le meilleur score depuis le démarrage de la carte (il n'est pas gardé quand on la débranche).

## États

```mermaid
stateDiagram-v2
    [*] --> ATTENTE
    ATTENTE --> MONTRE: appui sur un bouton
    MONTRE --> SAISIE: séquence jouée
    SAISIE --> MONTRE: manche réussie, une LED de plus
    SAISIE --> ATTENTE: mauvais bouton ou 5 s sans appui
```

Pendant la saisie, la LED et la note restent actives tant que le bouton est tenu, avec un anti-rebond de 30 ms. La manche suivante démarre une fois le dernier bouton relâché.

## Vitesse

La durée d'une LED et la pause entre deux LEDs diminuent à chaque LED ajoutée, jusqu'à un minimum.

| Longueur de la séquence | LED allumée | Pause |
|---|---|---|
| 3 | 600 ms | 250 ms |
| 5 | 530 ms | 226 ms |
| 8 | 425 ms | 190 ms |
| 10 | 355 ms | 166 ms |
| 15 | 180 ms | 106 ms |
| 17 | 130 ms | 82 ms |
| 18 et plus | 130 ms | 70 ms |

Formules : `allumé = max(130, 600 − 35 × (n − 3))` et `pause = max(70, 250 − 12 × (n − 3))`, avec n la longueur de la séquence.

## Sons et animations

| Couleur | Index | Note | Fréquence |
|---|---|---|---|
| Rouge | 0 | do | 262 Hz |
| Vert | 1 | mi | 330 Hz |
| Bleu | 2 | sol | 392 Hz |
| Jaune | 3 | do aigu | 523 Hz |

Manche réussie : les 4 LEDs s'allument l'une après l'autre (120 ms chacune) avec leur note, comme une petite gamme montante. Défaite : les 4 LEDs clignotent 3 fois (250 ms allumées, 150 ms éteintes) avec un son grave à 120 Hz.

## Réglages

Tout se règle en haut du fichier.

| Constante | Valeur | Rôle |
|---|---|---|
| `LONGUEUR_DEPART` | 3 | Nombre de LEDs de la première séquence |
| `T_ALLUME_DEPART`, `T_ALLUME_MIN`, `T_ALLUME_GAIN` | 600, 130, 35 ms | Durée d'une LED : départ, minimum, gain par LED ajoutée |
| `T_PAUSE_DEPART`, `T_PAUSE_MIN`, `T_PAUSE_GAIN` | 250, 70, 12 ms | Pause entre deux LEDs, même principe |
| `T_TIMEOUT` | 5000 ms | Temps maximum pour appuyer |
| `T_ANTIREBOND` | 30 ms | À monter à 50 si un appui est compté deux fois |
| `MAX_SEQ` | 100 | Au-delà, la séquence arrête de grandir |

## Limites

La séquence et les animations utilisent `delay()`, donc les boutons ne sont pas lus pendant qu'elles jouent. Pour un jeu solo, ça ne se remarque pas. La version connectée (voir [architecture.md](architecture.md)) déplace la logique du jeu sur le PC et laisse à la carte les entrées et sorties.
