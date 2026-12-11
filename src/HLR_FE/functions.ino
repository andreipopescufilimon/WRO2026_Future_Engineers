void tcs_poll_everywhere() {
  tcs_update_fast();

  if (!tcsExecutingMarker) {
    tcs_process_marker();
  }
}

bool tcs_is_expected_marker_detected() {
  // Unknown direction: accept first BLUE or ORANGE
  if (turn_direction == 0) {
    return tcsCurrentColor == TCS_BLUE || tcsCurrentColor == TCS_RED;
  }

  // Direction already known
  if (turn_direction == -1) {
    return tcsCurrentColor == TCS_BLUE;
  }

  if (turn_direction == 1) {
    return tcsCurrentColor == TCS_RED;
  }

  return false;
}

void tcs_write8(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(TCS34725_ADDR);
  Wire.write(TCS_CMD | reg);
  Wire.write(value);
  Wire.endTransmission();
}

uint8_t tcs_read8(uint8_t reg) {
  Wire.beginTransmission(TCS34725_ADDR);
  Wire.write(TCS_CMD | reg);
  Wire.endTransmission(false);

  Wire.requestFrom(TCS34725_ADDR, (uint8_t)1);

  if (Wire.available()) {
    return Wire.read();
  }

  return 0;
}

void tcs_setup_fast() {
  // Wire is already started by gyro_setup(), but this is safe
  Wire.begin();

  // Safe speed for TCS34725 and BMI088 on same I2C bus
  Wire.setClock(400000);

  // Power on
  tcs_write8(TCS_ENABLE, TCS_PON);
  delay(3);

  // Fastest integration
  tcs_write8(TCS_ATIME, TCS_ATIME_FAST);

  // Gain
  tcs_write8(TCS_CONTROL, TCS_GAIN_FAST);

  // Enable RGBC
  tcs_write8(TCS_ENABLE, TCS_PON | TCS_AEN);

  delay(3);

  tcsReady = true;
}

bool tcs_read_raw_fast() {
  if (!tcsReady) return false;

  // Do not hammer I2C faster than the sensor can update
  if (micros() - tcsLastReadMicros < 1800) {
    return false;
  }

  uint8_t status = tcs_read8(TCS_STATUS);

  // Bit 0 = valid color data
  if (!(status & 0x01)) {
    return false;
  }

  Wire.beginTransmission(TCS34725_ADDR);
  Wire.write(TCS_CMD | TCS_AUTO_INC | TCS_CDATAL);
  Wire.endTransmission(false);

  Wire.requestFrom(TCS34725_ADDR, (uint8_t)8);

  if (Wire.available() < 8) {
    return false;
  }

  tcsC = Wire.read();
  tcsC |= Wire.read() << 8;

  tcsR = Wire.read();
  tcsR |= Wire.read() << 8;

  tcsG = Wire.read();
  tcsG |= Wire.read() << 8;

  tcsB = Wire.read();
  tcsB |= Wire.read() << 8;

  tcsLastReadMicros = micros();

  return true;
}

TCSColor tcs_detect_color_fast() {
  if (tcsC < TCS_MIN_CLEAR) {
    return TCS_NONE;
  }

  uint32_t sum = (uint32_t)tcsR + tcsG + tcsB;
  if (sum < 10) {
    return TCS_UNKNOWN;
  }

  // Ratios multiplied by 1000, faster than float
  uint16_t r = ((uint32_t)tcsR * 1000) / sum;
  uint16_t g = ((uint32_t)tcsG * 1000) / sum;
  uint16_t b = ((uint32_t)tcsB * 1000) / sum;

  // WHITE from your sample:
  // R about 443, G about 346, B about 211
  if (tcsC > 700 && r > 360 && r < 520 && g > 250 && g < 430 && b > 140 && b < 300) {
    return TCS_WHITE;
  }

  // ORANGE usually has high red, medium green, low blue
  if (r > 450 && g > 260 && g < 420 && b < 240 && r > g && g > b) {
    return TCS_ORANGE;
  }

  // BLUE usually has strongest blue ratio
  if (b > 330 && b > r && b > g) {
    return TCS_BLUE;
  }

  // RED cube or red mark
  if (r > 520 && r > g && r > b) {
    return TCS_RED;
  }

  // GREEN cube or mark
  if (g > 430 && g > r && g > b) {
    return TCS_GREEN;
  }

  return TCS_UNKNOWN;
}

