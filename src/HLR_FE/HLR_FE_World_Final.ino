#include <Wire.h>
#define HLR_ENABLE_WIFI_TELEMETRY 0
#if HLR_ENABLE_WIFI_TELEMETRY
#include <WiFi.h>
#include <WebServer.h>
#endif
#include <math.h>
#include <ESP32Encoder.h>
#include <ESP32Servo.h>
#include "BMI088.h"

#define RUN_MODE 1  // 0 - Open Round, 1 - Cubes Round

// ================ Pin Definitions ================
#define PWMA D7
#define DIRA D8

#define DIGITAL_DIST_SENSOR D9
#define DIGITAL_DIST_SENSOR2 D11

#define START_BTN D10

#define P4 D0
#define P5 D1

#define DEBUG_LED1 D6
#define DEBUG_LED2 D3

#define PWM_DIST_FRONT A0
#define PWM_DIST_BACK A2
#define PWM_DIST_LEFT A3
#define PWM_DIST_RIGHT A1

// ======= Distance sensor direction enum =======
enum DistanceDir : uint8_t { FRONT_DIR,
                             LEFT_DIR,
                             RIGHT_DIR,
                             BACK_DIR };


// ================ Speed Control ================
int robot_speed = (RUN_MODE == 0) ? 240 : 67;  // 37 - Cubes ; 60-70 - Open
int exit_speed = 65;
int cube_last = 1;

const int PID_SPEED = 67; // 63
const int FOLLOW_CUBE_SPEED = 63;  // 56

bool tcsExecutingMarker = false;

// Corner approach: distance is measured BEFORE the 90-degree arc.
const float CORNER_FRONT_MM = 650.0f;       // Obstacle Round
const float OPEN_CORNER_FRONT_MM = 580.0f;  // Open Round only
const int OPEN_CORNER_APPROACH_SPEED = 55;
const int OPEN_CORNER_TURN_SPEED = 75;
const int CUBE_CLEARANCE_CM = 16;  // was 12; delay inward return
const float FOLLOW_INNER_WARN_MM = 130.0f;
const float FOLLOW_INNER_MIN_MM = 90.0f;
const float FOLLOW_INNER_MAX_HEADING = 30.0f;
const int FOLLOW_GUARD_PWM = 40;
bool cornerPending = false;
double cornerPendingHeading = 0;
// Viewing angle is relative to the NEXT straight, not the old straight.
const double CORNER_VIEW_DEG = 35.0;
const double CORNER_VIEW_RADIUS_MM = 150.0;      // tune to measured turning radius
const double CORNER_VIEW_OUTWARD_MM = 200.0;     // extra old-side travel toward outer wall
const double CORNER_VIEW_MAX_TRAVEL_MM = 550.0;  // resume ordinary PID, never stop
bool cornerViewActive = false;
double cornerViewOldHeading = 0, cornerViewHeading = 0;
double cornerViewWallMM = 650, cornerViewForwardMM = 0, cornerViewTravelMM = 0;
double cornerViewPrevYaw = 0;
uint32_t cornerViewEdges = 0;
// Interrupt capture keeps distance measurements from blocking gyro sampling.
volatile uint32_t pwmRiseUs[3] = {}, pwmWidthUs[3] = {}, pwmStampUs[3] = {};
volatile bool pwmSawRise[3] = {};

// Parking distance controller (PWM values must overcome drivetrain friction).
const float PARK_TURN_TOL_DEG = 1.0f;
const int PARK_TURN_PWM = 41;
const int PARK_APPROACH_PWM = 60;
const int PARK_ALIGN_MIN_PWM = 39;
const float PARK_ALIGN_BAND_MM = 6.0f;
const float PARK_ALIGN_FINE_MM = 35.0f;
const uint32_t PARK_ALIGN_SETTLE_MS = 50;
const int PARK_MANEUVER_TURN_PWM = 49;
const int PARK_MANEUVER_REVERSE_PWM = 45;
const int PARK_MANEUVER_FINAL_PWM = 34;

// === Encoder pins ===
#define ENCODER_A D5
#define ENCODER_B D4
volatile int32_t encoder_ticks = 0;
volatile uint32_t encoder_total_edges = 0;
int motor_command = 0;
// Guard only: original return remains unchanged until projected inward overshoot.
const float INNER_GUARD_MARGIN_MM = 15.0f;
const float INNER_GUARD_RADIUS_MM = 150.0f;
bool inner_guard_active = false;
uint32_t inner_guard_edges = 0;
double inner_guard_x = 0, inner_guard_heading = 0, inner_guard_prev_yaw = 0;
int inner_guard_side = 0;


