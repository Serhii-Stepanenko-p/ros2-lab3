#include <chrono>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"

#include "lab3_hotel_robot/hotel_fsm.hpp"

class HotelFsmNode : public rclcpp::Node
{
public:
  HotelFsmNode()
  : Node("hotel_fsm")
  {
    lab3::RoomParams p;
    p.pillows_present = declare_parameter("pillows_present", p.pillows_present);
    p.sheets_present = declare_parameter("sheets_present", p.sheets_present);
    p.has_stain = declare_parameter("has_stain", p.has_stain);
    p.stain_cleaned_on_attempt = declare_parameter("stain_cleaned_on_attempt", p.stain_cleaned_on_attempt);
    p.season = declare_parameter("season", p.season);
    p.action_time = declare_parameter("action_time", p.action_time);

    RCLCPP_INFO(
      get_logger(), "Номер: подушки=%s, простирадла=%s, пляма=%s (виводиться зі спроби %d), сезон=%s",
      p.pillows_present ? "є" : "немає", p.sheets_present ? "є" : "немає",
      p.has_stain ? "є" : "немає", p.stain_cleaned_on_attempt, p.season.c_str());

    auto logger = get_logger();
    fsm_ = std::make_unique<lab3::HotelRobotFsm>(
      p, [logger](const std::string & s) {RCLCPP_INFO(logger, "%s", s.c_str());}, 0.1);
    fsm_->initiate();

    start_ = std::chrono::steady_clock::now();
    timer_ = create_wall_timer(std::chrono::milliseconds(100), [this]() {tick();});
  }

private:
  void tick()
  {
    ++ticks_;
    fsm_->process_event(lab3::EvTick());
    if (!fsm_->finished) {
      return;
    }
    timer_->cancel();
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start_).count();
    RCLCPP_INFO(
      get_logger(), "Автомат дійшов до кінцевого стану: %d подій, %.1f с, входів у стани: %d, спроб виведення плями: %d",
      ticks_, secs, fsm_->transitions, fsm_->stain_attempt);
    rclcpp::shutdown();
  }

  std::unique_ptr<lab3::HotelRobotFsm> fsm_;
  rclcpp::TimerBase::SharedPtr timer_;
  std::chrono::steady_clock::time_point start_;
  int ticks_ = 0;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<HotelFsmNode>());
  rclcpp::shutdown();
  return 0;
}
