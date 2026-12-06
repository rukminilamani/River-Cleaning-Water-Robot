/*
 * ============================================================================
 *  RIVER CLEANER  -  main controller firmware (ESP32 DevKit)
 *  Adds: DS18B20 water temperature, SR04M waste detection (interrupt based),
 *        SIMULATED garbage load, control lease, TDS temperature compensation.
 *  Existing protocol (plain-text commands, JSON telemetry) is preserved.
 *
 *  Libraries (Library Manager names):
 *    - "DHT sensor library" (Adafruit)  + "Adafruit Unified Sensor"
 *    - "OneWire" (Paul Stoffregen)      - "DallasTemperature" (Miles Burton)
 *    - "ESPAsyncWebServer" + "AsyncTCP" (as already used in your project)
 * ============================================================================
 */
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <driver/gpio.h>
#include <soc/soc.h>
#include <soc/gpio_reg.h>
#include <esp_timer.h>
#include <esp_system.h>
#include "dashboard.h"
#include "types.h"

// ============================================================================
// ================= USER CONFIGURATION 1/3 : WI-FI & NETWORK =================
// ============================================================================
static const char* WIFI_SSID     = "Network";
static const char* WIFI_PASSWORD = "iloveyou";
static const uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;

// The robot ALWAYS creates its own Wi-Fi network (access point) so any phone can join it:
//   network name "RiverBot", password "riverbot123", dashboard at http://192.168.4.1
// USE_HOTSPOT_STA = 1 : the ESP32 ALSO joins your phone hotspot (Realme) at the same time.
// USE_HOTSPOT_STA = 0 : access point only (most reliable for the demo; no hotspot needed).
#define USE_HOTSPOT_STA     0   // 0 = robot Wi-Fi only (STABLE: fixed channel, camera never loses it). 1 makes the AP hop channels and rescan, which drops the camera
static const char*   AP_SSID     = "RiverBot";
static const char*   AP_PASSWORD = "riverbot123";      // must be 8+ characters
static const uint8_t AP_CHANNEL  = 6;                  // used when not joined to the hotspot; while joined, the AP follows the hotspot channel

#define ENABLE_MDNS         1
static const char* MDNS_HOSTNAME    = "riverbot";

// ESP32-CAM is a SEPARATE device. The camera IP is typed in the dashboard (Live camera card -> Connect),
// so nothing about its address is stored here. Only the stream port is configured.
static const uint16_t CAMERA_STREAM_PORT = 81;           // stream at http://<ip>:81/stream

// ============================================================================
// ================= PIN CONFIGURATION (examples - confirm on your board) =====
// ============================================================================
// Propulsion L298N
#define LEFT_MOTOR_IN1        16
#define LEFT_MOTOR_IN2        17
#define LEFT_MOTOR_EN         18
#define RIGHT_MOTOR_IN1       19
#define RIGHT_MOTOR_IN2       21
#define RIGHT_MOTOR_EN        22
// Conveyor L298N
#define CONVEYOR_MOTOR1_IN1   23
#define CONVEYOR_MOTOR1_IN2   25
#define CONVEYOR_MOTOR1_EN    26
#define CONVEYOR_MOTOR2_IN1   27
#define CONVEYOR_MOTOR2_IN2   32
#define CONVEYOR_MOTOR2_EN    33
// Sensors (existing)
#define TEMP_SENSOR_PIN        4     // DHT22 data
#define TDS_SENSOR_PIN        34     // ADC1, input-only: OK with Wi-Fi
// Sensors (NEW) - all free pins, none are flash/strapping pins
#define DS18B20_PIN           13     // OneWire data, 4.7k pull-up to 3.3V  (was 5 = strapping pin)
#define US_TRIG_PIN           14     // SR04M TRIG  (was 22 = SAME pin as RIGHT_MOTOR_EN -> conflict!)
#define US_ECHO_PIN           35     // SR04M ECHO via 1k/2k divider (input-only GPIO, no internal pull-up). Must be 32..39 (ISR reads GPIO_IN1_REG)

// ============================================================================
// ================= USER CONFIGURATION 2/3 : BEHAVIOUR =======================
// ============================================================================
#define DEBUG_MODE            1

static const uint32_t PWM_FREQ_HZ          = 500;
static const uint8_t  PWM_RESOLUTION_BITS  = 10;     // 0..1023

static const bool LEFT_MOTOR_REVERSED      = false;
static const bool RIGHT_MOTOR_REVERSED     = false;
static const bool CONVEYOR1_REVERSED       = false;
static const bool CONVEYOR2_REVERSED       = false;

static const float    PROPULSION_RAMP_PCT_PER_SEC = 250.0f;
static const float    CONVEYOR_RAMP_PCT_PER_SEC   = 150.0f;
static const uint32_t RAMP_INTERVAL_MS            = 20;

// ---- Motor speed setting ----
// Left/right balance: if the boat drifts to one side going straight, lower the stronger side (0.50 .. 1.00).
static const float    LEFT_MOTOR_SCALE     = 1.00f;
static const float    RIGHT_MOTOR_SCALE    = 1.00f;
// Lowest speed the slider / SET_SPEED:n may request. Your motors only hum below ~30%, so keep this at 30 or more.
static const uint8_t  SPEED_MIN_PERCENT    = 30;

static const uint8_t  TURN_SPEED_PERCENT   = 50;     // spec: turns target 50%
static const bool     TURN_PIVOT_IN_PLACE  = true;

// ---- Safety ----
static const uint32_t COMMAND_TIMEOUT        = 1000;   // no heartbeat from the controller for this long -> stop
static const bool     CONVEYOR_STOP_ON_TIMEOUT = true; // conveyor ALSO stops on link loss (after reboot everything is OFF)
static const uint32_t CONTROL_LEASE_MS       = 15000;  // idle controller (robot stopped, conveyor off) releases control after this

static const uint32_t SENSOR_BROADCAST_MS  = 2000;
static const uint32_t RAMP_BROADCAST_MS    = 100;

// ============================================================================
// ================= SENSOR CALIBRATION =======================================
// ============================================================================
// ---- DHT22 (ambient air) ----
// !! Set this to match YOUR sensor: DHT11 (blue, +-2 C, whole numbers) or DHT22 / AM2302 (white, 0.1 resolution).
// Wrong type = wrong or missing readings.
#define DHT_TYPE DHT11
static const uint32_t DHT_READ_INTERVAL_MS = 2000;
static const uint8_t DHT_FAILS_BEFORE_FAULT = 3;

