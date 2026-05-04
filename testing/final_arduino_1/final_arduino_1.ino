// Libraries
#include <SPI.h>
#include <SD.h>
#include <TMRpcm.h>

// Pin definitions
#define P_in A8             // wifi: receive signal to trigger 
#define P_in_light A9        // wifi: receive signal to trigger light only

#define signalPin_light 2   // light
#define signalPin_sound 11   // sound: output
#define chipSelect 8       // sound: SD card reader 
#define IN1 12              // motion: DRV8871 IN1 (PWM)
#define IN2 13              // motion: DRV8871 IN2 (PWM)
#define LIM1 10             // motion: limit switch
#define LIM2 9              // motion: limit switch 2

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

// variables 
bool sys_triggered = false;

  // light
int blinkCount = 0;
unsigned long lastBlinkTime = 0;
unsigned long blinkStart = 0;
unsigned long blinkDuration = 4000;  // 4 seconds total blink time
unsigned long blinkStartCamera = 0;
unsigned long blinkDurationCamera = 2000;
bool lightState = false;
bool blinkerDone = false;

  // sound
// int freq = 0;
// unsigned long lastToneChange = 0;
// unsigned long toneDuration = 2000;  // 2 seconds per tone
// bool toneOn = false;
bool soundDone = false;

  // motion
const int motorSpeed = 128;
const unsigned long MOTOR_TOTAL_MS = 6000;  // overall run window
const unsigned long AUTO_SWITCH_MS = 4000;  // auto-switch if no switch pressed within this many ms
int direction = 1;
bool motorRunning = false;
bool motorDone = false;
unsigned long motorStartTime = 0;
bool reversing = false;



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

  if (!sys_triggered && digitalRead(P_in_light) == HIGH) {
    Serial.println("Light-only trigger received! Starting blinker...");
    blinkStartCamera = millis();
    handleBlinkerCamera();
  }

  // If triggered, run active processes
  // ------------------------------------------------ IN PROGRESS ---------------------------------------------------------
  if (sys_triggered) {
    if (!blinkerDone) handleBlinker();
    if (!soundDone) handleSound();

    if (!motorDone) handleMotorCombined();

    // Reset once all are complete
    if (blinkerDone && soundDone && motorDone) { // && motorDone
      Serial.println("All processes complete. Resetting state...");
      stopAllOutputs();
      resetState();
    }
  }
  // ------------------------------------------------ IN PROGRESS ---------------------------------------------------------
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
  if (currentMillis - blinkStart >= (blinkDuration)) {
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

void handleBlinkerCamera() {
  unsigned long currentMillis = millis();

  // End after duration
  if (currentMillis - blinkStartCamera >= (blinkDurationCamera)) {
    digitalWrite(signalPin_light, LOW);
    return;
  } else {
    digitalWrite(signalPin_light, HIGH);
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


// Replace the handleMotorCombined() function with this:
void handleMotorCombined() {
  if (!motorRunning) return;

  unsigned long now = millis();

  // Start cycle
  if (motorStartTime == 0) {
    motorStartTime = now;
    direction = 1; // 1 = forward, 2 = reverse
    Serial.println("Motor window started: FORWARD");
    // initialize auto-switch timer so a lack of presses will flip after AUTO_SWITCH_MS
    static unsigned long dummy = 0; // to satisfy compiler if static used below later
    // initialize the "lastSwitchTime" static on first use below by setting it to now
  }

  unsigned long elapsed = now - motorStartTime;

  // Stop when overall window expires
  if (elapsed >= MOTOR_TOTAL_MS) {
    analogWrite(IN1, 0);
    analogWrite(IN2, 0);
    motorRunning = false;
    motorDone = true;
    Serial.println("Motor window expired — stopping motor.");
    motorStartTime = 0;
    direction = 0;
    // reset statics so next run is clean
    // (we cannot directly reset function-statics here; they'll be reinitialized on next run)
    return;
  }

  // --- Static state for debounce / edge detection / auto-switch timer ---
  static int lastLim1 = LOW;
  static int lastLim2 = LOW;
  static unsigned long lastDebounceTime = 0;
  static unsigned long lastSwitchTime = 0; // last time we accepted a switch or auto-switched
  const unsigned long debounceMs = 20;

  // If this is the first time inside after motorStartTime was set, ensure lastSwitchTime is initialized
  if (lastSwitchTime == 0) lastSwitchTime = motorStartTime == 0 ? now : motorStartTime;

  int curLim1 = digitalRead(LIM1);
  int curLim2 = digitalRead(LIM2);

  // If readings changed, bump debounce timestamp
  if (curLim1 != lastLim1 || curLim2 != lastLim2) {
    lastDebounceTime = now;
  }

  // If stable beyond debounce, accept edges
  if (now - lastDebounceTime > debounceMs) {
    bool accepted = false;
    if (curLim1 == HIGH && lastLim1 != HIGH) {
      // LIM1 pressed => force forward
      direction = 1;
      lastSwitchTime = now; // restart auto-switch timer
      Serial.println("LIM1 pressed -> FORWARD (accepted)");
      accepted = true;
    }
    if (!accepted) { // only allow LIM2 to override if LIM1 not accepted this cycle
      if (curLim2 == HIGH && lastLim2 != HIGH) {
        direction = 2;
        lastSwitchTime = now;
        Serial.println("LIM2 pressed -> REVERSE (accepted)");
        accepted = true;
      }
    }
    // If both HIGH simultaneously and not edge-detecting separately then prefer LIM1
    if (!accepted && curLim1 == HIGH && curLim2 == HIGH) {
      direction = 1;
      lastSwitchTime = now;
      Serial.println("Both limits HIGH — prioritizing LIM1 (FORWARD)");
      accepted = true;
    }
  }

  // save current readings for next loop edge detection
  lastLim1 = curLim1;
  lastLim2 = curLim2;

  // --- Auto-switch if no accepted switch within AUTO_SWITCH_MS ---
  if (now - lastSwitchTime >= AUTO_SWITCH_MS) {
    // flip direction
    if (direction == 1) {
      direction = 2;
      Serial.println("AUTO-SWITCH: switching to REVERSE after idle window");
    } else {
      direction = 1;
      Serial.println("AUTO-SWITCH: switching to FORWARD after idle window");
    }
    lastSwitchTime = now; // restart auto-switch timer after flip
  }

  // Apply motor outputs based on current direction

  // Need to change this, basically flip 1 and 2 depending on motor set up
  if (direction == 1) {
    analogWrite(IN1, motorSpeed);
    analogWrite(IN2, 0);
  } else if (direction == 2) {
    analogWrite(IN2, motorSpeed);
    analogWrite(IN1, 0);
  } else {
    // safety: stop if no direction
    analogWrite(IN1, 0);
    analogWrite(IN2, 0);
  }
}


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