void tcs_update_fast() {
  if (!tcs_read_raw_fast()) {
    return;
  }

  TCSColor color = tcs_detect_color_fast();
  tcsCurrentColor = color;

  if (color == TCS_WHITE) {
    tcsLastWhiteMs = millis();

    if (millis() - tcsLastMarkerMs > TCS_REARM_WHITE_MS) {
      tcsMarkerArmed = true;
    }
  }

  // Unknown direction: first valid marker is allowed to latch
  if (turn_direction == 0) {
    if (color == TCS_BLUE || color == TCS_RED) {
      tcsLatchedColor = color;
    }
  } else if (turn_direction == -1 && color == TCS_BLUE) {
    tcsLatchedColor = color;
  } else if (turn_direction == 1 && color == TCS_RED) {
    tcsLatchedColor = color;
  }
}

void tcs_process_marker() {
  if (cornerPending || cornerViewActive) { tcsLatchedColor = TCS_NONE; return; }
  if (!tcsMarkerArmed) {
    tcsLatchedColor = TCS_NONE;
    return;
  }

  if (millis() - tcsLastMarkerMs < TCS_MARKER_LOCK_MS) {
    tcsLatchedColor = TCS_NONE;
    return;
  }

  if (tcsLatchedColor == TCS_NONE) {
    return;
  }

  // If turn_direction is unknown, first BLUE/ORANGE marker decides it
  if (turn_direction == 0) {
    if (tcsLatchedColor == TCS_BLUE) {
      turn_direction = -1;
    } 
    else if (tcsLatchedColor == TCS_RED) {
      turn_direction = 1;
    } 
    else {
      tcsLatchedColor = TCS_NONE;
      return;
    }
  }

  // After direction is known, reject wrong marker
  if (turn_direction == -1 && tcsLatchedColor != TCS_BLUE) {
    tcsLatchedColor = TCS_NONE;
    return;
  }

  if (turn_direction == 1 && tcsLatchedColor != TCS_RED) {
    tcsLatchedColor = TCS_NONE;
    return;
  }

  tcsMarkerArmed = false;
  tcsLastMarkerMs = millis();

  tcsExecutingMarker = true;
  execute_command("TCS_MARKER");
  tcsExecutingMarker = false;

  tcsLatchedColor = TCS_NONE;
}

const char* tcs_color_name(TCSColor color) {
  switch (color) {
    case TCS_WHITE: return "WHITE";
    case TCS_BLUE: return "BLUE";
    case TCS_ORANGE: return "ORANGE";
    case TCS_RED: return "RED";
    case TCS_GREEN: return "GREEN";
    case TCS_UNKNOWN: return "UNKNOWN";
    default: return "NONE";
  }
}

// ===========================================================
// Pololu Pulse Width Distance Sensor
// 50cm max version
// OUT pin must go to a DIGITAL pin
// Returns distance in mm
// Returns -1 when no object is detected
// ===========================================================

#define POLOLU_SENSOR_TIMEOUT_US 30000UL
#define POLOLU_NO_DETECT_US 1850
#define POLOLU_MAX_DISTANCE_MM 500

bool debugDistanceSensors = false;

// Reads one Pololu pulse-width distance sensor
int readPololuDistanceMM(uint8_t sensorPin) {
  unsigned long pulse = pulseIn(sensorPin, HIGH, POLOLU_SENSOR_TIMEOUT_US);

  // No pulse received
  if (pulse == 0) {
    return -1;
  }

  // Around 2000 us means no detection
  if (pulse > POLOLU_NO_DETECT_US) {
    return -1;
  }

  // Formula from Pololu:
  // distance_mm = (pulse_us - 1000) * 3 / 4
  int distanceMM = (int)((pulse - 1000) * 3 / 4);

  if (distanceMM < 0) distanceMM = 0;
  if (distanceMM > POLOLU_MAX_DISTANCE_MM) distanceMM = POLOLU_MAX_DISTANCE_MM;

  return distanceMM;
}

// Use your global pins:
// LEFT_DIR  = left sensor OUT pin
// RIGHT_DIR = right sensor OUT pin

int readLeftDistanceMM() {
  return readPololuDistanceMM(PWM_DIST_LEFT);
}

