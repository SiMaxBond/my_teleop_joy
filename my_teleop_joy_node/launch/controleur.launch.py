from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        # 1. Simulateur turtlesim
        Node(
            package='turtlesim',
            executable='turtlesim_node',
            name='turtlesim',
            output='screen',
        ),

        # 2. Lecture de la manette
        Node(
            package='joy_linux',
            executable='joy_linux_node',
            name='joy_linux_node',
            output='screen',
            parameters=[{
                'dev': '/dev/input/js0',
                'deadzone': 0.05,
                'autorepeat_rate': 20.0,
            }],
        ),

        # 3. Ton nœud : /joy -> /turtle1/cmd_vel
        Node(
            package='my_teleop_joy_node',
            executable='controleur',
            name='controleur',
            output='screen',
        ),
    ])