float lastFrontDistanceErrorMM = 0;
float lastFrontDistanceMM = -1;


// -----------------------------------------------------------
//                     Motor Functions
// -----------------------------------------------------------
void motor_driver_setup() {
  pinMode(PWMA, OUTPUT);
  pinMode(DIRA, OUTPUT);
  ledcSetup(PWM_MOTOR_CHANNEL, PWM_MOTOR_FREQ, PWM_MOTOR_RESOLUTION);
  ledcAttachPin(PWMA, PWM_MOTOR_CHANNEL);
  move(0);
}

void move(int speed) {
  motor_command = speed;
  gyro_note_motor_speed(speed);
  ledcWrite(PWM_MOTOR_CHANNEL, abs(speed));
  digitalWrite(DIRA, speed > 0 ? LOW : HIGH);
}

void stop_motor() {
  move(-3);
  delay(100);
  move(0);
}

// -----------------------------------------------------------------
// Helper: turn in place until you hit exactly target_angle
// -----------------------------------------------------------------
void move_until_angle(int speed, double target_angle) {
  int dir = (speed < 0) ? -1 : 1;

  read_gyro_data();
  double error = target_angle - gz;
  while (abs(error) >= 10) {
    read_gyro_data();
    error = target_angle - gz;
    pid_error = (error)*kp + (pid_error - pid_last_error) * kd;
    pid_last_error = pid_error;
    steer(pid_error * dir);
    move(robot_speed);
    flush_messages();
  }
}


void move_until_angle_no_flush(int speed, double target_angle) {
  int dir = (speed < 0) ? -1 : 1;

  read_gyro_data();
  double error = target_angle - gz;
  while (abs(error) >= 10) {
    read_gyro_data();
    error = target_angle - gz;
    pid_error = (error)*kp + (pid_error - pid_last_error) * kd;
    pid_last_error = pid_error;
    steer(pid_error * dir);
    move(speed);
  }
}

void move_until_angle_max(int speed, double target_angle) {
  int dir = (speed < 0) ? -1 : 1;

  read_gyro_data();
  double error = target_angle - gz;
  move(speed);
  while (fabs(error) >= 10.0) {
    read_gyro_data();
    error = target_angle - gz;
    int steer_cmd;
    if (error * dir > 0) {
      steer_cmd = 1;
    } else {
      steer_cmd = -1;
    }
    steer_parking(steer_cmd);  // steer
    move(speed);
    flush_messages();
  }
}


void move_until_angle_max_no_flush(int speed, double target_angle) {
  int dir = (speed < 0) ? -1 : 1;

  const int KICK_SPEED = abs(speed);
  const int KICK_TIME_MS = 50;

  unsigned long startTime = millis();

  read_gyro_data();
  double error = target_angle - gz;

  while (fabs(error) >= 8.0) {
    read_gyro_data();
    error = target_angle - gz;

    int steer_cmd = (error * dir > 0) ? 1 : -1;
    steer_parking(steer_cmd);

    double absErr = fabs(error);

    int driveSpeed;

    if (millis() - startTime < KICK_TIME_MS) {
      driveSpeed = dir * KICK_SPEED;  // FIX: kick in correct direction
    } else {
      if (absErr > 45) {
        driveSpeed = speed;  // Parking: no extra acceleration on large turns
      } else {
        driveSpeed = speed;
      }
    }

    move(driveSpeed);
  }

  move(0);
}

// -----------------------------------------------------------------
// Helper: drive forward target_cm while holding a given gyro angle
// -----------------------------------------------------------------
void move_cm_gyro(int target_cm, int speed, double hold_angle) {
  int dir = (speed < 0) ? -1 : 1;

  noInterrupts();
  encoder_ticks = 0;
  interrupts();

  pid_last_error = 0;
  pid_error = 0;

  move(speed);

  while (read_cm() < target_cm) {
    read_gyro_data();

    double err = hold_angle - gz;
    pid_error = err * kp + ((err - pid_last_error) * kd);
    pid_last_error = err;

    // reverse steering correction when going backward
    steer(pid_error * dir);

    move(speed);
    flush_messages();
  }

  move(0);
  steer(0);
}

