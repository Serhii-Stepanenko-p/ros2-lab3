import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    share = get_package_share_directory('lab3_control')
    with open(os.path.join(share, 'urdf', 'lab3_arm.urdf')) as f:
        robot_description = f.read()
    controllers = os.path.join(share, 'config', 'controllers.yaml')

    return LaunchDescription([
        Node(
            package='robot_state_publisher',
            executable='robot_state_publisher',
            parameters=[{'robot_description': robot_description}],
        ),
        Node(
            package='controller_manager',
            executable='ros2_control_node',
            parameters=[controllers],
            remappings=[('~/robot_description', '/robot_description')],
            output='screen',
        ),
        Node(
            package='controller_manager',
            executable='spawner',
            arguments=['joint_state_broadcaster'],
        ),
        Node(
            package='controller_manager',
            executable='spawner',
            arguments=['position_controller', '--param-file', controllers],
        ),
        Node(
            package='controller_manager',
            executable='spawner',
            arguments=['trajectory_controller', '--param-file', controllers, '--inactive'],
        ),
    ])
