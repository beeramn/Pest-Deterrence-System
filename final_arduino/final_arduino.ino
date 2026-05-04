// Libraries
#include <SPI.h>
#include <SD.h>
#include <TMRpcm.h>

// Pin definitions
#define P_in A8             // wifi: receive signal to trigger 
#define signalPin_light 2   // light
#define signalPin_sound 11   // sound: output
#define chipSelect 8       // sound: SD card reader 
#define IN1 12              // motion: DRV8871 IN1 (PWM)
#define IN2 13              // motion: DRV8871 IN2 (PWM)
#define LIM1 10             // motion: limit switch

// constants
  // light
const int flashRateHz = 4;
const int periodMs = 1000 / flashRateHz;  // 250 ms per cycle
  // sound
TMRpcm audio;
char sounds[][15] = {
  "FOX.WAV",
  "HPITCH.WAV",
  "SCREAM1.WAV",
  "SCREAM2.WAV"
};
  // motion
const int motorSpeed = 128;
const unsigned long MOTOR_TIMEOUT_MS = 4000;

// variables 
bool sys_triggered = false;
  // light
int blinkCount = 0;
unsigned long lastBlinkTime = 0;
unsigned long blinkStart = 0;
unsigned long blinkDuration = 4000;  // 4 seconds total blink time
bool lightState = false;
bool blinkerDone = false;
  // sound
// int freq = 0;
// unsigned long lastToneChange = 0;
// unsigned long toneDuration = 2000;  // 2 seconds per tone
// bool toneOn = false;
bool soundDone = false;
  // motion
int direction = 1;
bool motorRunning = false;
bool motorDone = false;
unsigned long motorStartTime = 0;
bool reversing = false;