// -----------------------------------------------------------
//           ISR & setup for single-edge counting
// -----------------------------------------------------------
void IRAM_ATTR encoderISR() {
  encoder_total_edges++;
  // On A’s rising edge, read B. If B==HIGH we’re turning “forward”
  if (digitalRead(ENCODER_B)) {
    encoder_ticks++;
  } else {
    encoder_ticks--;
  }
}

void encoder_setup() {
  // Enable pull-ups so A/B never float
  pinMode(ENCODER_A, INPUT_PULLUP);
  pinMode(ENCODER_B, INPUT_PULLUP);
  // Attach only A’s rising edge:
  attachInterrupt(digitalPinToInterrupt(ENCODER_A), encoderISR, RISING);
  encoder_ticks = 0;
}

float read_cm() {
  noInterrupts();
  int32_t t = encoder_ticks;
  interrupts();

  float dist_mm = abs(t) * MM_PER_TICK;
  return dist_mm / 10.0f;
}

void move_cm(int target_cm, int speed, double gyro_offset) {
  const bool returningFromCube = (currentState == AFTER_CUBE);
  noInterrupts();
  encoder_ticks = 0;
  interrupts();

  pid_last_error = 0;
  pid_error = 0;

  move(speed);
  while (read_cm() < target_cm) {
    read_gyro_data();
    double error = gyro_offset - gz;
    pid_error = error * kp + ((error - pid_last_error) * kd);
    pid_last_error = error;

    double sign = (speed < 0) ? -1.0 : 1.0;
    steer(pid_error * sign);

    move(speed);
    flush_messages();
    if (returningFromCube && cornerViewActive) return;
  }
}


// -----------------------------------------------------------
//                    Steering Functions
// -----------------------------------------------------------
void steering_servo_setup() {
  steeringServo.attach(STEERING_SERVO);
  delay(100);

  //steeringServo.write(STEERING_LEFT);
  //delay(300);
  //steeringServo.write(STEERING_RIGHT);
  //delay(300);
  steeringServo.write(STEERING_CENTER);
  delay(300);
}

void steer(double steering_angle) {
  // Clamp input between -1 and 1
  if (steering_angle > 1) steering_angle = 1;
  if (steering_angle < -1) steering_angle = -1;

  // Map to servo range
  steering_angle = map_double(steering_angle, -1, 1, STEERING_LEFT, STEERING_RIGHT);
  steeringServo.write(steering_angle);
}

void steer_parking(double steering_angle) {
  // Clamp input between -1 and 1
  if (steering_angle > 1) steering_angle = 1;
  if (steering_angle < -1) steering_angle = -1;

  // Map to servo range
  steering_angle = map_double(steering_angle, -1, 1, STEERING_LEFT_PARK, STEERING_RIGHT_PARK);
  steeringServo.write(steering_angle);
}

void move_straight_on_gyro(double speed, long duration_ms) {
  int sign = speed >= 0 ? 1 : -1;

  unsigned long start_time = millis();
  while (millis() - start_time < duration_ms) {
    read_gyro_data();
    double err = current_angle_gyro - gz;  // try to hold a constant angle
    pid_error = (err)*kp + (pid_error - pid_last_error) * kd;
    pid_last_error = pid_error;

    steer(pid_error * sign);
    move(speed);
    Serial0.flush();
    flush_messages();
  }
}


void move_straight_on_gyro_no_flush(double speed, long duration_ms) {
  int sign = speed >= 0 ? 1 : -1;

  unsigned long start_time = millis();
  while (millis() - start_time < duration_ms) {
    read_gyro_data();
    double err = current_angle_gyro - gz;  // try to hold a constant angle
    pid_error = (err)*kp + (pid_error - pid_last_error) * kd;
    pid_last_error = pid_error;

    steer(pid_error * sign);
    move(speed);
  }
}

