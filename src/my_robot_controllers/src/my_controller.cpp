#include "my_robot_controllers/my_controller.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <unordered_set>

#include "pluginlib/class_list_macros.hpp"
#include "rclcpp/logging.hpp"

namespace my_robot_controllers
{
using controller_interface::CallbackReturn;
using controller_interface::InterfaceConfiguration;
using controller_interface::interface_configuration_type;
using controller_interface::return_type;

CallbackReturn MyController::on_init()
{
  try {
    auto_declare<std::vector<std::string>>("joints", {});
    auto_declare<std::string>("interface_name", "position");
    auto_declare<double>("coefficient", 0.8);
  } catch (const std::exception & error) {
    RCLCPP_ERROR(get_node()->get_logger(), "Could not declare parameters: %s", error.what());
    return CallbackReturn::ERROR;
  }
  return CallbackReturn::SUCCESS;
}

CallbackReturn MyController::on_configure(const rclcpp_lifecycle::State &)
{
  const auto node = get_node();
  joint_names_ = node->get_parameter("joints").as_string_array();
  interface_name_ = node->get_parameter("interface_name").as_string();
  coefficient_ = node->get_parameter("coefficient").as_double();

  const std::unordered_set<std::string> unique_joints(joint_names_.begin(), joint_names_.end());
  if (joint_names_.empty() || unique_joints.count("") || unique_joints.size() != joint_names_.size() ||
    interface_name_.empty() || !std::isfinite(coefficient_) || coefficient_ < 0.0 ||
    coefficient_ > 1.0)
  {
    RCLCPP_ERROR(node->get_logger(),
      "Expected nonempty, unique joints, a nonempty interface_name, and coefficient in [0, 1]");
    return CallbackReturn::ERROR;
  }

  const auto joint_count = joint_names_.size();
  initial_positions_.resize(joint_count);
  command_subscriber_ = node->create_subscription<FloatArray>(
    "~/joints_command", 10, [this, joint_count](FloatArray::ConstSharedPtr message) {
      const auto & values = message->data;
      if (values.size() == joint_count &&
        std::all_of(values.begin(), values.end(), [](double value) { return std::isfinite(value); }))
      {
        app_command_.writeFromNonRT(values);
      }
    });
  return CallbackReturn::SUCCESS;
}

InterfaceConfiguration MyController::command_interface_configuration() const
{
  InterfaceConfiguration config;
  config.type = interface_configuration_type::INDIVIDUAL;
  config.names.reserve(joint_names_.size());
  for (const auto & joint : joint_names_) {
    config.names.push_back(joint + "/" + interface_name_);
  }
  return config;
}

InterfaceConfiguration MyController::state_interface_configuration() const
{
  return command_interface_configuration();
}

CallbackReturn MyController::on_activate(const rclcpp_lifecycle::State &)
{
  if (state_interfaces_.size() != joint_names_.size() ||
    command_interfaces_.size() != joint_names_.size())
  {
    RCLCPP_ERROR(get_node()->get_logger(), "Unexpected number of assigned joint interfaces");
    return CallbackReturn::ERROR;
  }

  for (std::size_t index = 0; index < joint_names_.size(); ++index) {
    const auto name = joint_names_[index] + "/" + interface_name_;
    const auto state = state_interfaces_[index].get_optional<double>();
    if (state_interfaces_[index].get_name() != name ||
      command_interfaces_[index].get_name() != name || !state || !std::isfinite(*state))
    {
      RCLCPP_ERROR(get_node()->get_logger(), "Failed to initialize joint interface %s", name.c_str());
      return CallbackReturn::ERROR;
    }
    initial_positions_[index] = *state;
  }

  app_command_.writeFromNonRT({});
  return CallbackReturn::SUCCESS;
}

return_type MyController::update(const rclcpp::Time &, const rclcpp::Duration &)
{
  const auto & received = *app_command_.readFromRT();
  const auto & target = received.empty() ? initial_positions_ : received;
  for (std::size_t index = 0; index < joint_names_.size(); ++index) {
    const auto state = state_interfaces_[index].get_optional<double>();
    if (!state || !std::isfinite(*state)) {
      return return_type::ERROR;
    }
    const double next = coefficient_ * target[index] + (1.0 - coefficient_) * *state;
    if (!std::isfinite(next) || !command_interfaces_[index].set_value(next)) {
      return return_type::ERROR;
    }
  }
  return return_type::OK;
}

}  // namespace my_robot_controllers

PLUGINLIB_EXPORT_CLASS(
  my_robot_controllers::MyController, controller_interface::ControllerInterface)
