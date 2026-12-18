#ifndef LAB3_CONTROL__JOINT_SIM_HPP_
#define LAB3_CONTROL__JOINT_SIM_HPP_

#include <algorithm>
#include <cmath>
#include <deque>

namespace lab3
{

struct SimParams
{
  double kp = 5.0;
  double period = 0.05;
  double a_max = 0.5;
  double x_target = 0.05;
  double delay_actuation = 0.0;
  double delay_feedback = 0.0;
  bool compensate = false;
};

struct SimSample
{
  double t;
  double x;
  double v;
  double u;
  double x_meas;
  double error;
};

class JointSim
{
public:
  explicit JointSim(const SimParams & p)
  : p_(p),
    n_act_(static_cast<int>(std::lround(p.delay_actuation / p.period))),
    n_fb_(static_cast<int>(std::lround(p.delay_feedback / p.period))),
    cmd_queue_(n_act_, 0.0),
    x_hist_(n_fb_ + 1, 0.0),
    v_hist_(n_fb_ + 1, 0.0) {}

  SimSample step()
  {

    x_hist_.push_back(x_);
    v_hist_.push_back(v_);
    x_hist_.pop_front();
    v_hist_.pop_front();
    const double x_meas = x_hist_.front();
    const double v_meas = v_hist_.front();

    const double dt_loop = p_.delay_actuation + p_.delay_feedback;
    const double x_used = p_.compensate ? x_meas + v_meas * dt_loop : x_meas;
    const double error = p_.x_target - x_used;
    const double u = p_.kp * error;

    cmd_queue_.push_back(u);
    const double u_applied = cmd_queue_.front();
    cmd_queue_.pop_front();

    const double dv_max = p_.a_max * p_.period;
    v_ += std::clamp(u_applied - v_, -dv_max, dv_max);
    x_ += v_ * p_.period;

    SimSample s{t_, x_, v_, u, x_meas, error};
    t_ += p_.period;
    return s;
  }

private:
  SimParams p_;
  int n_act_;
  int n_fb_;
  std::deque<double> cmd_queue_;
  std::deque<double> x_hist_;
  std::deque<double> v_hist_;
  double x_ = 0.0;
  double v_ = 0.0;
  double t_ = 0.0;
};

}

#endif
