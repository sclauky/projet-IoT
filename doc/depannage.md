# Dépannage

| Symptôme | Cause probable | Que faire |
|---|---|---|
| Aucun port `/dev/cu.usb...` n'apparaît | Câble de charge seule, ou pilote manquant | Essayer un autre câble. Regarder la puce USB de la carte : CP2102 demande le pilote Silicon Labs, CH340 le pilote WCH |
| `Connecting.....` puis l'envoi échoue | La carte ne passe pas en mode programmation | Garder le bouton BOOT de la carte appuyé pendant que le message s'affiche, puis le relâcher |
| `Resource busy` | Le port est déjà ouvert | Fermer le moniteur série de l'IDE Arduino ou tout autre programme qui utilise le port |
| `main file missing from sketch` ou erreur de nom à la compilation | Le dossier n'a pas le même nom que le `.ino` | Renommer le dossier pour qu'il porte exactement le nom du fichier |
| La LED reste éteinte, `ON` et `OFF` s'affichent | Câblage | Vérifier le sens de la LED (patte longue côté résistance et GPIO), la résistance, le fil de masse |
| Une seule LED reste éteinte | LED à l'envers ou fil de masse mal enfoncé | Retourner la LED, revoir son fil |
| LED bleue très faible | Tension de seuil proche de 3,3 V | Remplacer sa résistance par 100 Ω |
| Un bouton ne réagit pas | Bouton mal orienté sur la platine | Le placer à cheval sur le sillon central, une patte au GPIO, l'autre au GND |
| Un appui est compté deux fois | Rebond du contact | Passer `T_ANTIREBOND` de 30 à 50 ms |
| La LED s'allume sans appui | Fil de masse du bouton absent ou sur la mauvaise patte | Revoir le raccord au rail GND |
| Le buzzer fait un clic mais pas de note | Buzzer actif au lieu de passif | Utiliser un buzzer passif |
| Pas de son du tout | Buzzer mal branché ou mauvaise broche | Vérifier le (+) sur GPIO 27 et le (–) au GND |
| La carte ne démarre pas, ou redémarre en boucle | Une broche de démarrage (0, 2, 12, 15) est tirée par un composant | Vérifier qu'aucun fil n'est branché sur ces broches |
| Caractères illisibles dans le moniteur série | Mauvaise vitesse | Régler le moniteur à 115200 bauds |
