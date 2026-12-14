from shlex import quote

from ament_index_python.packages import get_package_share_path
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.conditions import IfCondition
from launch.substitutions import Command, LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    description_share = get_package_share_path("my_robot_description")
    bringup_share = get_package_share_path("my_robot_bringup")
    urdf_path = description_share / "urdf" / "my_robot.urdf.xacro"
    controllers_path = str(bringup_share / "config" / "my_robot_controllers.yaml")
    rviz_config_path = str(description_share / "rviz" / "urdf_config.rviz")
    robot_description = ParameterValue(
        Command([
            "xacro ",
            quote(str(urdf_path)),
            " use_real_hardware:=",
            LaunchConfiguration("use_real_hardware"),
            " use_real_arm_hardware:=",
            LaunchConfiguration("use_real_arm_hardware"),
            " arm_read_only:=",
            LaunchConfiguration("arm_read_only"),
        ]),
        value_type=str,
    )

    return LaunchDescription([
        DeclareLaunchArgument(
            "use_rviz",
            default_value="true",
            description="Start RViz to visualize the mobile robot.",
        ),
        DeclareLaunchArgument(
            "use_real_hardware",
            default_value="false",
            description="Use the XL330 mobile base hardware.",
        ),
        DeclareLaunchArgument(
            "use_real_arm_hardware",
            default_value="false",
            description="Use the XL330 arm hardware and mock the mobile base.",
        ),
        DeclareLaunchArgument(
            "arm_read_only",
            default_value="false",
            description="Read the real arm positions with motor torque disabled.",
        ),
        DeclareLaunchArgument(
            "arm_controller",
            default_value="arm_joints_controller",
            choices=["arm_joints_controller", "my_arm_controller"],
            description="Arm position controller to activate.",
        ),
        Node(
            package="robot_state_publisher",
            executable="robot_state_publisher",
            parameters=[{"robot_description": robot_description}],
            output="screen",
        ),
        Node(
            package="controller_manager",
            executable="ros2_control_node",
            parameters=[controllers_path],
            output="screen",
        ),
        Node(
            package="controller_manager",
            executable="spawner",
            arguments=[
                "joint_state_broadcaster",
                "diff_drive_controller",
                LaunchConfiguration("arm_controller"),
                "--param-file",
                controllers_path,
            ],
            output="screen",
        ),
        Node(
            package="rviz2",
            executable="rviz2",
            arguments=["-d", rviz_config_path, "-f", "odom"],
            condition=IfCondition(LaunchConfiguration("use_rviz")),
            output="screen",
        ),
    ])
