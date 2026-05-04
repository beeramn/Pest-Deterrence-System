  // Pin assignments
const int IN1 = 12;   // Connected to DRV8871 IN1 (PWM)
const int IN2 = 13;   // Connected to DRV8871 IN2 (PWM)
const int LIM1 = 10;
const int LIM2 = 9;  //add second switch, then just change one of the clauses in the if statement to LIM2 

// Set desired motor speed (0–255)
const int motorSpeed = 128;  // 50% duty cycle

void setup() {
  // Configure control pins as outputs
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(LIM1, INPUT);
  pinMode(LIM2, INPUT);
  Serial.begin(9600);
}

void loop() {
  int direction = 1;
  while(direction==1){
    // Serial.println("Rotating at 50% speed, IN1 high");
    analogWrite(IN1, motorSpeed);
    analogWrite(IN2, 0);
    if(digitalRead(LIM1)==HIGH){
      Serial.println("Limit switch 1 pressed, reversing direction");
      direction = 2;
      delay(500);
    }
  }
  while (direction==2) {
    // Serial.println("Rotating at 50% speed, IN2 high");
    analogWrite(IN2, motorSpeed);
    analogWrite(IN1, 0);
    if(digitalRead(LIM1)==1){
      direction = 1;
      Serial.println("Limit switch 2 pressed, reversing direction");
      delay(500);
   }
  }
}

  // // Spin forward at 50% speed
  // Serial.println("Rotating at 50% speed, IN1 high");
  // analogWrite(IN1, motorSpeed);
  // analogWrite(IN2, 0);
  // delay(2000);

  // // Stop (coast)
  // Serial.println("Stopping motor for 2 seconds");
  // analogWrite(IN1, 0);
  // analogWrite(IN2, 0);
  // delay(2000);

  // // Spin reverse at 50% speed
  // //THIS ROTATES MOTOR
  // Serial.println("Rotating at 50% speed, IN2 high");
  // analogWrite(IN1, 0);
  // analogWrite(IN2, motorSpeed);
  // delay(2000);

  // // Stop (coast)
  // analogWrite(IN1, 0);
  // analogWrite(IN2, 0);
  // delay(2000);
// }