// ---- DS18B20 (WATER temperature, waterproof probe) ----
static const uint8_t  DS18B20_RESOLUTION_BITS = 12;  // 9,10,11,12 -> 94/188/375/750 ms conversion
static const uint32_t DS18B20_INTERVAL_MS     = 2000;
static const uint8_t  DS18B20_FAILS_BEFORE_FAULT = 3;

// ---- TDS ----
static const float    TDS_K_FACTOR          = 1.00f;   // calibrate against a known TDS solution
static const float    TDS_VOLTAGE_OFFSET_MV = 0.0f;
static const float    TDS_WATER_TEMP_C      = 25.0f;   // fallback when DS18B20 is unavailable
static const bool     TDS_USE_DS18B20_TEMP  = true;    // compensate with the real water temperature
static const float    TDS_TEMP_COEFF        = 0.02f;
static const uint8_t  TDS_SAMPLE_COUNT      = 30;      // max 64
static const uint32_t TDS_SAMPLE_INTERVAL_MS = 40;
static const float    TDS_MAX_VALID_MV      = 3100.0f;
static const uint16_t TDS_LOW_MAX_PPM       = 300;
static const uint16_t TDS_MEDIUM_MAX_PPM    = 600;
static const uint16_t TDS_BAR_FULL_SCALE_PPM = 1000;

// ---- SR04M ultrasonic waste detection ----
// The sensor only measures DISTANCE. "Waste" = something echoing inside the zone below.
// Aim it so it normally sees a reference surface (water / belt) BEYOND the zone.
static const uint32_t US_INTERVAL_MS      = 100;     // one measurement every 100 ms (>= 60 ms)
static const uint32_t US_ECHO_TIMEOUT_MS  = 40;      // ~6.8 m round trip
static const float    US_MIN_VALID_CM     = 20.0f;   // SR04M blind zone (check your datasheet: 20-25 cm)
static const float    US_MAX_VALID_CM     = 600.0f;
static const float    US_ZONE_MIN_CM      = 20.0f;   // detection zone start
static const float    US_ZONE_MAX_CM      = 60.0f;   // detection zone end  (CALIBRATE to your mounting)
static const float    US_HYSTERESIS_CM    = 5.0f;    // leave zone only beyond MAX + this
static const uint8_t  US_ENTER_CONFIRM    = 2;       // consecutive in-zone readings to declare DETECTED
static const uint8_t  US_LEAVE_CONFIRM    = 3;       // consecutive out-of-zone readings to declare CLEAR
static const uint8_t  US_FAULT_AFTER      = 10;      // consecutive invalid/no echoes -> SENSOR UNAVAILABLE
#define               US_MEDIAN_N           5        // median filter window
static const uint32_t US_BROADCAST_MS     = 400;

// ---- SIMULATED garbage load (NOT a measurement - there is no weight sensor) ----
static const float    LOAD_RATE_KG_PER_MIN_AT_100 = 0.50f; // simulated accumulation at 100% conveyor speed
static const float    LOAD_CAPACITY_KG            = 5.0f;  // simulated bin capacity
static const char*    LOAD_SOURCE                 = "sim"; // later: "hx711" when a load cell is fitted

// ============================================================================
// ================= USER CONFIGURATION 3/3 : SPEED STEPS =====================
// ============================================================================
// Propulsion: first press of Forward/Backward = 50%, second press = 100%. (Your motors stall and only hum at 25%.)
static const uint8_t SPEED_STEP_PERCENT    = 50;
static const uint8_t CONVEYOR_STEP_PERCENT = 25;   // conveyor + / - buttons (the 25/50/75/100 level buttons always work)
static const uint8_t SPEED_MAX_PERCENT  = 100;

#if DEBUG_MODE
  #define LOG(...) Serial.printf(__VA_ARGS__)
#else
  #define LOG(...) do {} while (0)
#endif

// ============================================================================
// ================= PWM ABSTRACTION ==========================================
// ============================================================================
static const uint32_t PWM_MAX_DUTY = (1UL << PWM_RESOLUTION_BITS) - 1;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  #define PWM_ATTACH(pin, ch) ledcAttach((pin), PWM_FREQ_HZ, PWM_RESOLUTION_BITS)
  #define PWM_WRITE(pin, ch, duty) ledcWrite((pin), (duty))
#else
  #define PWM_ATTACH(pin, ch) do { ledcSetup((ch), PWM_FREQ_HZ, PWM_RESOLUTION_BITS); ledcAttachPin((pin), (ch)); } while (0)
  #define PWM_WRITE(pin, ch, duty) ledcWrite((ch), (duty))
#endif

// ============================================================================
// ================= MOTOR CONTROL ============================================
// ============================================================================
class MotorChannel {
public:
  MotorChannel(const char* label, uint8_t in1, uint8_t in2, uint8_t en, uint8_t pwmChannel, bool reversed)
    : label_(label), in1_(in1), in2_(in2), en_(en), ch_(pwmChannel), reversed_(reversed) {}

  void begin() {
    pinMode(in1_, OUTPUT); pinMode(in2_, OUTPUT);
    digitalWrite(in1_, LOW); digitalWrite(in2_, LOW);
    PWM_ATTACH(en_, ch_);
    PWM_WRITE(en_, ch_, 0);
  }

  void setTarget(float percent) { target_ = constrain(percent, -100.0f, 100.0f); }
  void stopNow() { target_ = 0; current_ = 0; apply(); }   // cancels any ramp, PWM = 0 immediately
  void forceOutput(float percent) { target_ = current_ = constrain(percent, -100.0f, 100.0f); apply(); }   // bench test only (no ramp)

  bool update(uint32_t dtMs, float ratePctPerSec) {
    if (current_ == target_) return false;
    float maxStep = ratePctPerSec * dtMs / 1000.0f;
    float diff = target_ - current_;
    if (fabsf(diff) <= maxStep) current_ = target_;
    else current_ += (diff > 0 ? maxStep : -maxStep);
    apply();
    return current_ != target_;
  }

  float current() const { return current_; }
  float target()  const { return target_; }
  bool  ramping() const { return current_ != target_; }
  const char* label() const { return label_; }

private:
  void apply() {
    uint32_t duty = (uint32_t)lroundf(fabsf(current_) * PWM_MAX_DUTY / 100.0f);
    if (duty == 0) {
      digitalWrite(in1_, LOW); digitalWrite(in2_, LOW);
      PWM_WRITE(en_, ch_, 0);
      return;
    }
    bool forward = (current_ > 0) != reversed_;
    digitalWrite(in1_, forward ? HIGH : LOW);
    digitalWrite(in2_, forward ? LOW : HIGH);
    PWM_WRITE(en_, ch_, duty);
  }