int readRightDistanceMM() {
  return readPololuDistanceMM(PWM_DIST_RIGHT);
}



#define POLOLU_300_TIMEOUT_US 35000UL
#define POLOLU_NO_DETECT_US 1850



float readFrontDistanceMM() {
  unsigned long pulse = pulseIn(PWM_DIST_FRONT, HIGH, POLOLU_300_TIMEOUT_US);

  if (pulse < 1000) {
    return -1;
  }

  if (pulse > POLOLU_NO_DETECT_US) {
    return -1;
  }

  // Pololu 300cm version:
  // distance_mm = (pulse_us - 1000) * 4
  float distanceMM = ((long)pulse - 1000L) * 4.0f;

  if (distanceMM < 0) distanceMM = 0;

  return distanceMM;
}




#define AVOIDANCE_ANGLE 50  // how far to pivot around the cube
int delayTurns = (RUN_MODE == 0) ? 1000 : 1500;      // 1500 - Cubes ; 700 - Open

void flush_messages() {
  tcs_poll_everywhere();
  while (Serial0.available() > 0) {
    char receivedChar = Serial0.read();
    if (receivedChar == '\n') {
      receivedMessage = "";
    } else {
      receivedMessage += receivedChar;
    }
  }
}


// -----------------------------------------------------------
//                Pololu Distance Sensor
// -----------------------------------------------------------

// ======= Pololu PWM Distance Sensor Settings =======
float readDistanceMM(DistanceDir dir) {
  int pin;
  switch (dir) {
    case FRONT_DIR: pin = PWM_DIST_FRONT; break;  // 300 cm
    case BACK_DIR: pin = PWM_DIST_BACK; break;    // 130 cm
    case LEFT_DIR: pin = PWM_DIST_LEFT; break;    // 50 cm
    case RIGHT_DIR: pin = PWM_DIST_RIGHT; break;  // 50 cm
    default: return -1;
  }

  pinMode(pin, INPUT);  // if your sensor is open-drain, use INPUT_PULLUP

  // Re-sync so we start at the beginning of the next cycle.
  pulseInLong(pin, LOW, 100000);                     // wait up to 100 ms for LOW
  unsigned long t = pulseInLong(pin, HIGH, 100000);  // measure HIGH width

  if (t == 0) return -1;    // timeout = no reading
  if (t > 1850) return -1;  // Pololu “no detect” window

  float mm;
  if (dir == FRONT_DIR) mm = (t - 1000) * 4.0f;      // 300 cm
  else if (dir == BACK_DIR) mm = (t - 1000) * 2.0f;  // 130 cm
  else mm = (t - 1000) * 0.75f;                      // 50 cm (left/right)

  if (mm < 0) mm = 0;
  return mm;
}


void debug_distance_infinite(DistanceDir dir) {
  while (true) {
    float d_mm = readDistanceMM(dir);

    if (dir == FRONT_DIR) {
      Serial.print("Front distance: ");
    } else if (dir == BACK_DIR) {
      Serial.print("Back distance: ");
    } else {
      Serial.print("Other distance: ");
    }

    if (d_mm < 0) {
      Serial.println("No reading");
    } else {
      Serial.print(d_mm);
      Serial.println(" mm");
    }
  }
}

// -----------------------------------------------------------
//                Cube Following / Avoidance Functions
// -----------------------------------------------------------
void inner_guard_begin() {
  inner_guard_active = (turn_direction != 0 && cube_last == turn_direction);
  inner_guard_side = turn_direction;
  inner_guard_edges = encoder_total_edges;
  inner_guard_x = 0;
  inner_guard_heading = current_angle_gyro;
  inner_guard_prev_yaw = gz;
}

void inner_guard_update() {
  if (!inner_guard_active) return;
  uint32_t edges = encoder_total_edges;
  uint32_t delta = edges - inner_guard_edges;
  inner_guard_edges = edges;
  double angle = ((inner_guard_prev_yaw + gz) * 0.5 - inner_guard_heading) * DEG_TO_RAD;
  inner_guard_prev_yaw = gz;
  // All original cube avoidance movements are forward.
  inner_guard_x += inner_guard_side * delta * MM_PER_TICK * sin(angle);
}