#define PPR 12.0f  // 12 pulses per rev, single-edge
#define QUAD_EDGES (PPR * 4.0f)
#define GEAR_RATIO 1.0f
#define WHEEL_DIAM 29.0f  // mm
#define MM_PER_TICK 0.858f

// ================ Motors and PID ================3
double current_angle_gyro = 0.0;  // steering asymmetry
double kp = (RUN_MODE == 0) ? 0.034 : 0.044;
double ki = 0;
double kd = (RUN_MODE == 0) ? 0.092 : 0.082;

double kp_park = 0.064;
double kd_park = 0.082;

double pid_error = 0, pid_last_error = 0;

// Integration & drift
double gyro_last_read_time = 0;
double drifts_z = 0;  // drift in °/s
double gz = 0;        // integrated angle in degrees


#define PWM_MOTOR_CHANNEL 5
#define PWM_MOTOR_FREQ 1000
#define PWM_MOTOR_RESOLUTION 8



#define STEERING_SERVO D2
Servo steeringServo;
#define STEERING_LEFT 40
#define STEERING_CENTER 85
#define STEERING_RIGHT 130

#define STEERING_LEFT_PARK 35
#define STEERING_RIGHT_PARK 135

#define CORRECTION_ANGLE 35

#define FOLLOW_CUBE_DEAD_TIME 350

// ================ UART Communication ================
#define RX_PIN D0
#define TX_PIN D1
String receivedMessage = "";
String command = "";
String current_color = "";

// ================ Turns count and direction ================
int turn_direction = 0;
int turn_count = 0;
int max_turns = 12;
unsigned long lastTurnTime = 0, lastLineDetectedTime = 0;

long last_follow_cube = 0;


// ================ Avoid Cubes Variables ================
float follow_cube_angle = 0;  // PID steering correction for cube following.

unsigned long last_cube_time = 0;  // remember when we last avoided one


// ================ Robot States ================
enum RobotState {
  PID,
  FOLLOW_CUBE,
  AVOID_CUBE,
  AFTER_CUBE,
  PARK,
  STOP
};

RobotState currentState = PID;
char cube_avoid_direction = 'R';  // 'R' for red cube avoidance, 'L' for green cube avoidance
float desiredSteering = 0.0;

// ================ Debug Mode ================
bool debug = false;
bool debuggyro = false;
bool debugcam = false;
bool firstcube = false;



// ================ TCS34725 Fast Color Sensor ================

#define TCS34725_ADDR 0x29

#define TCS_CMD 0x80
#define TCS_AUTO_INC 0x20

#define TCS_ENABLE 0x00
#define TCS_ATIME 0x01
#define TCS_CONTROL 0x0F
#define TCS_STATUS 0x13
#define TCS_CDATAL 0x14

#define TCS_PON 0x01
#define TCS_AEN 0x02

// Fastest real sample time is around 2.4 ms
#define TCS_ATIME_FAST 0xFF

// Gain:
// 0x00 = 1x
// 0x01 = 4x
// 0x02 = 16x
// 0x03 = 60x
#define TCS_GAIN_FAST 0x02

enum TCSColor : uint8_t {
  TCS_NONE,
  TCS_WHITE,
  TCS_BLUE,
  TCS_ORANGE,
  TCS_RED,
  TCS_GREEN,
  TCS_UNKNOWN
};

bool tcsReady = false;

uint16_t tcsC = 0;
uint16_t tcsR = 0;
uint16_t tcsG = 0;
uint16_t tcsB = 0;

TCSColor tcsCurrentColor = TCS_NONE;
TCSColor tcsLatchedColor = TCS_NONE;

unsigned long tcsLastReadMicros = 0;
unsigned long tcsLastMarkerMs = 0;
unsigned long tcsLastWhiteMs = 0;

bool tcsMarkerArmed = true;

// Tune these after testing
#define TCS_MARKER_LOCK_MS 10
#define TCS_REARM_WHITE_MS 2

// Minimum brightness. Increase if false detections happen.
#define TCS_MIN_CLEAR 10

void distance_capture_setup();
void telemetry_setup();
void telemetry_snapshot();
void telemetry_started();
void telemetry_finished();
void drive_follow_with_inner_guard();
void service_pending_corner();
void begin_corner_view(double oldHeading, double nextHeading);
void update_corner_view();

