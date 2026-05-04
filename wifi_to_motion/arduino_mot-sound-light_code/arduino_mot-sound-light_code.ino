// Flash pin 2 four times per second and print every 3 blinks

#define signalPin_sound 9

const int signalPin_light = 2;       // Pin to send the signal
const int flashRateHz = 4;     // 4 flashes per second
const int periodMs = 1000 / flashRateHz;  // 250 ms per cycle
const int P_in = A8;
int blinkCount = 0;            // Counter for blinks
int freq = 0;

// motor pins
const int IN1 = 12;   // Connected to DRV8871 IN1 (PWM) 
const int IN2 = 13;   // Connected to DRV8871 IN2 (PWM)
const int LIM1 = 10;
const int motorSpeed = 128;  // 50% duty cycle
int direction = 1;

bool lightLatch = false;
bool soundLatch = false;

void setup() {
  randomSeed(analogRead(A0));  // Seed randomness
  pinMode(P_in, INPUT);
  pinMode(signalPin_light, OUTPUT);
  pinMode(signalPin_sound, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(LIM1, INPUT);
  Serial.begin(9600);          // Start serial communication
}

void loop() {
  lightLatch = false;
  soundLatch = false;

  
  // One blink cycle
  if(digitalRead(P_in) == HIGH){
    blinker(4000);
    freq = random(200, 2000);
    apply_noise(freq);
    motor_with_1switch();
  } else{
    digitalWrite(signalPin_light, LOW);
    digitalWrite(signalPin_sound, LOW);

    // motor stop
    analogWrite(IN1, 0);
    analogWrite(IN2, 0);

    blinkCount = 0;
    Serial.println("P_in is low");
  }

}

void apply_noise(int freq) {
  tone(signalPin_sound, freq);     // Generate square wave
  Serial.println("this is my frequency: ");
  Serial.println(freq);
  delay(2000);   // Hold tone briefly
  noTone(signalPin_sound);         // Stop
}

void blinker(unsigned long durationMs){
  Serial.print("Received Signal from ESP8266");
  unsigned long startTime = millis();
  blinkCount = 0;

  while (millis() - startTime < durationMs) {
    digitalWrite(signalPin_light, HIGH);
    delay(periodMs / 2);  // 125 ms ON

    digitalWrite(signalPin_light, LOW);
    delay(periodMs / 2);  // 125 ms OFF

    blinkCount++;

    if (blinkCount % 3 == 0) {
      Serial.print("Blink count: ");
      Serial.println(blinkCount);
    }
  }
}

void motor_with_1switch() {
  while(direction == 1){
    analogWrite(IN1, motorSpeed);
    analogWrite(IN2, 0);
    if(digitalRead(LIM1) == HIGH){
      Serial.println("Limit switch 1 pressed, reversing direction");
      direction = 2;
      delay(500);
    }
  } 
  while (direction == 2) {
    analogWrite(IN2, motorSpeed);
    analogWrite(IN1, 0);
    if(digitalRead(LIM1) == HIGH){
      direction = 1;
      Serial.println("Limit switch 2 pressed, reversing direction");
      delay(500);
    }
  }
}
