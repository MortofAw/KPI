from launch import LaunchDescription
from launch.actions import TimerAction
from launch_ros.actions import Node
from launch.substitutions import PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():

    urdf_file = PathJoinSubstitution([
        FindPackageShare('lab3_control'),
        'urdf',
        'robot.urdf'
    ])

    controllers_file = PathJoinSubstitution([
        FindPackageShare('lab3_control'),
        'config',
        'controllers.yaml'
    ])

    import os

    robot_description = ParameterValue(
        os.path.join(
            '/ros2_ws/src/lab3_control/urdf',
            'robot.urdf'
        ),
        value_type=str
    )

    with open('/ros2_ws/src/lab3_control/urdf/robot.urdf', 'r') as f:
        robot_description = f.read()

    robot_state_publisher = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        parameters=[{
            'robot_description': robot_description
        }],
        output='screen'
    )

    control_node = Node(
        package='controller_manager',
        executable='ros2_control_node',
        parameters=[
            {'robot_description': robot_description},
            controllers_file
        ],
        output='screen'
    )

    joint_state_broadcaster = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['joint_state_broadcaster']
    )

    position_controller = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['joint1_position_controller']
    )

    return LaunchDescription([
        robot_state_publisher,
        control_node,
        TimerAction(
            period=3.0,
            actions=[joint_state_broadcaster]
        ),
        TimerAction(
            period=5.0,
            actions=[position_controller]
        )
    ])

