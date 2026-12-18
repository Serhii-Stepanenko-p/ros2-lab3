#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64_multi_array.hpp"

#include "lab3_control/joint_sim.hpp"

class PControllerSim : public rclcpp::Node
{
public:
  PControllerSim()
  : Node("p_controller_sim")
  {
    p_.kp = num_param("kp", p_.kp);
    p_.period = num_param("period", p_.period);
    p_.a_max = num_param("a_max", p_.a_max);
    p_.x_target = num_param("x_target", p_.x_target);
    p_.delay_actuation = num_param("delay_actuation", p_.delay_actuation);
    p_.delay_feedback = num_param("delay_feedback", p_.delay_feedback);
    p_.compensate = declare_parameter("compensate", p_.compensate);
    duration_ = num_param("duration", 8.0);
    const auto out_dir = declare_parameter<std::string>("output_dir", "/ros2_ws/results");
    auto label = declare_parameter<std::string>("label", "");

    if (label.empty()) {
      char buf[128];
      std::snprintf(
        buf, sizeof(buf), "kp%g_T%.0fms_dloop%.0fms_%s", p_.kp, p_.period * 1000,
        (p_.delay_actuation + p_.delay_feedback) * 1000, p_.compensate ? "comp" : "nocomp");
      label = buf;
    }
    std::filesystem::create_directories(out_dir);
    csv_path_ = out_dir + "/" + label + ".csv";

    sim_ = std::make_unique<lab3::JointSim>(p_);
    pub_ = create_publisher<std_msgs::msg::Float64MultiArray>("joint_sim/state", 10);

    RCLCPP_INFO(
      get_logger(),
      "Kp=%.2f, T=%.0f мс, a_max=%.2f рад/с², ціль=%.3f рад, Δt_act=%.0f мс, Δt_fb=%.0f мс, "
      "Δt_loop=%.0f мс, компенсація: %s",
      p_.kp, p_.period * 1000, p_.a_max, p_.x_target, p_.delay_actuation * 1000,
      p_.delay_feedback * 1000, (p_.delay_actuation + p_.delay_feedback) * 1000,
      p_.compensate ? "УВІМК" : "вимк");

    timer_ = create_wall_timer(
      std::chrono::microseconds(static_cast<int64_t>(p_.period * 1e6)), [this]() {step();});
  }

private:

  double num_param(const std::string & name, double def)
  {
    rcl_interfaces::msg::ParameterDescriptor d;
    d.dynamic_typing = true;
    const auto v = declare_parameter(name, rclcpp::ParameterValue(def), d);
    if (v.get_type() == rclcpp::ParameterType::PARAMETER_INTEGER) {
      return static_cast<double>(v.get<int64_t>());
    }
    return v.get<double>();
  }

  void step()
  {
    const auto s = sim_->step();
    samples_.push_back(s);

    std_msgs::msg::Float64MultiArray msg;
    msg.data = {s.t, s.x, s.v, s.u, s.x_meas, s.error};
    pub_->publish(msg);

    if (samples_.size() % static_cast<size_t>(std::max(1.0, 0.5 / p_.period)) == 0) {
      RCLCPP_INFO(get_logger(), "t=%5.2f c  x=%+.4f рад  v=%+.4f рад/с  u=%+.4f", s.t, s.x, s.v, s.u);
    }
    if (s.t + p_.period >= duration_) {
      finish();
    }
  }

  void finish()
  {
    timer_->cancel();

    std::ofstream f(csv_path_);
    f << "t,x,v,u,x_meas,error\n";
    for (const auto & s : samples_) {
      f << s.t << "," << s.x << "," << s.v << "," << s.u << "," << s.x_meas << "," << s.error << "\n";
    }

    double x_max = -1e9;
    for (const auto & s : samples_) {x_max = std::max(x_max, s.x);}

    const size_t tail = std::min(samples_.size(), static_cast<size_t>(2.0 / p_.period));
    double lo = 1e9, hi = -1e9;
    for (size_t i = samples_.size() - tail; i < samples_.size(); ++i) {
      lo = std::min(lo, samples_[i].x);
      hi = std::max(hi, samples_[i].x);
    }
    const double overshoot = 100.0 * (x_max - p_.x_target) / p_.x_target;
    const double amp = (hi - lo) / 2.0;

    RCLCPP_INFO(get_logger(), "===== Результат =====");
    RCLCPP_INFO(get_logger(), "Максимальне положення: %.4f рад", x_max);
    RCLCPP_INFO(get_logger(), "Перерегулювання: %.0f %%", std::max(0.0, overshoot));
    RCLCPP_INFO(
      get_logger(), "Амплітуда коливань за останні 2 с: %.4f рад -> %s", amp,
      amp > 0.005 ? "НЕЗАТУХАЮЧІ АВТОКОЛИВАННЯ" : "коливання затухли");
    RCLCPP_INFO(get_logger(), "Кінцеве положення: %.4f рад", samples_.back().x);
    RCLCPP_INFO(get_logger(), "CSV збережено: %s", csv_path_.c_str());
    rclcpp::shutdown();
  }

  lab3::SimParams p_;
  double duration_;
  std::string csv_path_;
  std::unique_ptr<lab3::JointSim> sim_;
  std::vector<lab3::SimSample> samples_;
  rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<PControllerSim>());
  rclcpp::shutdown();
  return 0;
}