  const char* label_;
  uint8_t in1_, in2_, en_, ch_;
  bool reversed_;
  float target_ = 0, current_ = 0;
};

static MotorChannel leftMotor ("LEFT",  LEFT_MOTOR_IN1,  LEFT_MOTOR_IN2,  LEFT_MOTOR_EN,  0, LEFT_MOTOR_REVERSED);
static MotorChannel rightMotor("RIGHT", RIGHT_MOTOR_IN1, RIGHT_MOTOR_IN2, RIGHT_MOTOR_EN, 1, RIGHT_MOTOR_REVERSED);
static MotorChannel conv1Motor("CONV1", CONVEYOR_MOTOR1_IN1, CONVEYOR_MOTOR1_IN2, CONVEYOR_MOTOR1_EN, 2, CONVEYOR1_REVERSED);
static MotorChannel conv2Motor("CONV2", CONVEYOR_MOTOR2_IN1, CONVEYOR_MOTOR2_IN2, CONVEYOR_MOTOR2_EN, 3, CONVEYOR2_REVERSED);

static void setMotorSpeed(MotorChannel& motor, float signedPercent) { motor.setTarget(signedPercent); }

// ============================================================================
// ================= ROBOT STATE ==============================================
// ============================================================================
static const char* modeName(RobotMode m) {
  switch (m) {
    case RobotMode::FORWARD:  return "FORWARD";
    case RobotMode::BACKWARD: return "BACKWARD";
    case RobotMode::LEFT:     return "LEFT";
    case RobotMode::RIGHT:    return "RIGHT";
    default:                  return "STOPPED";
  }
}

struct RobotState {
  RobotMode mode = RobotMode::STOPPED;
  uint8_t   propSpeed = 0;
  uint8_t   setSpeed = 0;        // speed chosen with SET_SPEED / the slider; 0 = not chosen (use 50% -> 100% steps)
  bool      conveyorOn = false;
  uint8_t   conveyorSpeed = 50;
  bool      linkLost = false;
};
static RobotState state;
static bool stateDirty = true;

static void applyDrive(RobotMode mode, uint8_t speed) {
  float l = 0, r = 0;
  switch (mode) {
    case RobotMode::FORWARD:  l =  speed; r =  speed; break;
    case RobotMode::BACKWARD: l = -speed; r = -speed; break;
    case RobotMode::LEFT:     l = TURN_PIVOT_IN_PLACE ? -speed : 0; r =  speed; break;
    case RobotMode::RIGHT:    l =  speed; r = TURN_PIVOT_IN_PLACE ? -speed : 0; break;
    default: break;
  }
  setMotorSpeed(leftMotor, constrain(l * LEFT_MOTOR_SCALE, -100.0f, 100.0f));
  setMotorSpeed(rightMotor, constrain(r * RIGHT_MOTOR_SCALE, -100.0f, 100.0f));
  state.mode = mode; state.propSpeed = speed; stateDirty = true;
  LOG("[ROBOT] %s %u%%\n", modeName(mode), speed);
}

static uint8_t nextStep(RobotMode current, RobotMode wanted, uint8_t currentSpeed) {
  if (current != wanted) return state.setSpeed ? state.setSpeed : SPEED_STEP_PERCENT;   // start at the chosen speed
  uint16_t next = currentSpeed + SPEED_STEP_PERCENT;
  return (uint8_t)min<uint16_t>(next, SPEED_MAX_PERCENT);
}

static void moveForward()  { applyDrive(RobotMode::FORWARD,  nextStep(state.mode, RobotMode::FORWARD,  state.propSpeed)); }
static void moveBackward() { applyDrive(RobotMode::BACKWARD, nextStep(state.mode, RobotMode::BACKWARD, state.propSpeed)); }
static void turnLeft()     { applyDrive(RobotMode::LEFT,  TURN_SPEED_PERCENT); }
static void turnRight()    { applyDrive(RobotMode::RIGHT, TURN_SPEED_PERCENT); }

static void stopRobot() {   // electrical stop is immediate; the boat will still coast on the water
  leftMotor.stopNow(); rightMotor.stopNow();
  state.mode = RobotMode::STOPPED; state.propSpeed = 0; stateDirty = true;
  LOG("[ROBOT] STOPPED\n");
}

static void conveyorApply() {
  float s = state.conveyorOn ? (float)state.conveyorSpeed : 0.0f;
  setMotorSpeed(conv1Motor, s); setMotorSpeed(conv2Motor, s);
  stateDirty = true;
}
static void conveyorSetOn(bool on) { state.conveyorOn = on; conveyorApply(); LOG("[CONVEYOR] %s\n", on ? "ON" : "OFF"); }
static void conveyorSetSpeed(uint8_t percent) { state.conveyorSpeed = percent; conveyorApply(); LOG("[CONVEYOR] SPEED %u%%\n", percent); }
static void conveyorStopNow() { state.conveyorOn = false; conv1Motor.stopNow(); conv2Motor.stopNow(); stateDirty = true; LOG("[CONVEYOR] OFF\n"); }

static bool anyMotorRamping() { return leftMotor.ramping() || rightMotor.ramping() || conv1Motor.ramping() || conv2Motor.ramping(); }

static void updateMotors(uint32_t now) {   // updateMotorRamp()
  static uint32_t last = 0;
  uint32_t dt = now - last;
  if (dt < RAMP_INTERVAL_MS) return;
  last = now;
  leftMotor.update(dt, PROPULSION_RAMP_PCT_PER_SEC); rightMotor.update(dt, PROPULSION_RAMP_PCT_PER_SEC);
  conv1Motor.update(dt, CONVEYOR_RAMP_PCT_PER_SEC); conv2Motor.update(dt, CONVEYOR_RAMP_PCT_PER_SEC);
}

// ============================================================================
// ================= SIMULATED GARBAGE LOAD ===================================
// ============================================================================
// NOT a measurement. Accumulates ONLY while the conveyor is physically turning
// (uses the ramped motor output), freezes when it stops, is cleared by LOAD_RESET
// and is lost on reboot (RAM only). Independent of every real sensor.
static float loadEstKg = 0.0f;
static bool  loadDirty = true;

