// Simon - OBJET (ESP32), client MQTT
// Role : entrees/sorties uniquement. Le jeu, le score et la page web vivent sur le Mac.
//  - 4 boutons physiques -> publie sur simon/objet/bouton
//    (+ retour LED + son immediat en local, sans attendre le reseau)
//  - s'abonne a simon/objet/cmd/# : "led" (LED + son), "erreur", "mode"
//  - publie sa presence sur simon/objet/statut (retained + Last Will)
//  - sans broker, l'objet reste utilisable seul (chenillard, bouton -> LED + son)
//
// Bibliotheques a installer :
//   "PubSubClient" (Nick O'Leary)         arduino-cli lib install "PubSubClient"
//   "ArduinoJson"  (Benoit Blanchon, 7.x) arduino-cli lib install "ArduinoJson"
// Protocole et topics : voir protocole.md

#include <WiFi.h>
#include <ESPmDNS.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"

#define DEBUG 1
#if DEBUG
  #define LOGF(...) Serial.printf(__VA_ARGS__)
#else
  #define LOGF(...)
#endif

// ---------- Broches (brochage valide) ----------
constexpr uint8_t  LEDS[4]    = {23, 22, 21, 19};   // rouge, verte, bleue, jaune
constexpr uint8_t  BOUTONS[4] = {32, 33, 25, 26};   // meme ordre que les LEDs
constexpr uint8_t  PIN_BUZZER = 27;
constexpr uint16_t NOTES[4]   = {262, 330, 392, 523};
constexpr uint16_t NOTE_ERREUR = 120;

// ---------- Reglages ----------
constexpr uint16_t PORT_BROKER    = 1883;
constexpr char     ID_CLIENT[]    = "simon-esp32";
constexpr char     VERSION_FW[]   = "2.0.0";
constexpr size_t   TAILLE_MAX_MSG = 256;
constexpr uint16_t T_ANTIREBOND   = 30;     // ms
constexpr uint16_t T_CLIGNOTE     = 250;    // animation d'erreur
constexpr uint16_t T_CHENILLARD   = 250;
constexpr uint32_t T_RETRY_MQTT   = 5000;   // entre deux tentatives de connexion au broker
constexpr uint32_t T_RETRY_INCONNU = 15000; // idem tant que l'adresse du Mac est inconnue
constexpr uint8_t  ECHECS_AVANT_RESOLUTION = 6;

// ---------- Topics ----------
constexpr char T_STATUT[]     = "simon/objet/statut";
constexpr char T_BOUTON[]     = "simon/objet/bouton";
constexpr char T_CMD[]        = "simon/objet/cmd/#";
constexpr char T_CMD_LED[]    = "simon/objet/cmd/led";
constexpr char T_CMD_ERREUR[] = "simon/objet/cmd/erreur";
constexpr char T_CMD_MODE[]   = "simon/objet/cmd/mode";

// ---------- Reseau ----------
WiFiClient reseau;
PubSubClient mqtt(reseau);
IPAddress ipBroker;
bool     ipConnue = false;
bool     wifiPrecedent = false;
uint8_t  echecs = 0;
uint32_t tTentative = 0;

// ---------- Etat des sorties ----------
int8_t   ledAuto = -1;          // LED commandee par le serveur (-1 = aucune)
uint32_t tFinLed = 0;
int8_t   boutonTenu = -1;       // bouton physique actuellement appuye
bool     erreurActive = false;
bool     erreurAllume = false;
uint8_t  erreurCompteur = 0;
uint32_t tErreur = 0;
bool     modeAttente = true;    // chenillard au repos

// ---------- Boutons avec anti-rebond ----------
bool     appuye[4], brutPrec[4], front[4], relache[4];
uint32_t tBrut[4];

// ---------- Outils ----------
bool echu(uint32_t t) { return (int32_t)(millis() - t) >= 0; }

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

