// Libraries
#include <SPI.h>
#include <SD.h>
#include <TMRpcm.h>

// Pin definitions
#define P_in A8             // wifi: receive signal to trigger 
#define P_in_light A9       // wifi: receive signal to trigger light only

#define signalPin_light 2   // light
#define signalPin_sound 11  // sound: output
#define chipSelect 8        // sound: SD card reader 

// Motion pins
#define IN1 12              // DRV8871 IN1
#define IN2 13              // DRV8871 IN2
#define LIM1 10             // limit switch HIGH when hit
#define LIM2 9              // limit switch 2 HIGH when hit

// constants
const int flashRateHz = 4;
const int periodMs = 1000 / flashRateHz;

// --- sound ---
TMRpcm audio;
char sounds[][15] = {
  "FOX.WAV",
  "HPITCH.WAV",
  "SCREAM1.WAV",
  "SCREAM2.WAV"
};

// variables 
bool sys_triggered = false;

// --- light ---
int blinkCount = 0;
unsigned long lastBlinkTime = 0;
unsigned long blinkStart = 0;
unsigned long blinkDuration = 4000;
unsigned long blinkStartCamera = 0;
unsigned long blinkDurationCamera = 2000;
bool lightState = false;
bool blinkerDone = false;

// --- sound ---
bool soundDone = false;

// --------------------------------------------------------------
//          MOTION STATE MACHINE VARIABLES  <<< ADDED >>>
// --------------------------------------------------------------
bool motionDone = false;
unsigned long motionStartTime = 0;
int motionStage = 0; 
// 0 = idle, 1 = forward1, 2 = backward, 3 = forward2, 4 = done

// --------------------------------------------------------------
//          MOTION HELPER FUNCTIONS  <<< ADDED >>>
// --------------------------------------------------------------
void stopMotion() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
}

void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
}

void moveReverse() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
}

// --------------------------------------------------------------
//                  SETUP
// --------------------------------------------------------------
void setup() {
  randomSeed(analogRead(A0));

  pinMode(P_in, INPUT);
  pinMode(P_in_light, INPUT);
  pinMode(signalPin_light, OUTPUT);
  pinMode(signalPin_sound, OUTPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(LIM1, INPUT);
  pinMode(LIM2, INPUT);

  Serial.begin(9600);

  // SD card setup
  pinMode(chipSelect, OUTPUT);
  Serial.println("Initializing SD card...");
  if (!SD.begin(chipSelect)) {
    Serial.println("SD initialization failed!");
    while (1);
  }
  Serial.println("SD initialization done.");

  // Audio setup
  audio.speakerPin = signalPin_sound;
  audio.setVolume(4);
  audio.quality(1);

  stopMotion();   // <<< ADDED >>>
}

// --------------------------------------------------------------
//                  MAIN LOOP
// --------------------------------------------------------------
void loop() {

  // Main full-system trigger
  if (!sys_triggered && digitalRead(P_in) == HIGH) {
    sys_triggered = true;
    Serial.println("Trigger received! Starting systems...");
    startAllProcesses();

    // Start motion
    motionStage = 1;           // <<< ADDED >>>
    motionStartTime = millis();
    motionDone = false;
  }

  // Light-only trigger
  if (!sys_triggered && digitalRead(P_in_light) == HIGH) {
    Serial.println("Light-only trigger received!");
    blinkStartCamera = millis();
    handleBlinkerCamera();
  }

  // Run processes while active
  if (sys_triggered) {
    if (!blinkerDone) handleBlinker();
    if (!soundDone) handleSound();
    if (!motionDone) handleMotion();   // <<< ADDED >>>

    // System resets only after all three subsystems finish
    if (blinkerDone && soundDone && motionDone) {   // <<< MODIFIED >>>
      Serial.println("All systems complete. Resetting...");
      stopAllOutputs();
      resetState();
    }
  }
}

// --------------------------------------------------------------
//                  START PROCESSES
// --------------------------------------------------------------
void startAllProcesses() {
  blinkStart = millis();
  blinkerDone = false;

  soundDone = false;

  blinkCount = 0;
  lightState = false;
  digitalWrite(signalPin_light, LOW);
  lastBlinkTime = 0;
}

// --------------------------------------------------------------
//                  LIGHT CONTROL
// --------------------------------------------------------------
void handleBlinker() {
  unsigned long currentMillis = millis();

  if (currentMillis - blinkStart >= blinkDuration) {
    digitalWrite(signalPin_light, LOW);
    blinkerDone = true;
    return;
  }

  if (currentMillis - lastBlinkTime >= periodMs / 2) {
    lastBlinkTime = currentMillis;
    lightState = !lightState;
    digitalWrite(signalPin_light, lightState);

    if (lightState == LOW) {
      blinkCount++;
    }
  }
}

void handleBlinkerCamera() {
  unsigned long currentMillis = millis();

  if (currentMillis - blinkStartCamera >= blinkDurationCamera) {
    digitalWrite(signalPin_light, LOW);
    return;
  } else {
    digitalWrite(signalPin_light, HIGH);
  }
}

// --------------------------------------------------------------
//                  SOUND CONTROL
// --------------------------------------------------------------
void handleSound() {
  static bool started = false;
  static unsigned long startTime = 0;

  if (!started) {
    unsigned int rand = millis() % 4;
    if (SD.exists(sounds[rand])) {
      Serial.print("Playing: ");
      Serial.println(sounds[rand]);
      audio.stopPlayback();
      audio.play(sounds[rand]);
      startTime = millis();
      started = true;
    } else {
      Serial.println("Sound file not found!");
      soundDone = true;
      return;
    }
  }

  if (!audio.isPlaying() || millis() - startTime > 6000) {
    soundDone = true;
    started = false;
  }
}

// --------------------------------------------------------------
//                  MOTION CONTROL  
// --------------------------------------------------------------
void handleMotion() {
  unsigned long now = millis();

  switch (motionStage) {

    case 1:  // Forward #1
      moveForward();
      if (now - motionStartTime >= 5000 || digitalRead(LIM1) == HIGH) {
        stopMotion();
        motionStartTime = now;
        motionStage = 2;
      }
      break;

    case 2:  // Reverse
      moveReverse();
      if (now - motionStartTime >= 5000 || digitalRead(LIM2) == HIGH) {
        stopMotion();
        motionStartTime = now;
        motionStage = 3;
      }
      break;

    case 3:  // Forward #2
      moveForward();
      if (now - motionStartTime >= 5000 || digitalRead(LIM1) == HIGH) {
        stopMotion();
        motionStage = 4;
      }
      break;

    case 4:
      stopMotion();
      motionDone = true;
      break;
  }
}

// --------------------------------------------------------------
//                  RESET LOGIC
// --------------------------------------------------------------
void stopAllOutputs() {
  digitalWrite(signalPin_light, LOW);
  noTone(signalPin_sound);

  stopMotion();  // <<< UPDATED >>>
}

void resetState() {
  sys_triggered = false;
  blinkerDone = false;
  soundDone = false;
  motionDone = true;
  lightState = false;

  digitalWrite(signalPin_light, LOW);
  Serial.println("System reset — ready for next trigger.");
}