void setup() {

  if (RUN_MODE == 1) {
    max_turns = 13;
  } else {
    max_turns = 12;
  }

  //debug_distance_infinite(LEFT_DIR);

  steering_servo_setup();
  motor_driver_setup();
  pinMode(DIGITAL_DIST_SENSOR, INPUT);
  pinMode(DIGITAL_DIST_SENSOR2, INPUT);

  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(DEBUG_LED1, OUTPUT);
  pinMode(DEBUG_LED2, OUTPUT);

  pinMode(PWM_DIST_LEFT, INPUT);
  pinMode(PWM_DIST_RIGHT, INPUT);
  pinMode(PWM_DIST_FRONT, INPUT);
  pinMode(PWM_DIST_BACK, INPUT);

  encoder_setup();
  distance_capture_setup();

  Serial.begin(115200);
  telemetry_setup();

  Serial0.begin(19200);
  while (!Serial0)
    ;
  blink_led(DEBUG_LED1, 200);

  gyro_setup();
  blink_led(DEBUG_LED2, 200);
  tcs_setup_fast();

  digitalWrite(DEBUG_LED2, HIGH);
  pinMode(START_BTN, INPUT_PULLUP);

  while (digitalRead(START_BTN) == 1) {
    move(0);
    read_gyro_data();
    telemetry_snapshot();
    flush_messages();
  }

  /*turn_direction = 1;
  move(0);
  steeringServo.write(STEERING_CENTER);
  delay(200);

  move_straight_on_gyro_no_flush(robot_speed, 150);
  if (turn_direction == -1) {
    move_until_angle_no_flush(park_speed, (current_angle_gyro) + 90);
    current_angle_gyro = current_angle_gyro + 90;
    move_to_front_distance(275.0f, 10.0f, 45, current_angle_gyro, false);
    move_until_angle_no_flush(48, (current_angle_gyro) + 85);

    current_angle_gyro = current_angle_gyro + 88;
    move_cm_gyro(5, 37, current_angle_gyro);
    move_straight_until_distance('L', 37, 175, false, false);
    move_cm_gyro(10, 37, current_angle_gyro);
    move_straight_until_distance('L', 36, 175, false, true);
    move_cm_gyro(3, 36, current_angle_gyro);

    move_until_angle_max_no_flush(-46, (current_angle_gyro) + 75);
    move_until_angle_max_no_flush(-45, (current_angle_gyro)-2);
    //move_until_angle_max_no_flush(39, (current_angle_gyro));
  } else {
    move_until_angle_no_flush(park_speed, (current_angle_gyro)-88);
    current_angle_gyro = current_angle_gyro - 88;
    move_to_front_distance(285.0f, 10.0f, 45, current_angle_gyro, false);
    move_until_angle_no_flush(48, (current_angle_gyro)-85);

    current_angle_gyro = current_angle_gyro - 90;
    move_cm_gyro(20, 37, current_angle_gyro);
    move_straight_until_distance('R', 38, 175, false, false);
    move_cm_gyro(10, 37, current_angle_gyro);
    move_straight_until_distance('R', 36, 175, false, true);
    move_cm_gyro(3, 36, current_angle_gyro);

    move_until_angle_max_no_flush(-46, (current_angle_gyro)-75);
    move_until_angle_max_no_flush(-45, (current_angle_gyro)-2);
    //move_until_angle_max_no_flush(park_speed, (current_angle_gyro) + 5);
  }

  move_straight_on_gyro_no_flush(robot_speed, 20);
  steeringServo.write(STEERING_CENTER);
  move(0);
  delay(20000);*/

  //delay(500);

  telemetry_started();  // START button accepted
  digitalWrite(DEBUG_LED1, HIGH);
  custom_delay(500);
  gyro_zero_at_start();

  /*
   move_to_front_distance(285.0f, 10.0f, 45, current_angle_gyro, false);
   move(0);
   delay(10000);*/

  // Start from parking
  if (RUN_MODE == 1) {
    if (readDistanceMM(LEFT_DIR) > readDistanceMM(RIGHT_DIR)) {  // exit right/.
      move_until_angle_max(65, 100);                             // 100  // 90
      move_cm_gyro(9, exit_speed, 100);                         // 10  // 6

      turn_direction = 1;
      move_until_angle_max(exit_speed, 0);
      steeringServo.write(STEERING_CENTER);

      move_cm_gyro(25, -54, current_angle_gyro);
      current_angle_gyro = 0.0;
    } else {                               // exit left
      move_until_angle_max(65, -100);      // -100   // -90
      move_cm_gyro(9, exit_speed, -100);  // 10  // 5

      turn_direction = -1;

      move_until_angle_max(exit_speed, 0);
      steeringServo.write(STEERING_CENTER);

      move_cm_gyro(50, -54, current_angle_gyro);
      current_angle_gyro = -0.0;
    }
  }
}