// ---------- Publication ----------
void publierStatut() {
  char msg[160];
  snprintf(msg, sizeof(msg),
           "{\"etat\":\"en_ligne\",\"nom\":\"%s\",\"fw\":\"%s\",\"ip\":\"%s\"}",
           ID_CLIENT, VERSION_FW, WiFi.localIP().toString().c_str());
  mqtt.publish(T_STATUT, msg, true);   // retained
}

void publierBouton(uint8_t b, bool down) {
  if (!mqtt.connected()) return;
  char msg[48];
  snprintf(msg, sizeof(msg), "{\"b\":%u,\"etat\":\"%s\"}", b, down ? "down" : "up");
  mqtt.publish(T_BOUTON, msg);
}

// ---------- Commandes recues ----------
void commandeLed(uint8_t b, uint16_t ms) {
  if (erreurActive) return;
  ledAuto = b;
  tFinLed = millis() + ms;
  allumer(b);
}

void commandeErreur() {
  erreurActive = true;
  erreurAllume = true;
  erreurCompteur = 0;
  ledAuto = -1;
  for (uint8_t i = 0; i < 4; i++) digitalWrite(LEDS[i], HIGH);
  son(NOTE_ERREUR);
  tErreur = millis() + T_CLIGNOTE;
}

void commandeMode(const char* nom) {
  if (!strcmp(nom, "attente")) {
    modeAttente = true;
  } else if (!strcmp(nom, "jeu")) {
    modeAttente = false;
    if (!erreurActive && ledAuto < 0 && boutonTenu < 0) eteindreTout();
  } else {
    LOGF("Mode inconnu : %s\n", nom);
  }
}

void surMessage(char* topic, byte* payload, unsigned int length) {
  if (length > TAILLE_MAX_MSG) { LOGF("Message trop long ignore\n"); return; }

  JsonDocument doc;
  if (length > 0 && deserializeJson(doc, payload, length)) {
    LOGF("JSON invalide sur %s\n", topic);
    return;
  }
  LOGF("<- %s\n", topic);

  if (!strcmp(topic, T_CMD_LED)) {
    int b = doc["b"] | -1;
    int ms = doc["ms"] | 300;
    if (b < 0 || b > 3 || ms < 10 || ms > 5000) { LOGF("Parametres LED invalides\n"); return; }
    commandeLed(b, ms);
  } else if (!strcmp(topic, T_CMD_ERREUR)) {
    commandeErreur();
  } else if (!strcmp(topic, T_CMD_MODE)) {
    commandeMode(doc["nom"] | "");
  }
}

// ---------- Connexion au broker ----------
// Attention : la resolution mDNS bloque jusqu'a 1,5 s et le test de port jusqu'a 0,4 s.
// Elles ne sont refaites que toutes les 5 a 15 s tant que le broker est injoignable.
void resoudreBroker() {
  ipConnue = false;
  IPAddress trouve = MDNS.queryHost(BROKER_NOM, 1500);
  if ((uint32_t)trouve != 0) {
    ipBroker = trouve;
    ipConnue = true;
    LOGF("Broker trouve par mDNS : %s\n", ipBroker.toString().c_str());
  } else if (strlen(BROKER_IP_SECOURS) > 0 && ipBroker.fromString(BROKER_IP_SECOURS)) {
    ipConnue = true;
    LOGF("mDNS sans reponse, IP de secours : %s\n", ipBroker.toString().c_str());
  } else {
    LOGF("Broker introuvable (%s.local)\n", BROKER_NOM);
  }
  echecs = 0;
}

bool brokerJoignable() {
  WiFiClient test;
  bool ok = test.connect(ipBroker, PORT_BROKER, 400);   // evite de bloquer 3 s dans mqtt.connect()
  test.stop();
  return ok;
}