bool inner_guard_should_align() {
  if (!inner_guard_active || currentState != AFTER_CUBE) return false;
  double inward = inner_guard_side * (gz - inner_guard_heading);
  if (inward <= 0) return false;
  double theta = min(inward, 90.0) * DEG_TO_RAD;
  double projected = inner_guard_x + INNER_GUARD_RADIUS_MM * (1.0 - cos(theta));
  return projected >= -INNER_GUARD_MARGIN_MM;
}

void inner_guard_resume_pid() {
  inner_guard_active = false;
  currentState = PID;
  double error = current_angle_gyro - gz;
  pid_error = error * kp;
  pid_last_error = pid_error;
  steer(pid_error);
  move(robot_speed);
}

void pass_cube(char cube_direction) {
  // Sample D9 once at entry; reverse the requested cube side if HIGH.
  if (digitalRead(DIGITAL_DIST_SENSOR) == HIGH || digitalRead(DIGITAL_DIST_SENSOR2) == HIGH) {
    cube_direction = (cube_direction == 'R') ? 'L' : 'R';
  }

  double angle_addition = (cube_direction == 'R') ? 0 : 0;

  read_gyro_data();
  // translate 'R' → +1, 'L' → -1
  cube_last = (cube_direction == 'R') ? 1 : -1;

  inner_guard_begin();
  double start_angle = gz;
  move_until_angle(robot_speed, start_angle - cube_last * (AVOIDANCE_ANGLE + angle_addition));
  move_cm_gyro(CUBE_CLEARANCE_CM, robot_speed + 5, start_angle - cube_last * (AVOIDANCE_ANGLE + angle_addition));

  last_cube_time = millis();
  currentState = AFTER_CUBE;
  flush_messages();
}

// -----------------------------------------------------------
//                           Functions
// -----------------------------------------------------------
void custom_delay(long long delay_time) {
  long long start_time = millis();
  while (millis() - start_time < delay_time) {
    read_gyro_data();
    flush_messages();
  }
}

