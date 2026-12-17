// Test LED rouge - Simon ESP32
// LED rouge sur GPIO 23 (resistance 220 ohms en serie)

const int LED_ROUGE = 23;

void setup() {
  Serial.begin(115200);
  pinMode(LED_ROUGE, OUTPUT);
  Serial.println("Test LED rouge");
}

void loop() {
  digitalWrite(LED_ROUGE, HIGH);
  Serial.println("ON");
  delay(500);

  digitalWrite(LED_ROUGE, LOW);
  Serial.println("OFF");
  delay(500);
}
