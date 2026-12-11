#ifndef MY_ROBOT_HARDWARE__ARM_HARDWARE_INTERFACE_HPP_
#define MY_ROBOT_HARDWARE__ARM_HARDWARE_INTERFACE_HPP_

#include <array>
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

class ArmHardwareInterface : public hardware_interface::SystemInterface
{
public:
  hardware_interface::CallbackReturn on_init(
    const hardware_interface::HardwareComponentInterfaceParams & params) override;
  hardware_interface::CallbackReturn on_configure(const rclcpp_lifecycle::State &) override;
  hardware_interface::CallbackReturn on_activate(const rclcpp_lifecycle::State &) override;
  hardware_interface::CallbackReturn on_deactivate(const rclcpp_lifecycle::State &) override;

  hardware_interface::return_type read(const rclcpp::Time &, const rclcpp::Duration &) override;
  hardware_interface::return_type write(const rclcpp::Time &, const rclcpp::Duration &) override;

private:
  struct Joint
  {
    const std::string name;
    const std::string motor_id_parameter;
    const std::string position_interface = name + "/position";
    int motor_id{};
    double min_position{};
    double max_position{};

    bool accepts_position(double position) const;
  };

  bool disable_motors();

  std::array<Joint, 2> joints_{{
    {"arm_joint1", "joint1_motor_id"},
    {"arm_joint2", "joint2_motor_id"},
  }};
  std::unique_ptr<XL330Driver> driver_;
  std::string port_;
  bool read_only_{false};
  bool active_{false};
};

}  // namespace my_robot_hardware

#endif  // MY_ROBOT_HARDWARE__ARM_HARDWARE_INTERFACE_HPP_