double map_double(double x, double in_min, double in_max, double out_min, double out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void blink_led(int led_pin, int time) {
  digitalWrite(led_pin, HIGH);
  custom_delay(time);
  digitalWrite(led_pin, LOW);
  custom_delay(time);
  digitalWrite(led_pin, LOW);
  custom_delay(time);
  digitalWrite(led_pin, LOW);
  custom_delay(time);
  digitalWrite(led_pin, LOW);
  custom_delay(time);
}

void execute_command(String cmd) {
  cmd.trim();
  cmd.toUpperCase();

  //––– 1) Special “S…” steering override for RUN_MODE=1 –––––––––––––––
  if (cmd.startsWith("S") && RUN_MODE == 1) {
    cornerViewActive = false; // camera immediately takes over viewing corner
    desiredSteering = cmd.substring(1).toFloat();
    inner_guard_active = false;
    currentState = FOLLOW_CUBE;

    float val = desiredSteering;
    follow_cube_angle = val;
    last_follow_cube = millis();

    if (debug) {
      Serial.print("FOLLOW_CUBE angle → ");
      Serial.print(follow_cube_angle);
      Serial.print("      Steer-override → ");
      Serial.println(desiredSteering);
    }
    return;
  }

  //––– 2) Map color words to single-char code, set turn_direction on first BLUE/ORANGE –––
  char c = cmd.charAt(0);
  if (cmd.indexOf("RED") != -1) {
    c = 'R';
  } else if (cmd.indexOf("GREEN") != -1) {
    c = 'G';
  }

  //––– 3) BLACK-line detection → 90° turn in PID––––––––––––––
  if (cmd == "TCS_MARKER" && tcs_is_expected_marker_detected()) {
    if (millis() - lastTurnTime > delayTurns) {
      turn_count++;
      if (debug) Serial.println("Received 'BLACK' command. Turning 90°...");
      if (turn_count == 13 && RUN_MODE == 1) {
        move(0);
        steeringServo.write(STEERING_CENTER);
        custom_delay(100);
        currentState = PARK;
        current_angle_gyro = turn_direction * 1080.0;
        parking_advance_15cm(current_angle_gyro);

        kp = 0.087;
        kd = 0.130;

        if (turn_direction == -1) {
          parking_turn_precise(current_angle_gyro + 90);
          current_angle_gyro = current_angle_gyro + 90;
          move_to_front_distance(310.0f, PARK_ALIGN_BAND_MM, PARK_APPROACH_PWM, current_angle_gyro, false);
          move_until_angle_no_flush(PARK_MANEUVER_TURN_PWM, (current_angle_gyro) + 91.5);

          current_angle_gyro = current_angle_gyro + 91.5;
          move_cm_gyro(5, 65, current_angle_gyro);
          move_straight_until_distance('L', 40, 175, false, false);
          move_cm_gyro(10, 40, current_angle_gyro);
          move_straight_until_distance('L', 30, 175, false, true);
          move_cm_gyro(7, 29, current_angle_gyro);

          move_until_angle_max_no_flush(-PARK_MANEUVER_REVERSE_PWM, (current_angle_gyro) + 75);
          move_until_angle_max_no_flush(-PARK_MANEUVER_FINAL_PWM, (current_angle_gyro) + 4);
          move_until_angle_max_no_flush(PARK_MANEUVER_FINAL_PWM, (current_angle_gyro));
        } else {
          parking_turn_precise(current_angle_gyro - 90);
          current_angle_gyro = current_angle_gyro - 90;
          move_to_front_distance(310.0f, PARK_ALIGN_BAND_MM, PARK_APPROACH_PWM, current_angle_gyro, false);
          move_cm_gyro(1, 35, current_angle_gyro);
          move_until_angle_no_flush(PARK_MANEUVER_TURN_PWM, (current_angle_gyro)-91);

          current_angle_gyro = current_angle_gyro - 91;
          move_cm_gyro(5, 70, current_angle_gyro);
          move_straight_until_distance('R', 40, 175, false, false);
          move_cm_gyro(10, 40, current_angle_gyro);
          move_straight_until_distance('R', 30, 175, false, true);
          move_cm_gyro(7.5, 29, current_angle_gyro);

          move_until_angle_max_no_flush(-PARK_MANEUVER_REVERSE_PWM, (current_angle_gyro)-75);
          move_until_angle_max_no_flush(-PARK_MANEUVER_FINAL_PWM, (current_angle_gyro)-4);
          move_until_angle_max_no_flush(PARK_MANEUVER_FINAL_PWM, (current_angle_gyro));
        }

        move_straight_on_gyro_no_flush(robot_speed, 80);
        steeringServo.write(STEERING_CENTER);
        move(0);
        telemetry_finished();
        currentState = STOP;
        move(0);
        delay(1200000);
      } else {
        const double oldHeading = current_angle_gyro;
        const double nextHeading = oldHeading + turn_direction * 90.0;
        // A live camera follow/avoid state retains priority over the corner approach.
        // Expired camera follow must not bypass the front-distance approach.
        if (currentState == FOLLOW_CUBE && millis() - last_follow_cube > FOLLOW_CUBE_DEAD_TIME)
          currentState = PID;
        if (currentState == AFTER_CUBE) {
          begin_corner_view(oldHeading, nextHeading);
        } else if (currentState != FOLLOW_CUBE) {
          // Keep the old heading until the front distance reaches 650 mm.
          cornerPending = true;
          cornerPendingHeading = nextHeading;
          if (currentState == PID) service_pending_corner();
        } else {
          current_angle_gyro = nextHeading;
        }

      }

      //move_until_angle_max(robot_speed, current_angle_gyro - 10);
      //move_straight_on_gyro(-robot_speed, 1100);

      delayTurns = (RUN_MODE == 0) ? 1000 : 1500;  // 700 - Open ; 1500 - Cubes
      lastTurnTime = millis();
      lastLineDetectedTime = 0;
    }
  }


  //––– 4) Cube-avoidance: see a cube up close (R/G) –––––––––––––––––––––
  if ((c == 'R' || c == 'G')) {
    cornerViewActive = false;
    // R means avoid left, G avoid right
    cube_avoid_direction = (c == 'R' ? 'L' : 'R');
    currentState = AVOID_CUBE;
    last_cube_time = millis();
    if (debug) {
      Serial.print("AVOID_CUBE dir → ");
      Serial.println(cube_avoid_direction);
    }
    return;
  }

  //––– 5) All other incoming commands (P, O, L, etc.)—stay in your current state or ignore –––
  if (debugcam) {
    Serial.print("Ignored cmd → ");
    Serial.println(cmd);
  }
}