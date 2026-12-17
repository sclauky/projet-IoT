// Test des 4 LEDs - Simon ESP32
// Rouge 23, Verte 22, Bleue 21, Jaune 19 (resistance 220 ohms en serie)

const int LEDS[4] = {23, 22, 21, 19};

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) {
    pinMode(LEDS[i], OUTPUT);
  }
  Serial.println("Test des 4 LEDs");
}

void loop() {
  for (int i = 0; i < 4; i++) digitalWrite(LEDS[i], HIGH);
  Serial.println("ON");
  delay(500);

  for (int i = 0; i < 4; i++) digitalWrite(LEDS[i], LOW);
  Serial.println("OFF");
  delay(500);
}
