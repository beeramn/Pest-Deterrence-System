// Simple MAX9744 test program
// Generates random audible tones on pin 9.
// Code generated via OpenAI. 

#define AUDIO_PIN 9

void setup() {
  pinMode(AUDIO_PIN, OUTPUT);
  randomSeed(analogRead(A0));  // Seed randomness

  // Optional: announce startup via LED
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
}

void loop() {
  // Play a random tone between 200 Hz and 2000 Hz ----

  // int freq = random(200, 2000);
  // tone(AUDIO_PIN, freq);     // Generate square wave
  // delay(random(200, 600));   // Hold tone briefly
  // noTone(AUDIO_PIN);         // Stop
  // delay(100);
  
  // play a set tone ----

  int freq = 1000;
  tone(AUDIO_PIN, freq);
}