// ===========================================================
// Move until distance sensor reads target distance (front/back)
// Maintains a target heading using the gyro.
// Keeps running until the distance is within tolerance band.
// ===========================================================
void move_to_distance(DistanceDir dir, float target_mm, float tol_mm, int base_speed, double hold_angle) {
  // speed plan
  const int MIN_SPEED = 50;            // must be enough to move
  const int MAX_SPEED = 60;            // cap by caller
  const int SEARCH_SPEED = MIN_SPEED;  // speed while sensor = -1

  // FRONT sensor "forward" is + ; BACK sensor "forward" is -
  const int forward_sign = (dir == FRONT_DIR) ? +1 : -1;

  pid_last_error = 0;
  pid_error = 0;

  while (true) {
    // --- Read sensor ---
    float d_mm = readDistanceMM(dir);

    if (d_mm < 0) {
      // No measurement: move in the forward direction for this sensor
      read_gyro_data();
      double err_ang = hold_angle - gz;
      pid_error = (err_ang)*kp + ((err_ang - pid_last_error) * kd);
      pid_last_error = err_ang;

      // keep steering consistent when moving backward
      double steer_cmd = pid_error * (forward_sign >= 0 ? 1.0 : -1.0);
      steer(steer_cmd);

      move(forward_sign * SEARCH_SPEED);
      flush_messages();
      continue;  // try reading again
    }

    // --- We have a valid distance: control to target ---
    float delta = d_mm - target_mm;  // >0 too far, <0 too close
    if (fabs(delta) <= tol_mm) {
      move(0);
      break;  // done
    }

    // Decide direction to reduce error:
    // FRONT: too far → forward (+) ; BACK: too far → backward (–)
    int error_sign = (delta > 0) ? +1 : -1;
    int commanded_sign = forward_sign * error_sign;

    // Proportional speed magnitude (clamped)
    float mag = map_double(fminf(fabs(delta), 300.0f), 0, 300.0, MIN_SPEED, MAX_SPEED);
    int speed_cmd = commanded_sign * int(mag);

    // --- Gyro hold ---
    read_gyro_data();
    double err_ang = hold_angle - gz;
    pid_error = (err_ang)*kp + ((err_ang - pid_last_error) * kd);
    pid_last_error = err_ang;

    // Flip steering when going backward so correction stays intuitive
    double steer_cmd = pid_error * (speed_cmd >= 0 ? 1.0 : -1.0);
    steer(steer_cmd);

    move(speed_cmd);
    flush_messages();
  }
}


// --- Common detect rule: wall is seen only if 1 < d < 300 (mm)
static inline bool is_wall_seen(float d_mm) {
  return (d_mm > 5.0f && d_mm < 200.0f);
}


// Move straight (gyro hold) until side sensor goes:
// DETECT  ->  NO DETECT  ->  DETECT (single edge transitions, no multi-sample debounce)
void move_gyro_until_side_detect_cycle(DistanceDir side, int speed, double hold_angle) {
  digitalWrite(DEBUG_LED1, LOW);
  digitalWrite(DEBUG_LED2, LOW);
  if (!(side == LEFT_DIR || side == RIGHT_DIR)) return;

  pid_last_error = 0;
  pid_error = 0;

  uint8_t phase = 0;  // 0: wait DETECT, 1: wait NO DETECT, 2: wait DETECT -> stop
  bool last_detected = false;
  bool first_read = true;

  move(speed);

  while (true) {
    // --- Gyro hold ---
    read_gyro_data();
    double err = hold_angle - gz;
    pid_error = err * kp + (err - pid_last_error) * kd;
    pid_last_error = err;

    int dir = (speed < 0) ? -1 : 1;
    steer(pid_error * dir);
    move(speed);

    // --- Single read & classify using the rule 1 < d < 300 ---
    float d = readDistanceMM(side);
    bool detected = is_wall_seen(d);

    if (first_read) {
      last_detected = detected;
      first_read = false;
    }

    // --- Phase machine on single edges ---
    if (phase == 0) {
      if (!last_detected && detected) {  // rising edge
        phase = 1;
      }
    } else if (phase == 1) {
      digitalWrite(DEBUG_LED1, HIGH);
      if (last_detected && !detected) {  // falling edge
        phase = 2;
      }
    } else {  // phase == 2
      digitalWrite(DEBUG_LED2, HIGH);
      if (!last_detected && detected) {  // rising edge -> done
        break;
      }
    }

    last_detected = detected;
    // optional: small yield if needed
    // delay(1);
  }

  move(0);
  steer(0);
}













