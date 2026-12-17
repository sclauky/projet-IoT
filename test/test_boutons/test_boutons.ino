// Test boutons + LEDs - Simon ESP32
// Chaque bouton allume la LED de sa couleur tant qu'il est appuye.
// Anti-rebond logiciel : l'etat n'est valide que s'il reste stable pendant T_ANTIREBOND ms.

constexpr uint8_t LEDS[4]    = {23, 22, 21, 19};   // rouge, verte, bleue, jaune
constexpr uint8_t BOUTONS[4] = {32, 33, 25, 26};   // meme ordre que les LEDs
const char* NOMS[4] = {"rouge", "vert", "bleu", "jaune"};

constexpr uint16_t T_ANTIREBOND = 30;   // ms (monte a 50 si tu vois encore des doubles appuis)

bool     appuye[4];     // etat valide (apres anti-rebond)
bool     brutPrec[4];   // derniere lecture brute
uint32_t tBrut[4];      // moment du dernier changement brut

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(LEDS[i], OUTPUT);
    digitalWrite(LEDS[i], LOW);
    pinMode(BOUTONS[i], INPUT_PULLUP);   // bouton entre GPIO et GND : appuye = LOW
  }
  Serial.println("Test boutons : appuie sur un bouton");
}

void loop() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < 4; i++) {
    bool brut = (digitalRead(BOUTONS[i]) == LOW);

    // Si la lecture change, on relance le chrono
    if (brut != brutPrec[i]) {
      brutPrec[i] = brut;
      tBrut[i] = now;
    }

    // Etat valide seulement si stable depuis assez longtemps
    if (now - tBrut[i] >= T_ANTIREBOND && brut != appuye[i]) {
      appuye[i] = brut;
      digitalWrite(LEDS[i], brut ? HIGH : LOW);
      Serial.printf("Bouton %s : %s\n", NOMS[i], brut ? "APPUYE" : "relache");
    }
  }
}
