// Test sequence Simon - ESP32 seul (pas de Wi-Fi)
// Teste d'un coup : LEDs, buzzer (une note par bouton) et boutons avec anti-rebond.
//
// Deroulement :
//  1. l'ESP32 joue une sequence fixe de 5 LEDs (rouge, bleu, vert, jaune, rouge)
//  2. tu la rejoues avec les boutons : LED + note tant que tu appuies
//  3. bonne sequence  -> petite melodie de victoire, puis la sequence est relancee
//     mauvais bouton  -> son grave + clignotement, puis la sequence est relancee

constexpr uint8_t  LEDS[4]    = {23, 22, 21, 19};   // rouge, verte, bleue, jaune
constexpr uint8_t  BOUTONS[4] = {32, 33, 25, 26};   // meme ordre que les LEDs
constexpr uint8_t  PIN_BUZZER = 27;
const char*        NOMS[4]    = {"rouge", "vert", "bleu", "jaune"};

constexpr uint16_t NOTES[4]    = {262, 330, 392, 523};   // do, mi, sol, do aigu : une note par bouton
constexpr uint16_t NOTE_ERREUR = 120;

constexpr uint8_t  LONGUEUR = 5;
constexpr uint8_t  SEQUENCE[LONGUEUR] = {0, 2, 1, 3, 0};   // rouge, bleu, vert, jaune, rouge

constexpr uint16_t T_ALLUME     = 400;   // duree d'un pas
constexpr uint16_t T_PAUSE      = 150;   // pause entre deux pas
constexpr uint16_t T_ANTIREBOND = 30;    // ms

// ---------- Son (compatible core ESP32 2.x et 3.x) ----------
void initSon() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_BUZZER, 2000, 8);
#else
  ledcSetup(0, 2000, 8);
  ledcAttachPin(PIN_BUZZER, 0);
#endif
}

void son(uint16_t freq) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(PIN_BUZZER, freq);
#else
  ledcWriteTone(0, freq);
#endif
}

void eteindreTout() {
  for (uint8_t i = 0; i < 4; i++) digitalWrite(LEDS[i], LOW);
  son(0);
}

void allumer(uint8_t i) {
  eteindreTout();
  digitalWrite(LEDS[i], HIGH);
  son(NOTES[i]);
}

// ---------- Boutons avec anti-rebond ----------
bool     appuye[4], brutPrec[4], front[4], relache[4];
uint32_t tBrut[4];

void lireBoutons() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < 4; i++) {
    bool brut = (digitalRead(BOUTONS[i]) == LOW);
    front[i] = relache[i] = false;
    if (brut != brutPrec[i]) { brutPrec[i] = brut; tBrut[i] = now; }
    if (now - tBrut[i] >= T_ANTIREBOND && brut != appuye[i]) {
      appuye[i] = brut;
      if (brut) front[i] = true; else relache[i] = true;
    }
  }
}

// ---------- Animations (bloquantes, c'est un test) ----------
void jouerSequence() {
  Serial.println("Sequence :");
  for (uint8_t k = 0; k < LONGUEUR; k++) {
    Serial.printf("  %u. %s\n", k + 1, NOMS[SEQUENCE[k]]);
    allumer(SEQUENCE[k]);
    delay(T_ALLUME);
    eteindreTout();
    delay(T_PAUSE);
  }
  Serial.println("A toi !");
}

void animErreur() {
  for (uint8_t n = 0; n < 3; n++) {
    for (uint8_t i = 0; i < 4; i++) digitalWrite(LEDS[i], HIGH);
    son(NOTE_ERREUR);
    delay(250);
    eteindreTout();
    delay(150);
  }
}

void animVictoire() {
  for (uint8_t i = 0; i < 4; i++) {   // petite gamme montante
    allumer(i);
    delay(120);
  }
  eteindreTout();
}

// ---------- Etat ----------
enum class Etat : uint8_t { MONTRE, SAISIE };
Etat    etat = Etat::MONTRE;
uint8_t idx = 0;               // position dans la sequence a rejouer
int8_t  boutonTenu = -1;
bool    sequenceFinie = false; // vrai quand le dernier bouton correct est appuye

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(LEDS[i], OUTPUT);
    digitalWrite(LEDS[i], LOW);
    pinMode(BOUTONS[i], INPUT_PULLUP);
  }
  initSon();
  Serial.println("Test sequence Simon");
}

void loop() {
  if (etat == Etat::MONTRE) {
    delay(800);
    jouerSequence();
    idx = 0;
    boutonTenu = -1;
    sequenceFinie = false;
    etat = Etat::SAISIE;
    return;
  }

  lireBoutons();

  for (uint8_t i = 0; i < 4; i++) {
    if (front[i] && boutonTenu < 0) {
      allumer(i);                        // LED + note tant que le bouton est tenu
      boutonTenu = i;
      Serial.printf("Bouton %s\n", NOMS[i]);

      if (i != SEQUENCE[idx]) {
        Serial.println("Mauvais bouton !");
        delay(200);
        animErreur();
        etat = Etat::MONTRE;             // on relance la sequence
        return;
      }
      idx++;
      if (idx >= LONGUEUR) sequenceFinie = true;
    }
    if (relache[i] && boutonTenu == i) {
      eteindreTout();
      boutonTenu = -1;
      if (sequenceFinie) {
        Serial.println("Bravo ! On relance.");
        delay(200);
        animVictoire();
        etat = Etat::MONTRE;
        return;
      }
    }
  }
}
