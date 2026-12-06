
#pragma once

#include <Arduino.h>

enum class RobotMode : uint8_t {
  STOPPED,
  FORWARD,
  BACKWARD,
  LEFT,
  RIGHT
};

enum class CmdType : uint8_t {
  MOVE_FORWARD,
  MOVE_BACKWARD,
  TURN_LEFT,
  TURN_RIGHT,
  STOP,
  SET_SPEED,
  CONVEYOR_ON,
  CONVEYOR_OFF,
  CONVEYOR_SPEED,
  CONVEYOR_UP,
  CONVEYOR_DOWN,
  LOAD_RESET,
  LINK_LOST
};

struct Command {
  CmdType type;
  int16_t value;
  uint32_t clientId;
};

enum class UsState : uint8_t {
  CLEAR,
  DETECTED,
  UNAVAILABLE
};
