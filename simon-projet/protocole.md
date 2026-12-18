# Protocole Simon (MQTT) — contrat objet ↔ serveur ↔ page web

Version du protocole : **2** (MQTT). Toute modification passe par la validation de Maël.

## Architecture

```
                         ┌──────────────── Mac ────────────────┐
 ESP32 (objet)  ──MQTT──▶│ Mosquitto (broker, port 1883)       │
 boutons, LEDs, buzzer   │      ▲                              │
                         │      │ MQTT                         │
                         │ Serveur Node : logique du jeu,      │◀──WebSocket /web──  navigateur
                         │ scores, sert la page web (port 3000)│                     boutons virtuels, scores
                         └─────────────────────────────────────┘
```

- Tout le monde est sur le **partage de connexion du téléphone** (2,4 GHz pour l'ESP32).
- Le **broker Mosquitto** tourne sur le Mac. L'ESP32 et le serveur Node en sont **clients** ; ils ne se parlent jamais directement.
- L'ESP32 retrouve le Mac par mDNS (`NOM-DU-MAC.local`), sinon par une IP de secours.
- La page web est servie par le serveur Node (HTTP, port 3000) et lui parle en WebSocket (`/web`).
- Tout autre client MQTT (`mosquitto_pub`, une appli, un autre objet…) peut s'abonner à l'état du jeu ou le piloter.

## Topics

| Topic | Sens | QoS | Retained | Rôle |
|---|---|---|---|---|
| `simon/objet/statut` | objet → * | 1 | oui, **LWT** | présence de l'objet |
| `simon/objet/bouton` | objet → serveur | 0 | non | appui / relâchement d'un bouton physique |
| `simon/objet/cmd/led` | serveur → objet | 0 | non | allume une LED + sa note |
| `simon/objet/cmd/erreur` | serveur → objet | 0 | non | animation de défaite |
| `simon/objet/cmd/mode` | serveur → objet | 1 | **oui** | `attente` (chenillard) ou `jeu` |
| `simon/jeu/etat` | serveur → * | 1 | **oui** | état complet de la partie + scores |
| `simon/jeu/cmd/lancer` | * → serveur | 0 | non | lancer une partie |
| `simon/jeu/cmd/appui` | * → serveur | 0 | non | appui à distance sur un bouton |
| `simon/jeu/cmd/reset` | * → serveur | 0 | non | remettre les scores à zéro |
| `simon/serveur/statut` | serveur → * | 1 | oui, **LWT** | présence du serveur |

Les messages « retained » permettent à un client qui se connecte (ou se reconnecte) de recevoir tout de suite le dernier état : l'objet retrouve son `mode`, la page retrouve `jeu/etat`.

LEDs et boutons : **0 rouge, 1 vert, 2 bleu, 3 jaune**. Payloads en JSON, 256 octets max.

## Messages

### `simon/objet/statut` (retained)
À la connexion, l'objet publie :
```json
{"etat":"en_ligne","nom":"simon-esp32","fw":"2.0.0","ip":"172.20.10.4"}
```
Le **Last Will** enregistré chez le broker publie à sa place, si l'objet disparaît sans prévenir :
```json
{"etat":"hors_ligne"}
```

### `simon/objet/bouton`
```json
{"b":2,"etat":"down"}
{"b":2,"etat":"up"}
```
Anti-rebond fait par l'objet (30 ms). L'objet allume déjà LED + son **en local, immédiatement** ; le serveur n'a pas à le refaire.

### `simon/objet/cmd/led`
```json
{"b":0,"ms":400}
```
`b` 0..3, `ms` 10..5000. L'objet éteint les autres LEDs, allume la LED `b` avec sa note, puis éteint tout seul au bout de `ms`.

### `simon/objet/cmd/erreur`
```json
{}
```
4 LEDs clignotent 3 fois avec le son grave (~1,5 s).

### `simon/objet/cmd/mode` (retained)
```json
{"nom":"jeu"}
```
`attente` : chenillard au repos. `jeu` : LEDs éteintes au repos.

### `simon/jeu/etat` (retained)
```json
{"etat":"saisie","score":3,"meilleur":7,"manche":4,"historique":[2,7,3],
 "objet":{"connecte":true,"nom":"simon-esp32","fw":"2.0.0","ip":"172.20.10.4"}}
```
`etat` : `attente`, `montre`, `saisie`, `manche_gagnee`, `perdu`.

### `simon/jeu/cmd/*`
```json
simon/jeu/cmd/lancer   {}
simon/jeu/cmd/appui    {"b":1}
simon/jeu/cmd/reset    {}
```
Un `appui` à distance produit LED + son **sur l'objet** (`cmd/led`) et compte dans la partie comme un appui physique. Hors partie, c'est du jeu libre.

## Messages invalides

- JSON illisible, champ manquant ou hors limites : le destinataire **ignore** le message et le note dans ses logs (pas de réponse : MQTT n'a pas de requête/réponse).
- L'objet ignore tout message de plus de 256 octets.

## Détection de panne

- `keepAlive` MQTT de 15 s côté objet : sans signe de vie, le broker publie le Last Will.
- Le serveur se reconnecte tout seul au broker toutes les 2 s.
- L'objet se reconnecte toutes les 5 s ; si le broker reste injoignable, il refait la résolution mDNS.
- Sans broker, l'objet reste utilisable seul : chenillard, bouton → LED + son.

## Serveur ↔ page web (WebSocket `/web`)

Serveur → page :
```json
{"type":"etat","etat":"saisie","score":3,"meilleur":7,"manche":4,"historique":[2,7,3],"objet":{"connecte":true,"nom":"simon-esp32","ip":"172.20.10.4"}}
{"type":"led","b":1,"on":true}
{"type":"erreur"}
```
Page → serveur :
```json
{"type":"lancer"}
{"type":"appui","b":2}
{"type":"reset"}
```

## Règles du jeu (côté serveur)

- Lancement : bouton « Lancer » de la page, appui sur un bouton physique en attente, ou `simon/jeu/cmd/lancer`.
- Début à 3 LEDs lentes (600 ms, pause 250 ms), +1 LED par manche, la séquence accélère jusqu'à 130 ms (pause 70 ms).
- Saisie : 5 s maximum pour chaque appui, sinon défaite. Mauvais bouton = défaite.
- Score = nombre de manches réussies. Meilleur score et 10 dernières parties sauvegardés dans `serveur/donnees.json`.
