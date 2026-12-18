#include <chrono>
#include <memory>
#include <string>

#include "ament_index_cpp/get_package_share_directory.hpp"
#include "behaviortree_cpp/bt_factory.h"
#include "behaviortree_cpp/loggers/bt_cout_logger.h"
#include "rclcpp/rclcpp.hpp"

#include "lab3_hotel_robot/bt_nodes.hpp"

class HotelBtNode : public rclcpp::Node
{
public:
  HotelBtNode()
  : Node("hotel_bt")
  {
    lab3::RoomParams p;
    p.pillows_present = declare_parameter("pillows_present", p.pillows_present);
    p.sheets_present = declare_parameter("sheets_present", p.sheets_present);
    p.has_stain = declare_parameter("has_stain", p.has_stain);
    p.stain_cleaned_on_attempt = declare_parameter("stain_cleaned_on_attempt", p.stain_cleaned_on_attempt);
    p.season = declare_parameter("season", p.season);
    p.action_time = declare_parameter("action_time", p.action_time);
    const bool verbose = declare_parameter("verbose_tree", false);

    const std::string xml = ament_index_cpp::get_package_share_directory("lab3_hotel_robot") +
      "/trees/clean_room.xml";

    auto logger = get_logger();
    auto log = [logger](const std::string & s) {RCLCPP_INFO(logger, "%s", s.c_str());};

    lab3::registerHotelNodes(factory_, p, log);
    factory_.registerBehaviorTreeFromFile(xml);
    tree_ = factory_.createTree("CleanRoom");
    lab3::fillBlackboard(tree_.rootBlackboard(), p);
    if (verbose) {
      cout_logger_ = std::make_unique<BT::StdCoutLogger>(tree_);
    }

    RCLCPP_INFO(get_logger(), "Дерево завантажено з %s", xml.c_str());
    RCLCPP_INFO(
      get_logger(), "Номер: подушки=%s, простирадла=%s, пляма=%s (виводиться зі спроби %d), сезон=%s",
      p.pillows_present ? "є" : "немає", p.sheets_present ? "є" : "немає",
      p.has_stain ? "є" : "немає", p.stain_cleaned_on_attempt, p.season.c_str());
    BT::printTreeRecursively(tree_.rootNode());

    start_ = std::chrono::steady_clock::now();
    timer_ = create_wall_timer(std::chrono::milliseconds(100), [this]() {tick();});
  }

private:
  void tick()
  {
    ++ticks_;
    const auto status = tree_.tickOnce();
    if (status == BT::NodeStatus::RUNNING) {
      return;
    }
    timer_->cancel();
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start_).count();
    RCLCPP_INFO(
      get_logger(), "Дерево завершилось зі статусом %s: %d тіків, %.1f с, спроб виведення плями: %d",
      BT::toStr(status).c_str(), ticks_, secs, tree_.rootBlackboard()->get<int>("stain_attempts"));
    rclcpp::shutdown();
  }

  BT::BehaviorTreeFactory factory_;
  BT::Tree tree_;
  std::unique_ptr<BT::StdCoutLogger> cout_logger_;
  rclcpp::TimerBase::SharedPtr timer_;
  std::chrono::steady_clock::time_point start_;
  int ticks_ = 0;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<HotelBtNode>());
  rclcpp::shutdown();
  return 0;
}