static void updateLoadSim(uint32_t now) {
  static uint32_t last = 0;
  uint32_t dt = now - last;
  if (dt < 200) return;
  last = now;
  float act = (fabsf(conv1Motor.current()) + fabsf(conv2Motor.current())) / 2.0f;   // 0..100 %
  if (act > 0.5f && loadEstKg < LOAD_CAPACITY_KG) {
    loadEstKg = fminf(LOAD_CAPACITY_KG, loadEstKg + LOAD_RATE_KG_PER_MIN_AT_100 * (act / 100.0f) * dt / 60000.0f);
    loadDirty = true;
  }
}

// ============================================================================
// ================= COMMAND PROTOCOL =========================================
// ============================================================================
static bool isValidSpeedStep(int v) { return v >= 25 && v <= 100 && (v % 5) == 0; }   // 25..100 in steps of 5

static bool parseCommand(const char* text, Command& cmd) {
  char buf[40]; size_t n = strlen(text);
  while (n > 0 && (text[n - 1] == '\r' || text[n - 1] == '\n' || text[n - 1] == ' ')) n--;
  if (n == 0 || n >= sizeof(buf)) return false;
  memcpy(buf, text, n); buf[n] = 0;

  int value = -1;
  char* colon = strchr(buf, ':');
  if (colon) {
    *colon = 0; const char* v = colon + 1;
    if (*v == 0 || strlen(v) > 3) return false;
    for (const char* p = v; *p; p++) if (*p < '0' || *p > '9') return false;
    value = atoi(v);
    if (!isValidSpeedStep(value)) return false;
    if (strcmp(buf, "SET_SPEED") == 0) { if (value < SPEED_MIN_PERCENT) return false; cmd.type = CmdType::SET_SPEED; }
    else if (strcmp(buf, "CONVEYOR_SPEED") == 0) cmd.type = CmdType::CONVEYOR_SPEED;
    else return false;
  } else {
    if      (strcmp(buf, "MOVE_FORWARD") == 0)  cmd.type = CmdType::MOVE_FORWARD;
    else if (strcmp(buf, "MOVE_BACKWARD") == 0) cmd.type = CmdType::MOVE_BACKWARD;
    else if (strcmp(buf, "TURN_LEFT") == 0)     cmd.type = CmdType::TURN_LEFT;
    else if (strcmp(buf, "TURN_RIGHT") == 0)    cmd.type = CmdType::TURN_RIGHT;
    else if (strcmp(buf, "STOP") == 0)          cmd.type = CmdType::STOP;
    else if (strcmp(buf, "CONVEYOR_ON") == 0)   cmd.type = CmdType::CONVEYOR_ON;
    else if (strcmp(buf, "CONVEYOR_OFF") == 0)  cmd.type = CmdType::CONVEYOR_OFF;
    else if (strcmp(buf, "CONVEYOR_UP") == 0)   cmd.type = CmdType::CONVEYOR_UP;
    else if (strcmp(buf, "CONVEYOR_DOWN") == 0) cmd.type = CmdType::CONVEYOR_DOWN;
    else if (strcmp(buf, "LOAD_RESET") == 0)    cmd.type = CmdType::LOAD_RESET;
    else return false;
  }
  cmd.value = (int16_t)value; return true;
}

static QueueHandle_t commandQueue = nullptr;

static void enqueueCommand(const Command& c) {
  bool urgent = (c.type == CmdType::STOP || c.type == CmdType::LINK_LOST);
  if (urgent) { xQueueReset(commandQueue); xQueueSendToFront(commandQueue, &c, 0); }
  else if (xQueueSend(commandQueue, &c, 0) != pdTRUE) LOG("[CMD] queue full\n");
}

// ============================================================================
// ================= SAFETY / WATCHDOG / CONTROL LEASE ========================
// ============================================================================
// One client at a time holds control (controllerId). Anyone may send STOP.
// Other clients are observers: their commands are rejected until the lease is free.
static volatile uint32_t controllerId = 0;
static volatile uint32_t lastHeartbeatMs = 0;
static volatile uint32_t lastCommandMs = 0;

static void triggerLinkLost(const char* reason) {
  bool wasActive = state.mode != RobotMode::STOPPED || (CONVEYOR_STOP_ON_TIMEOUT && state.conveyorOn);
  stopRobot();
  if (CONVEYOR_STOP_ON_TIMEOUT) conveyorStopNow();
  state.linkLost = wasActive; controllerId = 0; stateDirty = true;
  LOG("[SAFETY] %s -> motors stopped\n", reason);
}

static void safetyWatchdog(uint32_t now) {
  if (controllerId == 0) return;
  int32_t age = (int32_t)(now - lastHeartbeatMs);
  if (age > (int32_t)COMMAND_TIMEOUT) { triggerLinkLost("heartbeat timeout"); return; }
  // Release an idle lease - but never while something is moving (watchdog must keep watching).
  if (state.mode == RobotMode::STOPPED && !state.conveyorOn && (int32_t)(now - lastCommandMs) > (int32_t)CONTROL_LEASE_MS) {
    controllerId = 0; stateDirty = true; LOG("[LEASE] released (idle)\n");
  }
}

static void sendError(AsyncWebSocketClient* client, const char* msg);
static void sendErrorToId(uint32_t id, const char* msg);

static void executeCommand(const Command& c) {
  if (c.type == CmdType::STOP) { stopRobot(); state.linkLost = false; return; }   // always accepted, from anyone
  if (c.type == CmdType::LINK_LOST) { if (c.clientId == controllerId) triggerLinkLost("controller disconnected"); return; }

  if (controllerId != 0 && controllerId != c.clientId) { sendErrorToId(c.clientId, "Another device is in control"); return; }
  controllerId = c.clientId; lastHeartbeatMs = millis(); lastCommandMs = lastHeartbeatMs; state.linkLost = false;

  switch (c.type) {
    case CmdType::MOVE_FORWARD:  moveForward();  break;
    case CmdType::MOVE_BACKWARD: moveBackward(); break;
    case CmdType::TURN_LEFT:     turnLeft();     break;
    case CmdType::TURN_RIGHT:    turnRight();    break;
    case CmdType::SET_SPEED:
      state.setSpeed = (uint8_t)c.value; stateDirty = true;                      // remembered for the next Forward/Backward
      if (state.mode == RobotMode::FORWARD || state.mode == RobotMode::BACKWARD) applyDrive(state.mode, state.setSpeed);   // and applied now if moving
      LOG("[ROBOT] speed set to %u%%\n", state.setSpeed);
      break;
    case CmdType::CONVEYOR_ON:    conveyorSetOn(true);  break;
    case CmdType::CONVEYOR_OFF:   conveyorSetOn(false); break;
    case CmdType::CONVEYOR_SPEED: conveyorSetSpeed((uint8_t)c.value); break;
    case CmdType::CONVEYOR_UP:    conveyorSetSpeed((uint8_t)min<int>(state.conveyorSpeed + CONVEYOR_STEP_PERCENT, SPEED_MAX_PERCENT)); break;
    case CmdType::CONVEYOR_DOWN:  conveyorSetSpeed((uint8_t)max<int>(state.conveyorSpeed - CONVEYOR_STEP_PERCENT, CONVEYOR_STEP_PERCENT)); break;
    case CmdType::LOAD_RESET:     loadEstKg = 0.0f; loadDirty = true; LOG("[LOAD] simulated bin emptied\n"); break;
    default: break;
  }
}
static void processCommandQueue() { Command c; while (xQueueReceive(commandQueue, &c, 0) == pdTRUE) executeCommand(c); }