// ===========================================================
// Move to FRONT distance using Pololu 300cm sensor + gyro hold
// Better PID version:
// - Forward and backward both use gyro correction
// - Backward steering is inverted correctly
// - Separate steering limits for forward and reverse
// - Slows down near target
// - Stops only when distance is stable inside tolerance
// ===========================================================
// Median of three fresh PWM frames; keep integrating the gyro while waiting.
float parking_front_median() {
  uint32_t lastStamp;
  captured_distance_mm(0, lastStamp);
  float samples[3];
  int count = 0;
  while (count < 3) {
    read_gyro_data();
    uint32_t stamp;
    float d = captured_distance_mm(0, stamp);
    if (stamp == lastStamp) continue;
    lastStamp = stamp;
    if (d < 0) {
      count = 0;
      continue;
    }
    samples[count++] = d;
  }
  if (samples[0] > samples[1]) {
    float t = samples[0];
    samples[0] = samples[1];
    samples[1] = t;
  }
  if (samples[1] > samples[2]) {
    float t = samples[1];
    samples[1] = samples[2];
    samples[2] = t;
  }
  if (samples[0] > samples[1]) {
    float t = samples[0];
    samples[0] = samples[1];
    samples[1] = t;
  }
  return samples[1];
}

void parking_align_settle() {
  move(0);
  steer(0);
  uint32_t start = millis();
  while (millis() - start < PARK_ALIGN_SETTLE_MS) read_gyro_data();
}

void move_to_front_distance(float target_mm, float tol_mm, int base_speed, double hold_angle, bool debug) {
  const float band = fmaxf(tol_mm, PARK_ALIGN_BAND_MM);
  const int maxPwm = abs(base_speed);
  const int minPwm = min(maxPwm, PARK_ALIGN_MIN_PWM);
  parking_align_settle();
  float measured = parking_front_median();
  while (true) {
    const float delta = measured - target_mm;
    if (fabs(delta) <= band) {
      float confirmed = parking_front_median();
      if (fabs(confirmed - target_mm) <= band) {
        measured = confirmed;
        break;
      }
      measured = confirmed;
      continue;
    }
    const int direction = delta > 0 ? 1 : -1;
    const bool fine = fabs(delta) <= PARK_ALIGN_FINE_MM;
    // Continuous proportional approach far away, short corrections near target.
    const uint32_t pulseMs = (uint32_t)constrain(fabs(delta) * 1.5f, 20.0f, 65.0f);
    uint32_t start = millis(), lastStamp;
    float filtered = measured;
    captured_distance_mm(0, lastStamp);
    double previousError = hold_angle - gz;
    while (true) {
      read_gyro_data();
      uint32_t stamp;
      float live = captured_distance_mm(0, stamp);
      if (live < 0) break;  // settle, reacquire, then resume alignment
      if (stamp != lastStamp) {
        lastStamp = stamp;
        filtered = 0.5f * filtered + 0.5f * live;
        // Stop before a reversal; remeasure only after settling.
        if (direction * (live - target_mm) <= band || direction * (filtered - target_mm) <= (fine ? band : PARK_ALIGN_FINE_MM)) break;
      }
      if (fine && millis() - start >= pulseMs) break;
      int pwm = minPwm + (int)((maxPwm - minPwm) * constrain(fabs(filtered - target_mm) / 180.0f, 0.0f, 1.0f));
      double error = hold_angle - gz;
      double correction = error * kp_park + (error - previousError) * kd_park;
      previousError = error;
      steer(direction * constrain(correction, -0.5, 0.5));
      move(direction * pwm);
    }
    parking_align_settle();
    measured = parking_front_median();
    if (debug) {
      Serial.print("Parking front mm: ");
      Serial.println(measured);
    }
  }
  move(0);
  steer(0);
  lastFrontDistanceMM = measured;
  lastFrontDistanceErrorMM = measured - target_mm;
}