void setup() {
  randomSeed(analogRead(A0));
  pinMode(P_in, INPUT);
  pinMode(signalPin_light, OUTPUT);
  pinMode(signalPin_sound, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(LIM1, INPUT);
  Serial.begin(9600);

  // SD card
  pinMode(chipSelect, OUTPUT);
  Serial.println("Initializing SD card...");
  if (!SD.begin(chipSelect)) {
    Serial.println("SD initialization failed!");
    while (1);
  }
  Serial.println("SD initialization done.");
    
  // Set up the audio output
  audio.speakerPin = signalPin_sound;
  audio.setVolume(4);     // Volume 0–7
  audio.quality(1);       // 1 = higher quality PWM (~62kHz)

}

void loop() {
  // Check for a new trigger
  if (!sys_triggered && digitalRead(P_in) == HIGH) {
    sys_triggered = true;
    Serial.println("Trigger received! Starting all systems...");
    Serial.print("Light state before trigger: ");
    Serial.println(lightState);

    startAllProcesses();
  }

  // If triggered, run active processes
  if (sys_triggered) {
    if (!blinkerDone) handleBlinker();
    if (!soundDone) handleSound();
    // if (!motorDone) handleMotorLimit();
    if (!motorDone) handleMotorNoLimit();

    // Reset once all are complete
    if (blinkerDone && soundDone) { // remove motorDone --------------------------------------------------
      Serial.println("All processes complete. Resetting state...");
      stopAllOutputs();
      resetState();
    }
  }
}

// all start
void startAllProcesses() {
  blinkStart = millis();
  blinkerDone = false;
  soundDone = false;
  motorDone = false;
  motorRunning = true;
  direction = 1;
  blinkCount = 0;
  lightState = false;
  digitalWrite(signalPin_light, LOW);
  lastBlinkTime = 0;
  motorStartTime = 0;
  reversing = false;
  motorRunning = true;
  motorDone = false;
  analogWrite(IN1, 0);
  analogWrite(IN2, 0);
}

// -------- Blinker ------------
void handleBlinker() {
  unsigned long currentMillis = millis();

  // End after duration
  if (currentMillis - blinkStart >= blinkDuration) {
    digitalWrite(signalPin_light, LOW);
    blinkerDone = true;
    return;
  }

  // Blink logic
  if (currentMillis - lastBlinkTime >= periodMs / 2) {
    lastBlinkTime = currentMillis;
    lightState = !lightState;
    digitalWrite(signalPin_light, lightState);

    if (lightState == LOW) {
      blinkCount++;
      if (blinkCount % 3 == 0) {
        Serial.print("Blink count: ");
        Serial.println(blinkCount);
      }
    }
  }
}

// -------- Sound -------------
void handleSound() {
  static bool started = false;
  static unsigned long startTime = 0;

  if (!started) {
    unsigned int rand = millis() % 4;
    if (SD.exists(sounds[rand])) {
      Serial.print("Playing... ");
      Serial.println(sounds[rand]);
      audio.stopPlayback(); // stop any existing sound from playing before playing the next. 
      audio.play(sounds[rand]);
      startTime = millis();
      started = true;
    } else {
      Serial.println("File not found!");
      soundDone = true;
      return;
    }
  }

  // Check if playback done
  if (!audio.isPlaying() || millis() - startTime > 6000) { // failsafe timeout
    soundDone = true;
    started = false;
  }
}

// -------- Motor - Combined -------------

void handleMotorCombined() {
  // Exit immediately if the motor isn't meant to be running
  if (!motorRunning) return;

  unsigned long currentMillis = millis();

  // If the motor cycle is just starting
  if (motorStartTime == 0) {
    motorStartTime = currentMillis;
    reversing = false; // Start in forward
    direction = 1;     // Direction 1 is forward
    Serial.println("Motor start: forward direction");
  }

  unsigned long elapsed = currentMillis - motorStartTime;
  bool switchConditionMet = false;

  // Check for limit switch signal first (applies to both directions)
  if (digitalRead(LIM1) == HIGH) {
    switchConditionMet = true;
    if (!reversing) {
      Serial.println("Limit switch 1 pressed (Forward) - switching to reverse direction...");
    } else {
      Serial.println("Limit switch 1 pressed (Reverse) - motor cycle complete");
    }
  } 
  // Check for timeout if limit switch wasn't hit
  else if (elapsed >= MOTOR_TIMEOUT_MS) {
    switchConditionMet = true;
    if (!reversing) {
      Serial.println("Timeout reached (Forward) - switching to reverse direction...");
    } else {
      Serial.println("Timeout reached (Reverse) - motor cycle complete");
    }
  }


  if (!reversing) {
    // ---- Forward Movement ----
    analogWrite(IN1, motorSpeed);
    analogWrite(IN2, 0);

    if (switchConditionMet) {
      // Logic for switching from Forward to Reverse
      if (digitalRead(LIM1) == HIGH) {
        // Debounce delay (optional, but good practice for limit switches)
        delay(10);
      }
      reversing = true;
      direction = 2; // Direction 2 is reverse
      motorStartTime = currentMillis;
    }

  } else {
    // ---- Reverse Movement ----
    analogWrite(IN2, motorSpeed);
    analogWrite(IN1, 0);

    if (switchConditionMet) {
      // Logic for stopping the motor cycle
      Serial.println("Stopping motor.");
      analogWrite(IN1, 0);
      analogWrite(IN2, 0);
      motorRunning = false;
      motorDone = true;
      // Reset state for next cycle
      motorStartTime = 0;
      reversing = false;
      direction = 0;
    }
  }
}


// -------- Motor - Timeout -------------

// void handleMotorNoLimit() {
//   if (!motorRunning) return;

//   unsigned long currentMillis = millis();

//   // If just started
//   if (motorStartTime == 0) {
//     motorStartTime = currentMillis;
//     reversing = false;
//     direction = 1;
//     Serial.println("Motor start: forward direction");
//   }

//   unsigned long elapsed = currentMillis - motorStartTime;

//   if (!reversing) {
//     // ---- Forward ----
//     analogWrite(IN1, motorSpeed);
//     analogWrite(IN2, 0);

//     if (elapsed >= 4000) {
//       Serial.println("Switching to reverse direction...");
//       reversing = true;
//       motorStartTime = currentMillis;
//     }
//   } else {
//     // ---- Reverse ----
//     analogWrite(IN2, motorSpeed);
//     analogWrite(IN1, 0);

//     if (elapsed >= 4000) {
//       Serial.println("Motor cycle complete (forward + reverse)");
//       analogWrite(IN1, 0);
//       analogWrite(IN2, 0);
//       motorRunning = false;
//       motorDone = true;
//       motorStartTime = 0;
//       reversing = false;
//     }
//   }
// }


// // -------- Motor - Limit Switch -------------
// void handleMotorLimit() {
//   if (!motorRunning) return;

//   if (direction == 1) {
//     analogWrite(IN1, motorSpeed);
//     analogWrite(IN2, 0);
//     if (digitalRead(LIM1) == HIGH) {
//       Serial.println("Limit switch 1 pressed, reversing direction");
//       direction = 2;
//       delay(200);
//     }
//   } else {
//     analogWrite(IN2, motorSpeed);
//     analogWrite(IN1, 0);
//     if (digitalRead(LIM1) == HIGH) {
//       Serial.println("Limit switch 2 pressed — motor cycle complete");
//       motorRunning = false;
//       motorDone = true;
//       analogWrite(IN1, 0);
//       analogWrite(IN2, 0);
//     }
//   }
// }

// -------- Reset Logic --------
void stopAllOutputs() {
  digitalWrite(signalPin_light, LOW);
  noTone(signalPin_sound);
  analogWrite(IN1, 0);
  analogWrite(IN2, 0);
}

void resetState() {
  sys_triggered = false;
  blinkerDone = false;
  soundDone = false;
  motorDone = false;
  lightState = false;
  digitalWrite(signalPin_light, LOW);

  motorStartTime = 0;
  reversing = false;
  motorRunning = false;
  analogWrite(IN1, 0);
  analogWrite(IN2, 0);

  Serial.println("System reset — ready for next trigger.");
}