// ============================================================================
// ================= SENSORS ==================================================
// ============================================================================
struct SensorData {
  float tempC = NAN, humidity = NAN, waterTempC = NAN, tdsPpm = NAN, tdsMilliVolt = NAN;
  bool dhtOk = false, wtOk = false, tdsOk = false, tdsCompensated = false;
};
static SensorData sensors;
static DHT dht(TEMP_SENSOR_PIN, DHT_TYPE);
static OneWire oneWire(DS18B20_PIN);
static DallasTemperature ds18(&oneWire);

static uint16_t ds18ConversionMs() {
  switch (DS18B20_RESOLUTION_BITS) { case 9: return 100; case 10: return 195; case 11: return 385; default: return 760; }
}

static void ds18Init() {
  ds18.begin();
  ds18.setResolution(DS18B20_RESOLUTION_BITS);
  ds18.setWaitForConversion(false);          // requestTemperatures() returns immediately
}

static void sensorsBegin() {
  dht.begin(); ds18Init();
  analogReadResolution(12); analogSetPinAttenuation(TDS_SENSOR_PIN, ADC_11db); pinMode(TDS_SENSOR_PIN, INPUT);
}

static void readDht(uint32_t now) {
  static uint32_t last = 0; static uint8_t fails = 0;
  if (now - last < DHT_READ_INTERVAL_MS) return;
  last = now;
  float h = dht.readHumidity(), t = dht.readTemperature();   // blocks ~5 ms, once per interval
  if (isnan(h) || isnan(t)) {
    if (++fails >= DHT_FAILS_BEFORE_FAULT) { sensors.dhtOk = false; sensors.tempC = NAN; sensors.humidity = NAN; }
    return;
  }
  fails = 0; sensors.dhtOk = true; sensors.tempC = t; sensors.humidity = h;
}

// Non-blocking DS18B20: request -> wait (other code keeps running) -> read.
static void readDs18(uint32_t now) {
  static uint32_t lastCycle = 0, tReq = 0, lastRecover = 0; static bool converting = false; static uint8_t fails = 0;
  if (!converting) {
    if (now - lastCycle < DS18B20_INTERVAL_MS) return;
    lastCycle = now;
    if (fails >= DS18B20_FAILS_BEFORE_FAULT && now - lastRecover > 10000) { lastRecover = now; ds18Init(); }  // hot-plug recovery
    ds18.requestTemperatures(); tReq = now; converting = true; return;
  }
  if (now - tReq < ds18ConversionMs()) return;
  converting = false;
  float t = ds18.getTempCByIndex(0);
  bool bad = (t == DEVICE_DISCONNECTED_C) || isnan(t) || t < -55.0f || t > 125.0f || t == 85.0f;  // 85.0 = power-on default
  if (bad) {
    if (fails < 255) fails++;
    if (fails >= DS18B20_FAILS_BEFORE_FAULT) { sensors.wtOk = false; sensors.waterTempC = NAN; }
    return;
  }
  fails = 0; sensors.wtOk = true; sensors.waterTempC = t;
}

static void readTds(uint32_t now) {
  static uint32_t last = 0; static uint16_t buf[64]; static uint8_t idx = 0;
  if (now - last < TDS_SAMPLE_INTERVAL_MS) return;
  last = now; buf[idx++] = (uint16_t)analogReadMilliVolts(TDS_SENSOR_PIN);
  if (idx < TDS_SAMPLE_COUNT) return;
  idx = 0;
  uint16_t sorted[64]; memcpy(sorted, buf, TDS_SAMPLE_COUNT * sizeof(uint16_t));
  for (uint8_t i = 1; i < TDS_SAMPLE_COUNT; i++) {
    uint16_t key = sorted[i]; int8_t j = i - 1;
    while (j >= 0 && sorted[j] > key) { sorted[j + 1] = sorted[j]; j--; }
    sorted[j + 1] = key;
  }
  float mv = sorted[TDS_SAMPLE_COUNT / 2]; sensors.tdsMilliVolt = mv;
  if (mv > TDS_MAX_VALID_MV) { sensors.tdsOk = false; sensors.tdsPpm = NAN; return; }
  bool useWt = TDS_USE_DS18B20_TEMP && sensors.wtOk;           // WATER temperature, never the DHT22 air temperature
  float tempC = useWt ? sensors.waterTempC : TDS_WATER_TEMP_C;
  float v = max(0.0f, mv - TDS_VOLTAGE_OFFSET_MV) / 1000.0f;
  v /= (1.0f + TDS_TEMP_COEFF * (tempC - 25.0f));
  sensors.tdsPpm = max(0.0f, (133.42f * v * v * v - 255.86f * v * v + 857.39f * v) * 0.5f * TDS_K_FACTOR);
  sensors.tdsOk = true; sensors.tdsCompensated = useWt;
}

// ---------------- SR04M ultrasonic (interrupt timed, never blocks) ----------------
struct UltrasonicData { float distCm = NAN; UsState state = UsState::UNAVAILABLE; };
static UltrasonicData ultra;
static bool usDirty = true;
static volatile uint32_t usRiseUs = 0, usEchoUs = 0;
static volatile bool usEchoDone = false;
static float usBuf[US_MEDIAN_N]; static uint8_t usBufN = 0, usBufIdx = 0;

