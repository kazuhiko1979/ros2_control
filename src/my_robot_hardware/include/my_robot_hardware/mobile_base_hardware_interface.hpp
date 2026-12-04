#ifndef MY_ROBOT_HARDWARE__MOBILE_BASE_HARDWARE_INTERFACE_HPP_
#define MY_ROBOT_HARDWARE__MOBILE_BASE_HARDWARE_INTERFACE_HPP_

#include <memory>
#include <string>

#include "hardware_interface/system_interface.hpp"
#include "hardware_interface/types/hardware_component_interface_params.hpp"
#include "rclcpp/duration.hpp"
#include "rclcpp/time.hpp"
#include "rclcpp_lifecycle/state.hpp"

#include "my_robot_hardware/xl330_driver.hpp"

namespace my_robot_hardware
{

class MobileBaseHardwareInterface : public hardware_interface::SystemInterface
{
public:
  hardware_interface::CallbackReturn on_init(
    const hardware_interface::HardwareComponentInterfaceParams & params) override;

  hardware_interface::CallbackReturn on_configure(
    const rclcpp_lifecycle::State & previous_state) override;
  hardware_interface::CallbackReturn on_activate(
    const rclcpp_lifecycle::State & previous_state) override;
  hardware_interface::CallbackReturn on_deactivate(
    const rclcpp_lifecycle::State & previous_state) override;

  hardware_interface::return_type read(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;
  hardware_interface::return_type write(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

private:
  bool disable_motors();

  std::shared_ptr<XL330Driver> driver_;
  int left_motor_id_{};
  int right_motor_id_{};
  std::string port_;
  bool active_{false};
};

}  // namespace my_robot_hardware

#endif  // MY_ROBOT_HARDWARE__MOBILE_BASE_HARDWARE_INTERFACE_HPP_
