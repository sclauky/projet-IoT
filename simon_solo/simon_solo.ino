// Simon SOLO - ESP32 seul (pas de Wi-Fi, pas de serveur)
// Meme brochage, memes sons et memes animations que test/test_sequence.
//
// Regles :
//  - appuie sur n'importe quel bouton pour lancer (chenillard en attente)
//  - la partie commence avec 3 LEDs, lentement
//  - a chaque manche reussie on ajoute une LED a la fin et ca accelere
//  - mauvais bouton ou plus de 5 s sans appuyer : defaite, retour au chenillard
//  - le score (manches reussies) et le meilleur score s'affichent dans le moniteur serie

constexpr uint8_t  LEDS[4]    = {23, 22, 21, 19};   // rouge, verte, bleue, jaune
constexpr uint8_t  BOUTONS[4] = {32, 33, 25, 26};   // meme ordre que les LEDs
constexpr uint8_t  PIN_BUZZER = 27;
const char*        NOMS[4]    = {"rouge", "vert", "bleu", "jaune"};

constexpr uint16_t NOTES[4]    = {262, 330, 392, 523};   // une note par bouton
constexpr uint16_t NOTE_ERREUR = 120;

// ---------- Reglages du jeu ----------
constexpr uint8_t  MAX_SEQ         = 100;
constexpr uint8_t  LONGUEUR_DEPART = 3;

// Vitesse : plus la sequence est longue, plus ca va vite (jusqu'aux minimums)
constexpr int T_ALLUME_DEPART = 600;   // ms, duree d'une LED avec 3 pas
constexpr int T_ALLUME_MIN    = 130;
constexpr int T_ALLUME_GAIN   = 35;    // ms gagnees par LED ajoutee
constexpr int T_PAUSE_DEPART  = 250;   // ms entre deux LEDs avec 3 pas
constexpr int T_PAUSE_MIN     = 70;
constexpr int T_PAUSE_GAIN    = 12;

constexpr uint16_t T_TIMEOUT    = 5000;  // temps max pour appuyer
constexpr uint16_t T_ANTIREBOND = 30;    // ms
constexpr uint16_t T_CHENILLARD = 250;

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

// ---------- Etat de la partie ----------
enum class Etat : uint8_t { ATTENTE, MONTRE, SAISIE };
Etat     etat = Etat::ATTENTE;

uint8_t  seq[MAX_SEQ];
uint8_t  longueur = 0;
uint8_t  idx = 0;               // position dans la sequence a rejouer
uint16_t score = 0;             // manches reussies
uint16_t meilleur = 0;
int8_t   boutonTenu = -1;
bool     sequenceFinie = false; // dernier bouton correct appuye, on attend son relachement
uint32_t tDerniereAction = 0;

int tAllume() {
  int d = T_ALLUME_DEPART - T_ALLUME_GAIN * ((int)longueur - LONGUEUR_DEPART);
  return d < T_ALLUME_MIN ? T_ALLUME_MIN : d;
}

int tPause() {
  int d = T_PAUSE_DEPART - T_PAUSE_GAIN * ((int)longueur - LONGUEUR_DEPART);
  return d < T_PAUSE_MIN ? T_PAUSE_MIN : d;
}

void ajouterPas() {
  if (longueur < MAX_SEQ) seq[longueur++] = random(4);   // au-dela de 100, la sequence ne grandit plus
}

// ---------- Animations (bloquantes) ----------
void jouerSequence() {
  Serial.printf("Sequence de %u (LED %d ms, pause %d ms)\n", longueur, tAllume(), tPause());
  for (uint8_t k = 0; k < longueur; k++) {
    allumer(seq[k]);
    delay(tAllume());
    eteindreTout();
    delay(tPause());
  }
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

// ---------- Transitions ----------
void demarrerPartie() {
  eteindreTout();
  longueur = 0;
  score = 0;
  for (uint8_t i = 0; i < LONGUEUR_DEPART; i++) ajouterPas();
  Serial.println("Nouvelle partie !");
  etat = Etat::MONTRE;
}

void perdre() {
  animErreur();
  if (score > meilleur) meilleur = score;
  Serial.printf("Perdu ! Score : %u  (meilleur : %u)\n", score, meilleur);
  Serial.println("Appuie sur un bouton pour rejouer.");
  boutonTenu = -1;
  etat = Etat::ATTENTE;
}

// ---------- Etats ----------
void gererAttente() {
  static uint8_t i = 0;
  static uint32_t t = 0;
  uint32_t now = millis();
  if (now - t >= T_CHENILLARD) {
    t = now;
    for (uint8_t k = 0; k < 4; k++) digitalWrite(LEDS[k], k == i);
    i = (i + 1) % 4;
  }
  for (uint8_t k = 0; k < 4; k++) {
    if (front[k]) { demarrerPartie(); return; }
  }
}

void gererMontre() {
  delay(700);                 // petite pause avant la sequence
  jouerSequence();
  idx = 0;
  boutonTenu = -1;
  sequenceFinie = false;
  tDerniereAction = millis();
  etat = Etat::SAISIE;
  Serial.println("A toi !");
}

void gererSaisie() {
  for (uint8_t i = 0; i < 4; i++) {
    if (front[i] && boutonTenu < 0) {
      allumer(i);                         // LED + note tant que le bouton est tenu
      boutonTenu = i;
      if (i != seq[idx]) {
        Serial.printf("Mauvais bouton (%s) !\n", NOMS[i]);
        delay(200);
        perdre();
        return;
      }
      idx++;
      if (idx >= longueur) sequenceFinie = true;
    }
    if (relache[i] && boutonTenu == i) {
      eteindreTout();
      boutonTenu = -1;
      tDerniereAction = millis();
      if (sequenceFinie) {
        score++;
        Serial.printf("Bravo ! Score : %u\n", score);
        delay(200);
        animVictoire();
        ajouterPas();                     // une LED de plus, et ca accelere
        etat = Etat::MONTRE;
        return;
      }
    }
  }

  if (boutonTenu < 0 && millis() - tDerniereAction > T_TIMEOUT) {
    Serial.println("Trop lent !");
    perdre();
  }
}

// ---------- Arduino ----------
void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(LEDS[i], OUTPUT);
    digitalWrite(LEDS[i], LOW);
    pinMode(BOUTONS[i], INPUT_PULLUP);
  }
  initSon();
  Serial.println("Simon solo : appuie sur un bouton pour commencer");
}

void loop() {
  lireBoutons();
  switch (etat) {
    case Etat::ATTENTE: gererAttente(); break;
    case Etat::MONTRE:  gererMontre();  break;
    case Etat::SAISIE:  gererSaisie();  break;
  }
}
