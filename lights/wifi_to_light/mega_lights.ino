// Flash pin 2 four times per second and print every 3 blinks

const int signalPin = 2;       // Pin to send the signal
const int flashRateHz = 4;     // 4 flashes per second
const int periodMs = 1000 / flashRateHz;  // 250 ms per cycle
const int P_in = A8;
int blinkCount = 0;            // Counter for blinks

void setup() {
  pinMode(P_in, INPUT);
  pinMode(signalPin, OUTPUT);
  Serial.begin(9600);          // Start serial communication
}

void loop() {
  // One blink cycle
  if(digitalRead(P_in) == HIGH){
    blinker(4000);
  } else{
    digitalWrite(signalPin, LOW);
    blinkCount = 0;
    Serial.println("P_in is low");

  }

}

void blinker(unsigned long durationMs){
  Serial.print("Received Signal from ESP8266");
  unsigned long startTime = millis();
  blinkCount = 0;

  while (millis() - startTime < durationMs) {
    digitalWrite(signalPin, HIGH);
    delay(periodMs / 2);  // 125 ms ON

    digitalWrite(signalPin, LOW);
    delay(periodMs / 2);  // 125 ms OFF

    blinkCount++;

    if (blinkCount % 3 == 0) {
      Serial.print("Blink count: ");
      Serial.println(blinkCount);
    }
  }

}