// ISR rules: everything called here must live in IRAM. gpio_get_level()/micros() may be in flash on some cores,
// so read the GPIO input register and the timer directly.
static_assert(US_ECHO_PIN >= 32 && US_ECHO_PIN <= 39, "US_ECHO_PIN must be GPIO32..39");
static void IRAM_ATTR usEchoIsr() {
  uint32_t nowUs = (uint32_t)esp_timer_get_time();
  if ((REG_READ(GPIO_IN1_REG) >> (US_ECHO_PIN - 32)) & 1u) usRiseUs = nowUs;
  else if (usRiseUs) {
    uint32_t w = nowUs - usRiseUs; usRiseUs = 0;
    if (w >= 100) { usEchoUs = w; usEchoDone = true; }      // ignore glitches shorter than 100 us
  }
}

static void usPush(float v) { usBuf[usBufIdx] = v; usBufIdx = (usBufIdx + 1) % US_MEDIAN_N; if (usBufN < US_MEDIAN_N) usBufN++; }
static float usMedian() {
  float s[US_MEDIAN_N]; memcpy(s, usBuf, sizeof(float) * usBufN);
  for (uint8_t i = 1; i < usBufN; i++) { float k = s[i]; int8_t j = i - 1; while (j >= 0 && s[j] > k) { s[j + 1] = s[j]; j--; } s[j + 1] = k; }
  return s[usBufN / 2];
}

static void usProcess(uint32_t echoUs) {
  static uint8_t bad = 0, enter = 0, leave = 0;
  float cmPerUs = ((331.3f + 0.606f * (sensors.dhtOk ? sensors.tempC : 25.0f)) / 10000.0f);   // speed of sound vs AIR temperature
  float cm = echoUs ? (float)echoUs * 0.5f * cmPerUs : NAN;
  bool valid = echoUs > 0 && cm >= US_MIN_VALID_CM && cm <= US_MAX_VALID_CM;
  if (!valid) {                     // no echo / blind zone / out of range: NEVER treated as "no waste"
    if (bad < 255) bad++;
    if (bad >= US_FAULT_AFTER && ultra.state != UsState::UNAVAILABLE) {
      ultra.state = UsState::UNAVAILABLE; ultra.distCm = NAN; usBufN = 0; enter = leave = 0; usDirty = true;
      LOG("[US] sensor unavailable\n");
    }
    return;
  }
  bad = 0; usPush(cm);
  float med = usMedian(); ultra.distCm = med;
  UsState prev = ultra.state;
  if (ultra.state == UsState::UNAVAILABLE) ultra.state = UsState::CLEAR;     // first valid echo after a fault
  bool inZone  = med >= US_ZONE_MIN_CM && med <= US_ZONE_MAX_CM;
  bool outZone = med > US_ZONE_MAX_CM + US_HYSTERESIS_CM;
  if (ultra.state == UsState::CLEAR) {
    if (inZone) { if (++enter >= US_ENTER_CONFIRM) { ultra.state = UsState::DETECTED; enter = 0; } } else enter = 0;
    leave = 0;
  } else {
    if (outZone) { if (++leave >= US_LEAVE_CONFIRM) { ultra.state = UsState::CLEAR; leave = 0; } } else leave = 0;
    enter = 0;
  }
  if (ultra.state != prev) { usDirty = true; LOG("[US] %s at %.1f cm\n", ultra.state == UsState::DETECTED ? "WASTE DETECTED" : "clear", med); }
}

static void ultrasonicBegin() {
  pinMode(US_TRIG_PIN, OUTPUT); digitalWrite(US_TRIG_PIN, LOW);
  pinMode(US_ECHO_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(US_ECHO_PIN), usEchoIsr, CHANGE);
}

static void ultrasonicUpdate(uint32_t now) {
  static uint32_t lastTrig = 0; static bool waiting = false;
  if (waiting) {
    if (usEchoDone) { uint32_t e = usEchoUs; usEchoDone = false; waiting = false; usProcess(e); }
    else if (now - lastTrig >= US_ECHO_TIMEOUT_MS) { waiting = false; usProcess(0); }
    return;
  }
  if (now - lastTrig < US_INTERVAL_MS) return;
  lastTrig = now; usEchoDone = false; usRiseUs = 0;
  digitalWrite(US_TRIG_PIN, HIGH); delayMicroseconds(12); digitalWrite(US_TRIG_PIN, LOW);   // only blocking part: 12 us
  waiting = true;
}

// ============================================================================
// ================= WI-FI & WEB ==============================================
// ============================================================================
static AsyncWebServer server(80);
static AsyncWebSocket ws("/ws");

static bool staConnected() { return WiFi.status() == WL_CONNECTED; }

static void wifiBegin() {
  WiFi.persistent(false);
#if USE_HOTSPOT_STA
  WiFi.mode(WIFI_AP_STA);
#else
  WiFi.mode(WIFI_AP);
#endif
  WiFi.setSleep(false);
  // 1) Robot access point: always on, appears in any phone's Wi-Fi list
  bool apOk = WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, 0, 4);
  LOG("[WiFi] Access point '%s' %s  password '%s'  ->  http://%s\n", AP_SSID, apOk ? "STARTED" : "FAILED", AP_PASSWORD, WiFi.softAPIP().toString().c_str());
#if USE_HOTSPOT_STA
  // 2) Also join the phone hotspot (optional)
  WiFi.setAutoReconnect(true); WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_CONNECT_TIMEOUT_MS) delay(250);   // setup only
  if (staConnected()) LOG("[WiFi] Joined hotspot '%s'  ->  http://%s\n", WIFI_SSID, WiFi.localIP().toString().c_str());
  else LOG("[WiFi] Hotspot '%s' not found - access point still works\n", WIFI_SSID);
#endif
#if ENABLE_MDNS
  if (MDNS.begin(MDNS_HOSTNAME)) MDNS.addService("http", "tcp", 80);
#endif
}

static void wifiMaintain(uint32_t now) {
#if USE_HOTSPOT_STA
  static uint32_t last = 0;
  if (now - last < 30000) return;          // retry rarely: scanning briefly disturbs the access point
  last = now; if (!staConnected()) WiFi.reconnect();
#endif
}

// Prints every 5 s so the Serial Monitor always shows the addresses, even if you opened it after boot.
static void statusPrint(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 5000) return;
  last = now;
  String sta = staConnected() ? (WiFi.localIP().toString() + "  " + String(WiFi.RSSI()) + " dBm") : String("not connected");
  LOG("[STATUS] up %lus | AP '%s' http://%s phones=%d | hotspot: %s | dashboards open=%u | heap %u (min %u)\n",
      (unsigned long)(now / 1000), AP_SSID, WiFi.softAPIP().toString().c_str(), WiFi.softAPgetStationNum(), sta.c_str(), (unsigned)ws.count(),
      (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap());
}

static volatile bool fullSyncRequested = false;

