#include "my_robot_hardware/arm_hardware_interface.hpp"

#include <cmath>
#include <stdexcept>

#include "pluginlib/class_list_macros.hpp"
#include "rclcpp/logging.hpp"

namespace my_robot_hardware
{
using hardware_interface::CallbackReturn;
using hardware_interface::return_type;

bool ArmHardwareInterface::Joint::accepts_position(double position) const
{
  return std::isfinite(position) && min_position <= position && position <= max_position;
}

CallbackReturn ArmHardwareInterface::on_init(
  const hardware_interface::HardwareComponentInterfaceParams & params)
{
  const auto result = SystemInterface::on_init(params);
  if (result != CallbackReturn::SUCCESS) {
    return result;
  }

  const auto & info = params.hardware_info;
  try {
    for (auto & joint : joints_) {
      const auto id = info.hardware_parameters.find(joint.motor_id_parameter);
      if (id == info.hardware_parameters.end()) {
        throw std::invalid_argument("missing hardware parameter " + joint.motor_id_parameter);
      }
      std::size_t parsed = 0;
      joint.motor_id = std::stoi(id->second, &parsed);
      if (parsed != id->second.size() || joint.motor_id < 1 || joint.motor_id > 252) {
        throw std::invalid_argument("invalid Dynamixel ID in " + joint.motor_id_parameter);
      }

      const auto limits = info.limits.find(joint.name);
      if (limits == info.limits.end() || !limits->second.has_position_limits) {
        throw std::invalid_argument("missing position limits for " + joint.name);
      }
      joint.min_position = limits->second.min_position;
      joint.max_position = limits->second.max_position;
      // The driver maps zero radians to tick 2048 in XL330 single-turn position mode.
      if (!std::isfinite(joint.min_position) || !std::isfinite(joint.max_position) ||
        joint.min_position > joint.max_position ||
        joint.min_position < -2048.0 / RAD_TO_DXL_POSITION ||
        joint.max_position > 2047.0 / RAD_TO_DXL_POSITION)
      {
        throw std::invalid_argument("invalid position limits for " + joint.name);
      }
    }
    if (joints_[0].motor_id == joints_[1].motor_id) {
      throw std::invalid_argument("joint1_motor_id and joint2_motor_id must be different");
    }

    const auto port = info.hardware_parameters.find("dynamixel_port");
    if (port == info.hardware_parameters.end() || port->second.empty()) {
      throw std::invalid_argument("missing or empty hardware parameter dynamixel_port");
    }
    port_ = port->second;
    const auto read_only = info.hardware_parameters.find("read_only");
    if (read_only != info.hardware_parameters.end() &&
      read_only->second != "true" && read_only->second != "false")
    {
      throw std::invalid_argument("read_only must be true or false");
    }
    read_only_ = read_only != info.hardware_parameters.end() && read_only->second == "true";
    driver_ = std::make_unique<XL330Driver>(port_);
  } catch (const std::exception & error) {
    RCLCPP_ERROR(get_logger(), "Invalid arm hardware configuration: %s", error.what());
    return CallbackReturn::ERROR;
  }
  return CallbackReturn::SUCCESS;
}

CallbackReturn ArmHardwareInterface::on_configure(const rclcpp_lifecycle::State &)
{
  if (driver_->init() != 0) {
    RCLCPP_ERROR(get_logger(), "Could not initialize the arm XL330 port %s", port_.c_str());
    return CallbackReturn::ERROR;
  }
  return CallbackReturn::SUCCESS;
}

CallbackReturn ArmHardwareInterface::on_activate(const rclcpp_lifecycle::State &)
{
  if (read_only_ && !disable_motors()) {
    return CallbackReturn::ERROR;
  }
  try {
    for (const auto & joint : joints_) {
      if (!read_only_) {
        driver_->activateWithPositionMode(joint.motor_id);
      }
      const double position = driver_->getPositionRadian(joint.motor_id);
      if (!read_only_ && !joint.accepts_position(position)) {
        throw std::runtime_error("initial position outside URDF limits for " + joint.name);
      }
      set_state(joint.position_interface, position);
      set_command(joint.position_interface, position);
    }
  } catch (const std::exception & error) {
    RCLCPP_ERROR(get_logger(), "Could not activate the arm: %s", error.what());
    disable_motors();
    return CallbackReturn::ERROR;
  }
  active_ = true;
  if (read_only_) {
    RCLCPP_INFO(get_logger(), "Arm read-only mode active; motor torque is disabled");
  }
  return CallbackReturn::SUCCESS;
}

CallbackReturn ArmHardwareInterface::on_deactivate(const rclcpp_lifecycle::State &)
{
  return disable_motors() ? CallbackReturn::SUCCESS : CallbackReturn::ERROR;
}

return_type ArmHardwareInterface::read(const rclcpp::Time &, const rclcpp::Duration &)
{
  if (!active_) {
    return return_type::OK;
  }
  try {
    const double first = driver_->getPositionRadian(joints_[0].motor_id);
    const double second = driver_->getPositionRadian(joints_[1].motor_id);
    set_state(joints_[0].position_interface, first);
    set_state(joints_[1].position_interface, second);
    RCLCPP_DEBUG_THROTTLE(get_logger(), *get_clock(), 1000, "Arm state: %.3f, %.3f rad",
      first, second);
  } catch (const std::exception & error) {
    RCLCPP_ERROR(get_logger(), "Could not read arm positions: %s", error.what());
    disable_motors();
    return return_type::ERROR;
  }
  return return_type::OK;
}

return_type ArmHardwareInterface::write(const rclcpp::Time &, const rclcpp::Duration &)
{
  if (!active_ || read_only_) {
    return return_type::OK;
  }
  try {
    const double first = get_command(joints_[0].position_interface);
    const double second = get_command(joints_[1].position_interface);
    if (!joints_[0].accepts_position(first) || !joints_[1].accepts_position(second)) {
      RCLCPP_ERROR(get_logger(), "Arm command outside URDF limits: %.3f, %.3f rad", first, second);
      disable_motors();
      return return_type::ERROR;
    }
    driver_->setTargetPositionRadian(joints_[0].motor_id, first);
    driver_->setTargetPositionRadian(joints_[1].motor_id, second);
    RCLCPP_DEBUG_THROTTLE(get_logger(), *get_clock(), 1000, "Arm command: %.3f, %.3f rad",
      first, second);
  } catch (const std::exception & error) {
    RCLCPP_ERROR(get_logger(), "Could not write arm positions: %s", error.what());
    disable_motors();
    return return_type::ERROR;
  }
  return return_type::OK;
}

bool ArmHardwareInterface::disable_motors()
{
  active_ = false;
  bool success = true;
  for (const auto & joint : joints_) {
    try {
      driver_->deactivate(joint.motor_id);
    } catch (const std::exception & error) {
      RCLCPP_ERROR(get_logger(), "Could not disable torque for motor %d: %s",
        joint.motor_id, error.what());
      success = false;
    }
  }
  return success;
}

}  // namespace my_robot_hardware

PLUGINLIB_EXPORT_CLASS(
  my_robot_hardware::ArmHardwareInterface, hardware_interface::SystemInterface)
