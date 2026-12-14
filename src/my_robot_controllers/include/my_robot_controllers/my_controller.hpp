#ifndef MY_ROBOT_CONTROLLERS__MY_CONTROLLER_HPP_
#define MY_ROBOT_CONTROLLERS__MY_CONTROLLER_HPP_

#include <string>
#include <vector>

#include "controller_interface/controller_interface.hpp"
#include "example_interfaces/msg/float64_multi_array.hpp"
#include "rclcpp/duration.hpp"
#include "rclcpp/subscription.hpp"
#include "rclcpp/time.hpp"
#include "rclcpp_lifecycle/state.hpp"
#include "realtime_tools/realtime_buffer.hpp"

namespace my_robot_controllers
{

class MyController : public controller_interface::ControllerInterface
{
public:
  MyController() = default;

  controller_interface::InterfaceConfiguration command_interface_configuration() const override;
  controller_interface::InterfaceConfiguration state_interface_configuration() const override;

  controller_interface::CallbackReturn on_init() override;
  controller_interface::CallbackReturn on_configure(
    const rclcpp_lifecycle::State & previous_state) override;
  controller_interface::CallbackReturn on_activate(
    const rclcpp_lifecycle::State & previous_state) override;

  controller_interface::return_type update(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

protected:
  using FloatArray = example_interfaces::msg::Float64MultiArray;

  std::vector<std::string> joint_names_;
  std::string interface_name_;
  double coefficient_{0.8};
  std::vector<double> initial_positions_;

  // Hands commands from the subscription callback to the control update loop.
  realtime_tools::RealtimeBuffer<std::vector<double>> app_command_;
  rclcpp::Subscription<FloatArray>::SharedPtr command_subscriber_;
};

}  // namespace my_robot_controllers

#endif  // MY_ROBOT_CONTROLLERS__MY_CONTROLLER_HPP_
