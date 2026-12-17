# Architecture

## Aujourd'hui : la carte seule

Le jeu tourne entièrement sur l'ESP32 (`simon_solo`). La carte lit les boutons, pilote les LEDs et le buzzer, et déroule les règles. Rien ne passe par le réseau.

## Ensuite : l'ESP32 devient un objet connecté

Pour afficher les scores sur une page web et appuyer sur les boutons à distance, la logique du jeu passe sur un PC. La carte garde les entrées et sorties : elle envoie les appuis de boutons, et exécute les commandes d'allumage de LED et de son.

```
ESP32 (objet) ──MQTT──▶ Mosquitto (broker, sur le PC) ◀──MQTT── serveur Node ──WebSocket──▶ page web
boutons, LEDs, buzzer                                             jeu, scores, sert la page   boutons virtuels, scores
```

Tout le monde se connecte au même Wi-Fi, ici le partage de connexion d'un téléphone. L'ESP32 ne gère que le 2,4 GHz, ce qui demande sur iPhone d'activer « Maximiser la compatibilité ». Le broker Mosquitto écoute sur le port 1883 du PC et l'ESP32 le retrouve par son nom mDNS (`nom-du-mac.local`), avec une adresse IP de secours.

Les rôles sont répartis ainsi : la carte allume la LED et joue la note tout de suite quand on appuie, sans attendre le réseau, et le serveur décide du déroulement de la partie et du score.

## Topics MQTT

| Topic | Sens | Rôle |
|---|---|---|
| `simon/objet/statut` | objet vers tous | Présence de l'objet, avec un Last Will qui publie `hors_ligne` si la carte disparaît |
| `simon/objet/bouton` | objet vers serveur | Appui et relâchement d'un bouton : `{"b":2,"etat":"down"}` |
| `simon/objet/cmd/led` | serveur vers objet | Allume la LED `b` avec sa note pendant `ms` : `{"b":0,"ms":400}` |
| `simon/objet/cmd/erreur` | serveur vers objet | Animation de défaite |
| `simon/objet/cmd/mode` | serveur vers objet | `attente` (chenillard) ou `jeu`, conservé par le broker |
| `simon/jeu/etat` | serveur vers tous | État de la partie, score, meilleur score, historique, conservé par le broker |
| `simon/jeu/cmd/lancer`, `appui`, `reset` | tous vers serveur | Lancer une partie, appuyer à distance, remettre les scores à zéro |

Les LEDs et boutons sont numérotés 0 rouge, 1 vert, 2 bleu, 3 jaune. Les messages sont en JSON.

## État d'avancement

Le code de cette version (firmware MQTT, serveur Node, page web, simulateur d'objet, configuration Mosquitto) existe dans le dossier `simon-projet/` en local. Il n'est pas encore versionné dans ce dépôt, et le protocole détaillé y est décrit dans `simon-projet/protocole.md`.