static void sendError(AsyncWebSocketClient* client, const char* msg) {
  char buf[96]; snprintf(buf, sizeof(buf), "{\"t\":\"err\",\"msg\":\"%s\"}", msg); client->text(buf);
}
static void sendErrorToId(uint32_t id, const char* msg) { AsyncWebSocketClient* c = ws.client(id); if (c) sendError(c, msg); }

static void numOrNull(char* out, size_t cap, float v, uint8_t decimals, bool valid) {
  if (!valid || isnan(v)) snprintf(out, cap, "null"); else snprintf(out, cap, "%.*f", decimals, v);
}

// Sent to ONE client when it connects, so the camera address matches the network that phone is on.
static void sendConfig(AsyncWebSocketClient* client) {
  uint32_t apNet = ((uint32_t)WiFi.softAPIP()) & 0x00FFFFFFu;
  bool onAp = ((((uint32_t)client->remoteIP()) & 0x00FFFFFFu) == apNet);
  char buf[400];
  snprintf(buf, sizeof(buf),
    "{\"t\":\"cfg\",\"camPort\":%u,\"tdsLow\":%u,\"tdsHigh\":%u,\"tdsMax\":%u,\"hb\":%lu,\"sensMs\":%lu,\"ap\":%u,"
    "\"zMin\":%.0f,\"zMax\":%.0f,\"usMax\":%.0f,\"loadCap\":%.1f,\"lease\":%lu,\"step\":%u,\"minSpd\":%u}",
    CAMERA_STREAM_PORT, TDS_LOW_MAX_PPM, TDS_MEDIUM_MAX_PPM,
    TDS_BAR_FULL_SCALE_PPM, (unsigned long)(COMMAND_TIMEOUT / 4), (unsigned long)SENSOR_BROADCAST_MS, onAp ? 1 : 0,
    US_ZONE_MIN_CM, US_ZONE_MAX_CM, US_MAX_VALID_CM, LOAD_CAPACITY_KG, (unsigned long)CONTROL_LEASE_MS, (unsigned)SPEED_STEP_PERCENT, (unsigned)SPEED_MIN_PERCENT);
  client->text(buf);
}

static void broadcastState() {
  char buf[256]; float convAct = (fabsf(conv1Motor.current()) + fabsf(conv2Motor.current())) / 2.0f;
  snprintf(buf, sizeof(buf),
    "{\"t\":\"state\",\"mode\":\"%s\",\"speed\":%u,\"set\":%u,\"actL\":%d,\"actR\":%d,\"conv\":%u,\"convSpeed\":%u,\"convAct\":%d,\"link\":%u,\"ctrl\":%lu}",
    modeName(state.mode), state.propSpeed, state.setSpeed, (int)lroundf(leftMotor.current()), (int)lroundf(rightMotor.current()),
    state.conveyorOn ? 1 : 0, state.conveyorSpeed, (int)lroundf(convAct), state.linkLost ? 0 : 1, (unsigned long)controllerId);
  ws.textAll(buf);
}

static void broadcastSensors() {
  char t[16], h[16], w[16], p[16], buf[256];
  numOrNull(t, sizeof(t), sensors.tempC, 1, sensors.dhtOk);
  numOrNull(h, sizeof(h), sensors.humidity, 0, sensors.dhtOk);
  numOrNull(w, sizeof(w), sensors.waterTempC, 1, sensors.wtOk);
  numOrNull(p, sizeof(p), sensors.tdsPpm, 0, sensors.tdsOk);
  snprintf(buf, sizeof(buf),
    "{\"t\":\"sensor\",\"temp\":%s,\"hum\":%s,\"wtemp\":%s,\"tds\":%s,\"dhtOk\":%u,\"wtOk\":%u,\"tdsOk\":%u,\"tdsComp\":%u,\"rssi\":%d,\"up\":%lu}",
    t, h, w, p, sensors.dhtOk ? 1 : 0, sensors.wtOk ? 1 : 0, sensors.tdsOk ? 1 : 0, sensors.tdsCompensated ? 1 : 0,
    staConnected() ? WiFi.RSSI() : 0, (unsigned long)(millis() / 1000));
  ws.textAll(buf);
}

static void broadcastUltrasonic() {   // st: 0 = clear, 1 = waste detected, 2 = sensor unavailable
  char d[16], buf[80];
  numOrNull(d, sizeof(d), ultra.distCm, 1, ultra.state != UsState::UNAVAILABLE);
  snprintf(buf, sizeof(buf), "{\"t\":\"us\",\"d\":%s,\"st\":%u}", d, (unsigned)ultra.state);
  ws.textAll(buf);
}

static void broadcastLoad() {         // simulated load; src tells the dashboard what to label it as
  char buf[96];
  snprintf(buf, sizeof(buf), "{\"t\":\"load\",\"kg\":%.2f,\"cap\":%.1f,\"src\":\"%s\"}", loadEstKg, LOAD_CAPACITY_KG, LOAD_SOURCE);
  ws.textAll(buf);
}

static void handleWsText(AsyncWebSocketClient* client, const uint8_t* data, size_t len) {
  char text[40]; if (len == 0 || len >= sizeof(text)) return;
  memcpy(text, data, len); text[len] = 0;
  if (strcmp(text, "PING") == 0) { if (client->id() == controllerId) lastHeartbeatMs = millis(); return; }
  Command cmd; cmd.clientId = client->id();
  if (!parseCommand(text, cmd)) { sendError(client, "Unknown or invalid command"); return; }
  enqueueCommand(cmd);
}

static void onWsEvent(AsyncWebSocket*, AsyncWebSocketClient* client, AwsEventType type, void* arg, uint8_t* data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    char b[40]; snprintf(b, sizeof(b), "{\"t\":\"hello\",\"id\":%lu}", (unsigned long)client->id()); client->text(b);
    sendConfig(client);
    fullSyncRequested = true;
  }
  else if (type == WS_EVT_DISCONNECT && client->id() == controllerId) enqueueCommand({CmdType::LINK_LOST, 0, client->id()});
  else if (type == WS_EVT_DATA) {
    AwsFrameInfo* info = (AwsFrameInfo*)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) handleWsText(client, data, len);
  }
}

static void webBegin() {
  ws.onEvent(onWsEvent); server.addHandler(&ws);
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* r) { r->send_P(200, "text/html", (const uint8_t*)DASHBOARD_HTML, sizeof(DASHBOARD_HTML) - 1); });   // streamed from flash, no 35 KB heap copy
  server.onNotFound([](AsyncWebServerRequest* r) { r->send(404, "text/plain", "Not found"); });
  server.begin();
}