void loop() {
  telemetry_snapshot();
  tcs_poll_everywhere();

  /*Serial.print("TCS C=");
  Serial.print(tcsC);
  Serial.print(" R=");
  Serial.print(tcsR);
  Serial.print(" G=");
  Serial.print(tcsG);
  Serial.print(" B=");
  Serial.print(tcsB);
  Serial.print(" COLOR=");
  Serial.println(tcs_color_name(tcsCurrentColor));*/

  // 1) Max‐turns timeout
  if (turn_count >= max_turns && (RUN_MODE == 1 || (!cornerPending && fabs(current_angle_gyro - gz) < 3.0))) {
    if (RUN_MODE == 1) {
      currentState = PARK;
    } else {
      move_straight_on_gyro(robot_speed, 500);
      stop_motor();
      telemetry_finished();
      currentState = STOP;
      if (debug) Serial.println("Maximum turns reached. Stopping...");
      while (true)
        ;
    }
  }

  // 2) Fresh gyro read and flush camera
  read_gyro_data();

  // 3) State‐machine drive logic
  if (currentState != AFTER_CUBE && currentState != AVOID_CUBE) inner_guard_active = false;
  if (cornerPending && currentState == PID) service_pending_corner();
  switch (currentState) {

    case PID:
      {
        update_corner_view();

        const double steeringTarget = cornerViewActive ? cornerViewHeading : current_angle_gyro;
        
        double err = steeringTarget - gz;

        pid_error = (err)*kp + (pid_error - pid_last_error) * kd;
        pid_last_error = pid_error;

        steer(pid_error);

        if (RUN_MODE == 0 && cornerPending) {
          move(OPEN_CORNER_APPROACH_SPEED);
        } else if (RUN_MODE == 0 && abs(err) > 10.0) {
          move(OPEN_CORNER_TURN_SPEED);
        } else {
          move(RUN_MODE == 1 ? PID_SPEED : robot_speed);
        }

        break;
      }

    case FOLLOW_CUBE:
      {
        if (millis() - last_follow_cube > FOLLOW_CUBE_DEAD_TIME) {
          currentState = PID;
          break;
        }
        drive_follow_with_inner_guard();
        break;
      }

    case AVOID_CUBE:
      {
        // avoidance maneuver
        pass_cube(cube_avoid_direction);
        break;
      }

    case AFTER_CUBE:
      {
        int angle_addition = (cube_last == 1) ? 0 : 0;
        double err = current_angle_gyro - gz + cube_last * (CORRECTION_ANGLE + angle_addition);
        if (abs(err) < 10) {
          if (cube_last == turn_direction) {
            move_cm(18, robot_speed, current_angle_gyro + cube_last * (CORRECTION_ANGLE + angle_addition));
          } else {
            move_cm(18, robot_speed, current_angle_gyro + cube_last * (CORRECTION_ANGLE + angle_addition));
          }
          inner_guard_active = false;
          currentState = PID;
        } else {
          pid_error = (err)*kp + (pid_error - pid_last_error) * kd;
          pid_last_error = pid_error;
          steer(pid_error);
        }
        move(robot_speed);
        //flush_messages();
        break;
      }

    case PARK:
      {
        // in functions.ino
        break;
      }

    case STOP:
      {
        move(0);
        break;
      }
  }

  // 4) Read & dispatch any new OpenMV commands
  while (Serial0.available() > 0) {
    char c = Serial0.read();
    if (c == '\n') {
      // Normalize & execute
      receivedMessage.trim();
      receivedMessage.toUpperCase();
      execute_command(receivedMessage);
      receivedMessage = "";
      flush_messages();
    } else {
      receivedMessage += c;
    }
  }

  //Serial.println(currentState);
}
// Active-high digital distance sensor: 1 = object, 0 = clear.
int read_digital_distance() {
  return (digitalRead(DIGITAL_DIST_SENSOR) == HIGH || digitalRead(DIGITAL_DIST_SENSOR2) == HIGH) ? 1 : 0;
}
