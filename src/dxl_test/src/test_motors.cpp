#include <array>
#include <chrono>
#include <csignal>
#include <exception>
#include <iostream>
#include <string_view>
#include <thread>

#include "dxl_test/xl330_driver.hpp"

namespace
{
using namespace std::chrono_literals;

constexpr std::array motor_ids{10, 20};
constexpr double pi = 3.141592653589793;
volatile std::sig_atomic_t interrupted = 0;

void handleSignal(int)
{
  interrupted = 1;
}

void waitForMotion(std::chrono::seconds duration)
{
  const auto end = std::chrono::steady_clock::now() + duration;
  while (!interrupted && std::chrono::steady_clock::now() < end) {
    std::this_thread::sleep_for(20ms);
  }
}

bool deactivateMotors(XL330Driver & driver)
{
  bool success = true;
  for (const int id : motor_ids) {
    try {
      driver.deactivate(id);
    } catch (const std::exception & error) {
      std::cerr << "Could not confirm torque off: " << error.what() << '\n';
      success = false;
    }
  }
  return success;
}

void testVelocity(XL330Driver & driver)
{
  for (const int id : motor_ids) {
    driver.activateWithVelocityMode(id);
  }
  if (interrupted) {
    return;
  }
  driver.setTargetVelocityRadianPerSec(motor_ids[0], pi);
  driver.setTargetVelocityRadianPerSec(motor_ids[1], -pi);
  waitForMotion(5s);
  if (!interrupted) {
    for (const int id : motor_ids) {
      const double velocity = driver.getVelocityRadianPerSec(id);
      std::cout << "ID " << id << " velocity: " << velocity << " rad/s\n";
    }
  }
  for (const int id : motor_ids) {
    driver.setTargetVelocityRadianPerSec(id, 0.0);
  }
}

void testPosition(XL330Driver & driver)
{
  for (const int id : motor_ids) {
    driver.activateWithPositionMode(id);
  }
  if (interrupted) {
    return;
  }
  for (const int id : motor_ids) {
    driver.setTargetPositionRadian(id, pi / 2.0);
  }
  waitForMotion(3s);
  if (!interrupted) {
    for (const int id : motor_ids) {
      const double position = driver.getPositionRadian(id);
      std::cout << "ID " << id << " position: " << position << " rad\n";
    }
  }
}
}  // namespace

int main(int argc, char ** argv)
{
  const std::string_view mode = argc == 3 ? argv[2] : "";
  if (mode != "velocity" && mode != "position") {
    std::cerr << "Usage: ros2 run dxl_test test_motors <serial_port> <velocity|position>\n";
    return 2;
  }

  XL330Driver driver(argv[1]);
  if (driver.init() != 0) {
    return 1;
  }

  std::signal(SIGINT, handleSignal);
  std::signal(SIGTERM, handleSignal);

  int result = 0;
  try {
    if (mode == "velocity") {
      testVelocity(driver);
    } else {
      testPosition(driver);
    }
  } catch (const std::exception & error) {
    std::cerr << error.what() << '\n';
    result = 1;
  }

  if (!deactivateMotors(driver)) {
    return 1;
  }
  return interrupted ? 130 : result;
}
