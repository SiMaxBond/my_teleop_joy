#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joy.hpp"
#include "geometry_msgs/msg/twist.hpp"

using std::placeholders::_1;

class Controleur : public rclcpp::Node
{
public:
  Controleur() : Node("controleur")
  {
    sub_ = create_subscription<sensor_msgs::msg::Joy>(
      "joy", 10, std::bind(&Controleur::joy_callback, this, _1));
    pub_ = create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);

    RCLCPP_INFO(get_logger(), "En attente des messages sur /joy");
  }

private:
  void joy_callback(const sensor_msgs::msg::Joy & msg)
  {
    // Sécurité : éviter un crash si la manette a moins de 2 axes
    if (msg.axes.size() < 2) {
      RCLCPP_WARN_ONCE(get_logger(), "Message /joy avec moins de 2 axes");
      return;
    }

    geometry_msgs::msg::Twist twist;
    twist.linear.x  = 2.0 * msg.axes[1];   // joystick gauche haut/bas
    twist.angular.z = 2.0 * msg.axes[0];   // joystick gauche gauche/droite

    if (!msg.buttons.empty() && msg.buttons[0]) {
      twist.linear.x *= 2.0;               // bouton 0 = turbo
    }

    pub_->publish(twist);
  }

  rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr sub_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<Controleur>());
  rclcpp::shutdown();
  return 0;
}