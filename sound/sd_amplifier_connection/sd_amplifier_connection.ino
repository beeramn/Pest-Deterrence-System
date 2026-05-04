#include <SD.h>
#include <TMRpcm.h>
#include <SPI.h>

#define SD_CS 53   // Chip Select pin for SD card module

TMRpcm audio;


void setup() {
  Serial.begin(9600);
  Serial.println("SPI pin mapping:");
  Serial.print("MOSI: "); Serial.println(MOSI);
  Serial.print("MISO: "); Serial.println(MISO);
  Serial.print("SCK:  "); Serial.println(SCK);
  Serial.print("SS:   "); Serial.println(SS);
  Serial.println("Initializing SD card...");

  if (!SD.begin(SD_CS)) {
    Serial.println("SD initialization failed!");
    while (1);
  }
  Serial.println("SD initialization done.");

  // Use pin 9 or 10 for TMRpcm output depending on board
  audio.speakerPin = 9;  // Use PWM pin 9

  // Optional settings
  audio.setVolume(5);    // Volume range: 0-7
  audio.quality(1);      // 1 = 2x oversampling (better quality)
  
  // Play WAV file
  Serial.println("Playing sound...");
  audio.play("samplewav.wav");  // Ensure your file is named correctly on SD
}

void loop() {
  // If playback ends, replay
  if (!audio.isPlaying()) {
    audio.play("samplewav.wav");
  }
}