void parking_advance_15cm(double heading) {
  noInterrupts();
  encoder_ticks = 0;
  interrupts();
  double previousError = heading - gz;
  while (read_cm() < 16.0f) {
    read_gyro_data();
    double error = heading - gz;
    steer(constrain(error * kp + (error - previousError) * kd, -1.0, 1.0));
    previousError = error;
    move(PARK_APPROACH_PWM);
  }
}

// Complete the actual first parking turn, including coast and residual error.
void parking_turn_precise(double target) {
  while (true) {
    read_gyro_data();
    double error = target - gz;
    if (fabs(error) <= PARK_TURN_TOL_DEG || (fabs(error) < 4.0 && error * gyroRateDps > 0.0 && fabs(error) <= fabs(gyroRateDps) * 0.045)) {
      move(0);
      steer(0);
      uint32_t settled = millis();
      while (millis() - settled < 180UL) read_gyro_data();
      if (fabs(target - gz) <= PARK_TURN_TOL_DEG && fabs(gyroRateDps) < 2.0) break;
      continue;
    }
    double predicted = error - gyroRateDps * 0.025;
    // Strong initial steering, then reduced steering near the target.
    double command = constrain(predicted * 0.12, -1.0, 1.0);
    if (command * error <= 0.0) command = error * 0.12;
    if (fabs(command) < 0.20) command = error > 0 ? 0.20 : -0.20;
    steer(command);
    move(PARK_TURN_PWM);
  }
  pid_error = 0;
  pid_last_error = 0;
}

// Read camera commands during corner approach/turn, without consuming a new marker.
// execute_command only processes a turn on the explicit TCS_MARKER event.
bool corner_camera_priority() {
  while (Serial0.available() > 0) {
    char c = Serial0.read();
    if (c == '\n') {
      String msg = receivedMessage;
      receivedMessage = "";
      msg.trim();
      msg.toUpperCase();
      if (msg.startsWith("S") || msg == "RED" || msg == "GREEN" || msg == "R" || msg == "G") {
        execute_command(msg);
      }
    } else {
      receivedMessage += c;
    }
  }
  return currentState == FOLLOW_CUBE || currentState == AVOID_CUBE;
}

