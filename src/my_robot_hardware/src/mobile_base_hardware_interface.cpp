#include "my_robot_hardware/mobile_base_hardware_interface.hpp"

#include <cmath>
#include <exception>

#include "rclcpp/logging.hpp"

namespace my_robot_hardware
{
namespace
{
using hardware_interface::CallbackReturn;
using hardware_interface::return_type;

const std::string left_velocity = "base_left_wheel_joint/velocity";
const std::string right_velocity = "base_right_wheel_joint/velocity";
const std::string left_position = "base_left_wheel_joint/position";
const std::string right_position = "base_right_wheel_joint/position";

// XL330's highest configurable Velocity Limit, converted to rad/s.
constexpr double max_velocity = 2047.0 / (RAD_S_TO_RPM * RPM_TO_DXL_VELOCITY);

bool valid_velocity(double velocity)
{
  return std::isfinite(velocity) && std::abs(velocity) <= max_velocity;
}
}  // namespace

CallbackReturn MobileBaseHardwareInterface::on_init(
  const hardware_interface::HardwareComponentInterfaceParams & params)
{
  const auto result = hardware_interface::SystemInterface::on_init(params);
  if (result != CallbackReturn::SUCCESS) {
    return result;
  }

  left_motor_id_ = 10;
  right_motor_id_ = 20;
  port_ = "/dev/ttyACM0";
  driver_ = std::make_shared<XL330Driver>(port_);
  return CallbackReturn::SUCCESS;
}

CallbackReturn MobileBaseHardwareInterface::on_configure(const rclcpp_lifecycle::State &)
{
  if (driver_->init() != 0) {
    RCLCPP_ERROR(get_logger(), "Could not initialize the XL330 port %s", port_.c_str());
    return CallbackReturn::ERROR;
  }
  return CallbackReturn::SUCCESS;
}

CallbackReturn MobileBaseHardwareInterface::on_activate(const rclcpp_lifecycle::State &)
{
  try {
    set_state(left_position, 0.0);
    set_state(right_position, 0.0);
    set_state(left_velocity, 0.0);
    set_state(right_velocity, 0.0);
    set_command(left_velocity, 0.0);
    set_command(right_velocity, 0.0);
  } catch (const std::exception & error) {
    RCLCPP_ERROR(get_logger(), "Could not initialize wheel interfaces: %s", error.what());
    return CallbackReturn::ERROR;
  }

  try {
    driver_->activateWithVelocityMode(left_motor_id_);
    driver_->activateWithVelocityMode(right_motor_id_);
  } catch (const std::exception & error) {
    RCLCPP_ERROR(get_logger(), "Could not activate the wheels: %s", error.what());
    disable_motors();
    return CallbackReturn::ERROR;
  }
  active_ = true;
  return CallbackReturn::SUCCESS;
}

CallbackReturn MobileBaseHardwareInterface::on_deactivate(const rclcpp_lifecycle::State &)
{
  return disable_motors() ? CallbackReturn::SUCCESS : CallbackReturn::ERROR;
}

return_type MobileBaseHardwareInterface::read(
  const rclcpp::Time &, const rclcpp::Duration & period)
{
  if (!active_) {
    return return_type::OK;
  }

  try {
    const double left_speed = driver_->getVelocityRadianPerSec(left_motor_id_);
    const double right_speed = driver_->getVelocityRadianPerSec(right_motor_id_);
    const double dt = period.seconds();
    const double left_angle = get_state(left_position) + left_speed * dt;
    const double right_angle = get_state(right_position) + right_speed * dt;

    set_state(left_velocity, left_speed);
    set_state(right_velocity, right_speed);
    set_state(left_position, left_angle);
    set_state(right_position, right_angle);
    return return_type::OK;
  } catch (const std::exception & error) {
    RCLCPP_ERROR(get_logger(), "Could not read wheel states: %s", error.what());
    disable_motors();
    return return_type::ERROR;
  }
}

return_type MobileBaseHardwareInterface::write(
  const rclcpp::Time &, const rclcpp::Duration &)
{
  if (!active_) {
    return return_type::OK;
  }

  try {
    const double left_speed = get_command(left_velocity);
    const double right_speed = get_command(right_velocity);
    if (!valid_velocity(left_speed) || !valid_velocity(right_speed)) {
      RCLCPP_ERROR(get_logger(), "Invalid wheel velocity command");
      disable_motors();
      return return_type::ERROR;
    }

    driver_->setTargetVelocityRadianPerSec(left_motor_id_, left_speed);
    driver_->setTargetVelocityRadianPerSec(right_motor_id_, right_speed);
    return return_type::OK;
  } catch (const std::exception & error) {
    RCLCPP_ERROR(get_logger(), "Could not write wheel commands: %s", error.what());
    disable_motors();
    return return_type::ERROR;
  }
}

bool MobileBaseHardwareInterface::disable_motors()
{
  active_ = false;
  bool success = true;
  for (const int id : {left_motor_id_, right_motor_id_}) {
    try {
      driver_->deactivate(id);
    } catch (const std::exception & error) {
      RCLCPP_ERROR(get_logger(), "Could not disable torque for motor %d: %s", id, error.what());
      success = false;
    }
  }
  return success;
}

}  // namespace my_robot_hardware
