/*
 * PID Line-Following Robot (5x TCRT5000 + L298N)
 * ----------------------------------------------
 * Startup auto-calibration (robot spins over the line to learn each
 * sensor's min/max), weighted-average line position, PID steering,
 * and lost-line recovery that turns toward the last seen side.
 * Author: Gudipudi Sravan Kumar | MIT License
 */
const uint8_t SENSORS[5] = {A0, A1, A2, A3, A4};
const uint8_t ENA = 5, IN1 = 7, IN2 = 8, ENB = 6, IN3 = 9, IN4 = 10;
const uint8_t PIN_START = 2;

float Kp = 0.08, Ki = 0.0002, Kd = 0.9;
const int BASE_SPEED = 150, MAX_SPEED = 230;
int sMin[5], sMax[5];
float integral = 0, lastError = 0;

void drive(int left, int right) {
  left = constrain(left, -255, 255);
  right = constrain(right, -255, 255);
  digitalWrite(IN1, left >= 0);  digitalWrite(IN2, left < 0);
  digitalWrite(IN3, right >= 0); digitalWrite(IN4, right < 0);
  analogWrite(ENA, abs(left));
  analogWrite(ENB, abs(right));
}

void calibrate() {
  for (uint8_t i = 0; i < 5; i++) { sMin[i] = 1023; sMax[i] = 0; }
  unsigned long t0 = millis();
  while (millis() - t0 < 3000) {              // spin in place for 3 s
    drive(120, -120);
    for (uint8_t i = 0; i < 5; i++) {
      int v = analogRead(SENSORS[i]);
      sMin[i] = min(sMin[i], v);
      sMax[i] = max(sMax[i], v);
    }
  }
  drive(0, 0);
}

// returns line position -2000..+2000 (0 = centred), or NAN if line lost
float linePosition() {
  long weighted = 0, total = 0;
  for (uint8_t i = 0; i < 5; i++) {
    int v = map(analogRead(SENSORS[i]), sMin[i], sMax[i], 0, 1000);
    v = constrain(v, 0, 1000);                 // 1000 = black line
    weighted += (long)v * (i * 1000 - 2000);
    total += v;
  }
  if (total < 300) return NAN;
  return (float)weighted / total;
}

void setup() {
  Serial.begin(115200);
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(PIN_START, INPUT_PULLUP);
  while (digitalRead(PIN_START) == HIGH) {}    // wait for the start button
  calibrate();
  Serial.println(F("time_ms,position,correction,left,right"));
}

void loop() {
  static unsigned long lastLoop = 0, lastLog = 0;
  if (micros() - lastLoop < 2000) return;      // 500 Hz control loop
  lastLoop = micros();

  float pos = linePosition();
  if (isnan(pos)) {                            // recover toward last side seen
    drive(lastError > 0 ? 160 : -160, lastError > 0 ? -160 : 160);
    return;
  }
  float error = pos;
  integral = constrain(integral + error, -20000, 20000);
  float correction = Kp * error + Ki * integral + Kd * (error - lastError);
  lastError = error;

  int left = constrain(BASE_SPEED + correction, -MAX_SPEED, MAX_SPEED);
  int right = constrain(BASE_SPEED - correction, -MAX_SPEED, MAX_SPEED);
  drive(left, right);

  if (millis() - lastLog >= 50) {
    lastLog = millis();
    Serial.print(millis()); Serial.print(','); Serial.print(pos, 0);
    Serial.print(','); Serial.print(correction, 1); Serial.print(',');
    Serial.print(left); Serial.print(','); Serial.println(right);
  }
}
