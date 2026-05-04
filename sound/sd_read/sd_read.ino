#include <SPI.h>
#include <SD.h>
#include <TMRpcm.h>

TMRpcm audio;       // Create an audio object
const int chipSelect = 7;
const int speakerPin = 11;  // MUST USE PIN 11 FOR speakerPin; IT'S 1 of 2 ARDUINO PINS WITH AUDIO CAPABILITIES.
char sounds[][15] = {
  "FOX.WAV",
  "HPITCH.WAV",
  "SCREAM1.WAV",
  "SCREAM2.WAV"
};


void setup() {
  Serial.begin(9600);
  pinMode(chipSelect, OUTPUT);

  Serial.println("Initializing SD card...");
  if (!SD.begin(chipSelect)) {
    Serial.println("SD initialization failed!");
    while (1);
  }
  Serial.println("SD initialization done.");

  // Set up the audio output
  audio.speakerPin = speakerPin;
  audio.setVolume(4);     // Volume 0–7
  audio.quality(1);       // 1 = higher quality PWM (~62kHz)

  // Play the WAV file if it exists
  for (int i = 0; i < 4; i++) {
    if (SD.exists(sounds[i])) {
      Serial.print("Playing... ");
      Serial.println(sounds[i]);
      // audio.play("LARGEST.WAV");
      // if (audio.isPlaying()) {
      //   Serial.println("Successfully starting playing @ pin: ");
      //   Serial.println(audio.speakerPin);
      // } else {
      //   Serial.println("Failed to start playing @ pin: ");
      //   Serial.println(audio.speakerPin);
      // }
    } else {
      Serial.println("File not found!");
    }

  }
}

void loop() {
  // Loop playback automatically
  if (!audio.isPlaying()) {
    audio.play("LARGEST.WAV");
  }
}