// Capture complete high pulses on both edges. Index 0=front, 1=left, 2=right.
void IRAM_ATTR capture_distance_edge(uint8_t i, int pin) {
  uint32_t now = micros();
  if (digitalRead(pin)) {
    pwmRiseUs[i] = now;
    pwmSawRise[i] = true;
  } else if (pwmSawRise[i]) {
    pwmWidthUs[i] = now - pwmRiseUs[i];
    pwmStampUs[i] = now;
    pwmSawRise[i] = false;
  }
}
void IRAM_ATTR front_pwm_edge() {
  capture_distance_edge(0, PWM_DIST_FRONT);
}
void IRAM_ATTR left_pwm_edge() {
  capture_distance_edge(1, PWM_DIST_LEFT);
}
void IRAM_ATTR right_pwm_edge() {
  capture_distance_edge(2, PWM_DIST_RIGHT);
}
void distance_capture_setup() {
  attachInterrupt(digitalPinToInterrupt(PWM_DIST_FRONT), front_pwm_edge, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PWM_DIST_LEFT), left_pwm_edge, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PWM_DIST_RIGHT), right_pwm_edge, CHANGE);
}
float captured_distance_mm(uint8_t i, uint32_t &stamp) {
  noInterrupts();
  uint32_t width = pwmWidthUs[i];
  stamp = pwmStampUs[i];
  interrupts();
  if (!stamp || (uint32_t)(micros() - stamp) > 100000UL || width < 1000 || width > 1850) return -1;
  float mm = (width - 1000) * (i == 0 ? 4.0f : 0.75f);
  if (mm > (i == 0 ? 3000.0f : 500.0f)) return -1;
  return mm;
}
void drive_follow_with_inner_guard() {
  double command = constrain((double)follow_cube_angle, -1.0, 1.0);
  int speed = FOLLOW_CUBE_SPEED;
  if (turn_direction != 0) {
    uint32_t stamp;
    float d = captured_distance_mm(turn_direction > 0 ? 2 : 1, stamp);
    double inward = turn_direction * command;
    double yaw = turn_direction * (gz - current_angle_gyro);
    // A near side wall overrides inward camera steering, never stops the run.
    // If the wall is outside sensor range, only cap excessive inward heading.
    if (d >= 0 && d < FOLLOW_INNER_WARN_MM) {
      double limit = constrain((d - FOLLOW_INNER_MIN_MM) / (FOLLOW_INNER_WARN_MM - FOLLOW_INNER_MIN_MM), 0.0f, 1.0f);
      inward = min(inward, limit);
      if (d <= FOLLOW_INNER_MIN_MM) inward = min(inward, -0.35);
      speed = min(speed, FOLLOW_GUARD_PWM);
    }
    if (yaw > FOLLOW_INNER_MAX_HEADING) inward = min(inward, -0.15);
    command = turn_direction * inward;
  }
  steer(command);
  move(speed);
}

// AFTER_CUBE at a marker: use the next-side viewing heading, without
// blocking the camera. Full next-side heading is kept for cube logic.
void begin_corner_view(double oldHeading, double nextHeading) {
  cornerPending = false;
  inner_guard_active = false;
  cornerViewOldHeading = oldHeading;
  cornerViewHeading = nextHeading - turn_direction * CORNER_VIEW_DEG;
  cornerViewForwardMM = 0;
  cornerViewTravelMM = 0;
  cornerViewEdges = encoder_total_edges;
  cornerViewPrevYaw = gz;
  uint32_t stamp;
  const float front = captured_distance_mm(0, stamp);
  // Only use the front beam as an old-side wall reference when nearly aligned.
  const double yawError = gz - oldHeading;
  cornerViewWallMM = CORNER_FRONT_MM;
  if (fabs(yawError) <= 12.0 && front >= 450.0f && front <= 1000.0f) {
    cornerViewWallMM = front * cos(yawError * DEG_TO_RAD);
  }
  current_angle_gyro = nextHeading;
  currentState = PID;
  cornerViewActive = true;
  pid_error = pid_last_error = 0;
}

void update_corner_view() {
  if (!cornerViewActive) return;
  const uint32_t edges = encoder_total_edges;
  const double ds = (uint32_t)(edges - cornerViewEdges) * MM_PER_TICK;
  cornerViewEdges = edges;
  const double midYaw = (cornerViewPrevYaw + gz) * 0.5;
  cornerViewPrevYaw = gz;
  cornerViewTravelMM += ds;
  cornerViewForwardMM += ds * cos((midYaw - cornerViewOldHeading) * DEG_TO_RAD);

  // Estimate old-side forward displacement during the remaining arc.
  // Extend old-side forward displacement to exit farther from the inner wall.
  // Positive outward correction decreases clearance to the old front wall.
  const double progressDeg = constrain(turn_direction * (gz - cornerViewOldHeading), 0.0, 90.0);
  const double remainingArcMM = CORNER_VIEW_RADIUS_MM * (1.0 - sin(progressDeg * DEG_TO_RAD));
  const double desiredForwardMM = cornerViewWallMM - (CORNER_FRONT_MM - CORNER_VIEW_RADIUS_MM) + CORNER_VIEW_OUTWARD_MM;
  const bool viewingHeadingReached = progressDeg >= (90.0 - CORNER_VIEW_DEG - 5.0);
  if ((viewingHeadingReached && cornerViewForwardMM + remainingArcMM >= desiredForwardMM) || cornerViewTravelMM >= CORNER_VIEW_MAX_TRAVEL_MM) {
    cornerViewActive = false;
    pid_error = pid_last_error = 0;
    // current_angle_gyro already contains the full +/-90-degree heading.
  }
}