void connecterBroker() {
  tTentative = millis();
  if (!ipConnue) { resoudreBroker(); if (!ipConnue) return; }

  if (!brokerJoignable()) {
    LOGF("Broker %s:%u injoignable (lance-t-il ? pare-feu ?)\n", ipBroker.toString().c_str(), PORT_BROKER);
    if (++echecs >= ECHECS_AVANT_RESOLUTION) ipConnue = false;   // l'IP du Mac a peut-etre change
    return;
  }

  const char* user = strlen(MQTT_USER) ? MQTT_USER : nullptr;
  const char* pass = strlen(MQTT_USER) ? MQTT_PASS : nullptr;
  // Last Will : si l'objet disparait sans prevenir, le broker publie "hors_ligne" a sa place
  if (mqtt.connect(ID_CLIENT, user, pass, T_STATUT, 1, true, "{\"etat\":\"hors_ligne\"}")) {
    LOGF("MQTT connecte\n");
    echecs = 0;
    mqtt.subscribe(T_CMD, 1);   // le dernier "mode" (retained) arrive tout de suite
    publierStatut();
  } else {
    LOGF("Connexion MQTT refusee (code %d)\n", mqtt.state());
    if (++echecs >= ECHECS_AVANT_RESOLUTION) ipConnue = false;
  }
}

void gererReseau() {
  bool ok = (WiFi.status() == WL_CONNECTED);
  if (ok && !wifiPrecedent) {
    LOGF("Wi-Fi OK, IP %s\n", WiFi.localIP().toString().c_str());
    MDNS.end();
    MDNS.begin(ID_CLIENT);
    tTentative = 0;
    ipConnue = false;
  } else if (!ok && wifiPrecedent) {
    LOGF("Wi-Fi perdu\n");
  }
  wifiPrecedent = ok;
  if (!ok) return;

  if (mqtt.connected()) {
    mqtt.loop();
  } else {
    uint32_t delai = ipConnue ? T_RETRY_MQTT : T_RETRY_INCONNU;
    if (tTentative == 0 || millis() - tTentative >= delai) connecterBroker();
  }
}

// ---------- Boutons, LEDs, animations ----------
void traiterBoutons() {
  for (uint8_t i = 0; i < 4; i++) {
    if (front[i]) {
      boutonTenu = i;
      if (!erreurActive) { ledAuto = -1; allumer(i); }     // retour immediat, en local
      publierBouton(i, true);
      LOGF("Bouton %u appuye\n", i);
    }
    if (relache[i]) {
      if (boutonTenu == i) {
        boutonTenu = -1;
        if (!erreurActive && ledAuto < 0) eteindreTout();
      }
      publierBouton(i, false);
    }
  }
}

void gererLed() {
  if (ledAuto >= 0 && echu(tFinLed)) {
    ledAuto = -1;
    if (boutonTenu >= 0) allumer(boutonTenu); else eteindreTout();
  }
}

void gererErreur() {
  if (!erreurActive || !echu(tErreur)) return;
  erreurCompteur++;
  if (erreurCompteur >= 6) {
    erreurActive = false;
    eteindreTout();
    return;
  }
  erreurAllume = !erreurAllume;
  for (uint8_t i = 0; i < 4; i++) digitalWrite(LEDS[i], erreurAllume);
  son(erreurAllume ? NOTE_ERREUR : 0);
  tErreur = millis() + T_CLIGNOTE;
}

void gererChenillard() {
  if (!modeAttente || erreurActive || ledAuto >= 0 || boutonTenu >= 0) return;
  static uint8_t i = 0;
  static uint32_t t = 0;
  uint32_t now = millis();
  if (now - t < T_CHENILLARD) return;
  t = now;
  for (uint8_t k = 0; k < 4; k++) digitalWrite(LEDS[k], k == i);
  i = (i + 1) % 4;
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

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  LOGF("Connexion Wi-Fi a \"%s\"...\n", WIFI_SSID);

  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(15);
  mqtt.setSocketTimeout(2);
  mqtt.setCallback(surMessage);
}

void loop() {
  gererReseau();
  lireBoutons();
  traiterBoutons();
  gererLed();
  gererErreur();
  gererChenillard();
  delay(1);
}
