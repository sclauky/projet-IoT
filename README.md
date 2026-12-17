# projet-IoT
### Schéma Cablage

<img width="23524" height="14724" alt="Group 31" src="https://github.com/user-attachments/assets/e3ee0f0f-f8c7-4b86-a1e1-a36beb6526f1" />

Broche ESP32	Composant	Fonction	Remarque
GPIO 23	LED rouge	Sortie	Résistance 220–330 Ω en série
GPIO 22	LED verte	Sortie	idem
GPIO 21	LED bleue	Sortie	idem
GPIO 19	LED jaune	Sortie	idem
GPIO 32	Bouton rouge	Entrée	INPUT_PULLUP, l'autre patte va au GND
GPIO 33	Bouton vert	Entrée	idem
GPIO 25	Bouton bleu	Entrée	idem
GPIO 26	Bouton jaune	Entrée	idem
GPIO 27	Buzzer passif (+)	Sortie PWM	tone() ou LEDC. Le (–) va au GND
GND	Toutes les cathodes de LED, boutons, buzzer	Masse	—