// Normal PID continues on the old heading until a valid front reading
// reaches the threshold. Then PID itself executes the 90-degree turn.
void service_pending_corner() {
  if (!cornerPending || currentState != PID) return;
  uint32_t stamp = 0;
  const float front = captured_distance_mm(0, stamp);
  const float thresholdMM = (RUN_MODE == 0) ? OPEN_CORNER_FRONT_MM : CORNER_FRONT_MM;
  if (front < 0.0f || front > thresholdMM) return;
  cornerPending = false;
  current_angle_gyro = cornerPendingHeading;
  pid_error = 0;
  pid_last_error = 0;
  lastTurnTime = millis();
}

// sensorSide: 'L' = left sensor, 'R' = right sensor
// speed: positive = forward, negative = backward
// stopDistanceMM: robot stops when selected sensor sees distance smaller than this
// debug: true = prints gyro, PID, and sensor values
void move_straight_until_distance(char sensorSide, double speed, int stopDistanceMM, bool debug, bool stop_stil) {
  int sign = speed >= 0 ? 1 : -1;

  pid_last_error = 0;

  if (debug) {
    Serial.println("=== move_straight_until_distance START ===");

    Serial.print("Sensor side: ");
    Serial.println(sensorSide);

    Serial.print("Speed: ");
    Serial.println(speed);

    Serial.print("Stop distance: ");
    Serial.print(stopDistanceMM);
    Serial.println(" mm");

    Serial.print("Hold angle: ");
    Serial.println(current_angle_gyro);
  }

  while (true) {
    read_gyro_data();

    double err = current_angle_gyro - gz;

    double derivative = err - pid_last_error;
    pid_error = err * kp + derivative * kd;
    pid_last_error = err;

    steer(pid_error * sign);
    move(speed);

    int distance = -1;

    if (sensorSide == 'L' || sensorSide == 'l') {
      distance = readLeftDistanceMM();
    } else if (sensorSide == 'R' || sensorSide == 'r') {
      distance = readRightDistanceMM();
    } else {
      move(0);
      steer(0);

      if (debug) {
        Serial.println("ERROR: Invalid sensor side. Use 'L' or 'R'.");
        Serial.println("=== move_straight_until_distance STOP ===");
      }

      break;
    }

    if (debug) {
      Serial.print("gyro=");
      Serial.print(gz);

      Serial.print(" | target=");
      Serial.print(current_angle_gyro);

      Serial.print(" | err=");
      Serial.print(err);

      Serial.print(" | pid=");
      Serial.print(pid_error);

      Serial.print(" | sensor=");
      Serial.print(sensorSide);

      Serial.print(" | distance=");
      if (distance == -1) {
        Serial.print("NO OBJECT");
      } else {
        Serial.print(distance);
        Serial.print(" mm");
      }

      Serial.print(" | stop<");
      Serial.print(stopDistanceMM);
      Serial.println(" mm");
    }

    if (distance != -1 && distance < stopDistanceMM) {
      if (stop_stil) {
        move(0);
        steer(0);
      }

      if (debug) {
        Serial.println("Object detected under limit. Robot stopped.");
        Serial.println("=== move_straight_until_distance END ===");
      }

      break;
    }
  }
}