static void reportingLoop(uint32_t now) {
  static uint32_t lastSensorMs = 0, lastRampMs = 0, lastCleanMs = 0, lastUsMs = 0, lastLoadMs = 0;
  static bool wasRamping = false;
  if (fullSyncRequested) {
    fullSyncRequested = false;
    broadcastState(); broadcastSensors(); broadcastUltrasonic(); broadcastLoad();
    stateDirty = false; usDirty = false; loadDirty = false;
  }
  bool ramping = anyMotorRamping();
  if (stateDirty || (ramping && now - lastRampMs >= RAMP_BROADCAST_MS) || (wasRamping && !ramping)) {
    if (ws.count() > 0) broadcastState();
    stateDirty = false; lastRampMs = now;
  }
  wasRamping = ramping;
  if (now - lastSensorMs >= SENSOR_BROADCAST_MS) { lastSensorMs = now; if (ws.count() > 0) broadcastSensors(); }
  if (usDirty || now - lastUsMs >= US_BROADCAST_MS) { lastUsMs = now; usDirty = false; if (ws.count() > 0) broadcastUltrasonic(); }
  if ((loadDirty && now - lastLoadMs >= 500) || now - lastLoadMs >= 5000) { lastLoadMs = now; loadDirty = false; if (ws.count() > 0) broadcastLoad(); }
  if (now - lastCleanMs >= 1000) { lastCleanMs = now; ws.cleanupClients(); }
}

// ============================================================================
// ================= BENCH SELF-TEST (Serial Monitor, 115200 baud) ============
// ============================================================================
// Type  t  and press Enter. Each motor runs forward then backward at 100% for 1.5 s,
// bypassing the dashboard. If a motor turns here but not from the dashboard -> software/network.
// If it does NOT turn here -> wiring, power, ENA jumper or the driver. Boat must be OUT of the water.
static void runMotorSelfTest() {
  if (controllerId != 0) { LOG("[TEST] refused: a dashboard is controlling the robot\n"); return; }
  LOG("[TEST] MOTOR SELF-TEST in 3 s - props and conveyor must be clear!\n");
  stopRobot(); conveyorStopNow(); delay(3000);
  MotorChannel* all[4] = { &leftMotor, &rightMotor, &conv1Motor, &conv2Motor };
  for (uint8_t i = 0; i < 4; i++) {
    LOG("[TEST] %s forward 100%%\n", all[i]->label()); all[i]->forceOutput(100);  delay(1500);
    all[i]->forceOutput(0); delay(500);
    LOG("[TEST] %s backward 100%%\n", all[i]->label()); all[i]->forceOutput(-100); delay(1500);
    all[i]->forceOutput(0); delay(500);
  }
  LOG("[TEST] finished - all motors OFF\n");
}

static void handleSerial() {
  while (Serial.available()) { int c = Serial.read(); if (c == 't' || c == 'T') runMotorSelfTest(); }
}

// ============================================================================
// ================= BOOT CHECKS ==============================================
// ============================================================================
static const char* resetReasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "power-on";   case ESP_RST_SW: return "software reset";
    case ESP_RST_PANIC: return "CRASH (panic)"; case ESP_RST_INT_WDT: return "CRASH (interrupt watchdog)";
    case ESP_RST_TASK_WDT: return "CRASH (task watchdog)"; case ESP_RST_WDT: return "CRASH (watchdog)";
    case ESP_RST_BROWNOUT: return "BROWNOUT (power dip - check supply/battery/motor noise)";
    default: return "other";
  }
}

// Two signals on one GPIO is the classic cause of "random" behaviour. Refuse to start if it happens.
static bool pinMapOk() {
  struct P { uint8_t pin; const char* name; };
  const P pins[] = {
    {LEFT_MOTOR_IN1, "LEFT_IN1"}, {LEFT_MOTOR_IN2, "LEFT_IN2"}, {LEFT_MOTOR_EN, "LEFT_EN"},
    {RIGHT_MOTOR_IN1, "RIGHT_IN1"}, {RIGHT_MOTOR_IN2, "RIGHT_IN2"}, {RIGHT_MOTOR_EN, "RIGHT_EN"},
    {CONVEYOR_MOTOR1_IN1, "CONV1_IN1"}, {CONVEYOR_MOTOR1_IN2, "CONV1_IN2"}, {CONVEYOR_MOTOR1_EN, "CONV1_EN"},
    {CONVEYOR_MOTOR2_IN1, "CONV2_IN1"}, {CONVEYOR_MOTOR2_IN2, "CONV2_IN2"}, {CONVEYOR_MOTOR2_EN, "CONV2_EN"},
    {TEMP_SENSOR_PIN, "DHT"}, {TDS_SENSOR_PIN, "TDS"}, {DS18B20_PIN, "DS18B20"}, {US_TRIG_PIN, "US_TRIG"}, {US_ECHO_PIN, "US_ECHO"}
  };
  const size_t n = sizeof(pins) / sizeof(pins[0]);
  bool ok = true;
  for (size_t i = 0; i < n; i++)
    for (size_t j = i + 1; j < n; j++)
      if (pins[i].pin == pins[j].pin) { ok = false; LOG("[PIN] CONFLICT: %s and %s are both GPIO%u\n", pins[i].name, pins[j].name, pins[i].pin); }
  return ok;
}

void setup() {
  Serial.begin(115200); delay(1000);
  LOG("\n=== RIVER CLEANER booting | Serial Monitor must be set to 115200 baud | type t + Enter = motor self-test ===\n");
  LOG("[BOOT] last reset reason: %s\n", resetReasonName(esp_reset_reason()));
  if (!pinMapOk()) { while (true) { LOG("[PIN] fix the pin numbers at the top of riverbot.ino - firmware halted, nothing is driven\n"); delay(2000); } }
  commandQueue = xQueueCreate(16, sizeof(Command));
  leftMotor.begin(); rightMotor.begin(); conv1Motor.begin(); conv2Motor.begin();   // safe startup: everything OFF
  sensorsBegin(); ultrasonicBegin(); wifiBegin(); webBegin();
}

void loop() {
  uint32_t now = millis();
  processCommandQueue();
  safetyWatchdog(now);
  updateMotors(now);
  updateLoadSim(now);
  readDht(now); readDs18(now); readTds(now);
  ultrasonicUpdate(now);
  reportingLoop(now);
  wifiMaintain(now);
  statusPrint(now);
  handleSerial();
  delay(1);
}
