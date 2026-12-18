#ifndef LAB3_HOTEL_ROBOT__BT_NODES_HPP_
#define LAB3_HOTEL_ROBOT__BT_NODES_HPP_

#include <chrono>
#include <string>

#include "behaviortree_cpp/bt_factory.h"
#include "lab3_hotel_robot/room_params.hpp"

namespace lab3
{

using Clock = std::chrono::steady_clock;

class TimedAction : public BT::StatefulActionNode
{
public:
  TimedAction(
    const std::string & name, const BT::NodeConfig & config,
    LogFn log, std::string text, double seconds)
  : BT::StatefulActionNode(name, config), log_(std::move(log)), text_(std::move(text)),
    seconds_(seconds) {}

  static BT::PortsList providedPorts()
  {
    return {BT::InputPort<std::string>("what", "", "уточнення дії")};
  }

  BT::NodeStatus onStart() override
  {
    std::string what;
    getInput("what", what);
    full_text_ = what.empty() ? text_ : text_ + ": " + what;
    log_("[BT] ▶ " + full_text_ + " ...");
    start_ = Clock::now();
    return BT::NodeStatus::RUNNING;
  }

  BT::NodeStatus onRunning() override
  {
    if (std::chrono::duration<double>(Clock::now() - start_).count() < seconds_) {
      return BT::NodeStatus::RUNNING;
    }
    log_("[BT] ✔ " + full_text_);
    return BT::NodeStatus::SUCCESS;
  }

  void onHalted() override {log_("[BT] ■ перервано: " + full_text_);}

private:
  LogFn log_;
  std::string text_;
  std::string full_text_;
  double seconds_;
  Clock::time_point start_;
};

class CleanStain : public BT::StatefulActionNode
{
public:
  CleanStain(
    const std::string & name, const BT::NodeConfig & config,
    LogFn log, RoomParams params)
  : BT::StatefulActionNode(name, config), log_(std::move(log)), p_(std::move(params)) {}

  static BT::PortsList providedPorts()
  {
    return {BT::OutputPort<int>("attempts", "кількість зроблених спроб")};
  }

  BT::NodeStatus onStart() override
  {
    ++attempt_;
    setOutput("attempts", attempt_);
    log_("[BT] ▶ Виведення плями, спроба " + std::to_string(attempt_) + " з " +
      std::to_string(kMaxStainAttempts) + " ...");
    start_ = Clock::now();
    return BT::NodeStatus::RUNNING;
  }

  BT::NodeStatus onRunning() override
  {
    if (std::chrono::duration<double>(Clock::now() - start_).count() < p_.action_time) {
      return BT::NodeStatus::RUNNING;
    }
    if (attempt_ >= p_.stain_cleaned_on_attempt) {
      log_("[BT] ✔ Пляму виведено зі спроби " + std::to_string(attempt_));
      return BT::NodeStatus::SUCCESS;
    }
    log_("[BT] ✘ Пляма лишилась після спроби " + std::to_string(attempt_));
    return BT::NodeStatus::FAILURE;
  }

  void onHalted() override {log_("[BT] ■ виведення плями перервано");}

private:
  LogFn log_;
  RoomParams p_;
  int attempt_ = 0;
  Clock::time_point start_;
};

inline BT::NodeStatus checkFlag(BT::TreeNode & self, const LogFn & log)
{
  bool value = false;
  if (!self.getInput("value", value)) {
    throw BT::RuntimeError("CheckFlag: немає порту value");
  }
  log("[BT] ? " + self.name() + " -> " + (value ? "так" : "ні"));
  return value ? BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE;
}

inline BT::NodeStatus checkSeason(BT::TreeNode & self, const LogFn & log)
{
  std::string season, expected;
  self.getInput("season", season);
  self.getInput("expected", expected);
  log("[BT] ? Сезон " + season + " == " + expected + " ?");
  return season == expected ? BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE;
}

inline void registerHotelNodes(BT::BehaviorTreeFactory & f, const RoomParams & p, const LogFn & log)
{
  const double t = p.action_time;
  f.registerNodeType<TimedAction>("FetchItem", log, std::string("Приношу зі складу"), t);
  f.registerNodeType<TimedAction>("RemoveOldLinen", log, std::string("Знімаю стару білизну"), t);
  f.registerNodeType<TimedAction>("PutSheets", log, std::string("Застеляю свіже простирадло"), t);
  f.registerNodeType<TimedAction>("PutPillowcases", log, std::string("Одягаю нові наволочки"), t);
  f.registerNodeType<TimedAction>("PutBlanket", log, std::string("Кладу ковдру"), t);
  f.registerNodeType<TimedAction>("ReportToStaff", log, std::string("Повідомляю персонал"), t);
  f.registerNodeType<TimedAction>("ReportDone", log, std::string("Номер прибрано, звіт надіслано"), t);
  f.registerNodeType<CleanStain>("CleanStain", log, p);

  f.registerSimpleCondition(
    "CheckFlag", [log](BT::TreeNode & self) {return checkFlag(self, log);},
    {BT::InputPort<bool>("value")});
  f.registerSimpleCondition(
    "IsSeason", [log](BT::TreeNode & self) {return checkSeason(self, log);},
    {BT::InputPort<std::string>("season"), BT::InputPort<std::string>("expected")});
}

inline void fillBlackboard(const BT::Blackboard::Ptr & bb, const RoomParams & p)
{
  bb->set("pillows_present", p.pillows_present);
  bb->set("sheets_present", p.sheets_present);
  bb->set("has_stain", p.has_stain);
  bb->set("season", p.season);
  bb->set("stain_attempts", 0);
}

}

#endif
