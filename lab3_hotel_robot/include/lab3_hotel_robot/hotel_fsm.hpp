#ifndef LAB3_HOTEL_ROBOT__HOTEL_FSM_HPP_
#define LAB3_HOTEL_ROBOT__HOTEL_FSM_HPP_

#include <string>

#include <boost/mpl/list.hpp>
#include <boost/statechart/custom_reaction.hpp>
#include <boost/statechart/event.hpp>
#include <boost/statechart/state.hpp>
#include <boost/statechart/state_machine.hpp>

#include "lab3_hotel_robot/room_params.hpp"

namespace lab3
{
namespace sc = boost::statechart;

struct EvTick : sc::event<EvTick> {};

struct CheckingSupplies;

struct HotelRobotFsm : sc::state_machine<HotelRobotFsm, CheckingSupplies>
{
  HotelRobotFsm(RoomParams params, LogFn log, double tick_period)
  : p(std::move(params)), log(std::move(log)),
    ticks_per_action(static_cast<int>(p.action_time / tick_period + 0.5)) {}

  bool work_done() {return ++ticks_in_state >= ticks_per_action;}

  void enter(const std::string & state_name)
  {
    ticks_in_state = 0;
    ++transitions;
    log("[FSM] → стан " + state_name);
  }

  RoomParams p;
  LogFn log;
  int ticks_per_action;
  int ticks_in_state = 0;
  int stain_attempt = 0;
  int transitions = 0;
  bool finished = false;
};

#define LAB3_STATE(Name, Title) \
  struct Name : sc::state<Name, HotelRobotFsm> \
  { \
    using reactions = sc::custom_reaction<EvTick>; \
    explicit Name(my_context ctx) : my_base(ctx) {on_entry(Title);} \
    void on_entry(const char * title); \
    sc::result react(const EvTick &); \
  };

LAB3_STATE(CheckingSupplies, "ПеревіркаПодушокІПростирадл")
LAB3_STATE(FetchingPillows, "ПринесенняПодушок")
LAB3_STATE(FetchingSheets, "ПринесенняПростирадл")
LAB3_STATE(RemovingOldLinen, "ЗняттяСтароїБілизни")
LAB3_STATE(InspectingStain, "ПошукПлями")
LAB3_STATE(CleaningStain, "ВиведенняПлями")
LAB3_STATE(ReportingToStaff, "ПовідомленняПерсоналу")
LAB3_STATE(PuttingSheets, "ЗастиланняПростирадла")
LAB3_STATE(PuttingPillowcases, "ОдяганняНаволочок")
LAB3_STATE(PuttingBlanket, "ВибірТаУкладанняКовдри")
LAB3_STATE(Done, "ПрибиранняЗавершено")
#undef LAB3_STATE

inline void CheckingSupplies::on_entry(const char * t) {outermost_context().enter(t);}
inline sc::result CheckingSupplies::react(const EvTick &)
{
  auto & m = outermost_context();
  if (!m.p.pillows_present) {return transit<FetchingPillows>();}
  if (!m.p.sheets_present) {return transit<FetchingSheets>();}
  m.log("[FSM]   подушки і простирадла на місці");
  return transit<RemovingOldLinen>();
}

inline void FetchingPillows::on_entry(const char * t) {outermost_context().enter(t);}
inline sc::result FetchingPillows::react(const EvTick &)
{
  auto & m = outermost_context();
  if (!m.work_done()) {return discard_event();}
  m.p.pillows_present = true;
  m.log("[FSM]   подушки принесено зі складу");
  return transit<CheckingSupplies>();
}

inline void FetchingSheets::on_entry(const char * t) {outermost_context().enter(t);}
inline sc::result FetchingSheets::react(const EvTick &)
{
  auto & m = outermost_context();
  if (!m.work_done()) {return discard_event();}
  m.p.sheets_present = true;
  m.log("[FSM]   простирадла принесено зі складу");
  return transit<CheckingSupplies>();
}

inline void RemovingOldLinen::on_entry(const char * t) {outermost_context().enter(t);}
inline sc::result RemovingOldLinen::react(const EvTick &)
{
  if (!outermost_context().work_done()) {return discard_event();}
  return transit<InspectingStain>();
}

inline void InspectingStain::on_entry(const char * t) {outermost_context().enter(t);}
inline sc::result InspectingStain::react(const EvTick &)
{
  auto & m = outermost_context();
  if (!m.work_done()) {return discard_event();}
  if (m.p.has_stain) {
    m.log("[FSM]   на ліжку знайдено пляму");
    return transit<CleaningStain>();
  }
  m.log("[FSM]   плям немає");
  return transit<PuttingSheets>();
}

inline void CleaningStain::on_entry(const char * t)
{
  auto & m = outermost_context();
  ++m.stain_attempt;
  m.enter(std::string(t) + " (спроба " + std::to_string(m.stain_attempt) + " з " +
    std::to_string(kMaxStainAttempts) + ")");
}
inline sc::result CleaningStain::react(const EvTick &)
{
  auto & m = outermost_context();
  if (!m.work_done()) {return discard_event();}
  if (m.stain_attempt >= m.p.stain_cleaned_on_attempt) {
    m.log("[FSM]   пляму виведено");
    return transit<PuttingSheets>();
  }
  m.log("[FSM]   пляма лишилась");
  if (m.stain_attempt < kMaxStainAttempts) {
    return transit<CleaningStain>();
  }
  return transit<ReportingToStaff>();
}

inline void ReportingToStaff::on_entry(const char * t) {outermost_context().enter(t);}
inline sc::result ReportingToStaff::react(const EvTick &)
{
  auto & m = outermost_context();
  if (!m.work_done()) {return discard_event();}
  m.log("[FSM]   персонал повідомлено: пляму не вдалося вивести за 3 спроби");
  return transit<PuttingSheets>();
}

inline void PuttingSheets::on_entry(const char * t) {outermost_context().enter(t);}
inline sc::result PuttingSheets::react(const EvTick &)
{
  if (!outermost_context().work_done()) {return discard_event();}
  return transit<PuttingPillowcases>();
}

inline void PuttingPillowcases::on_entry(const char * t) {outermost_context().enter(t);}
inline sc::result PuttingPillowcases::react(const EvTick &)
{
  if (!outermost_context().work_done()) {return discard_event();}
  return transit<PuttingBlanket>();
}

inline void PuttingBlanket::on_entry(const char * t)
{
  auto & m = outermost_context();
  m.enter(t);
  m.log(std::string("[FSM]   сезон ") + m.p.season + " -> " +
    (m.p.season == "winter" ? "тепла зимова ковдра" : "легка літня ковдра"));
}
inline sc::result PuttingBlanket::react(const EvTick &)
{
  if (!outermost_context().work_done()) {return discard_event();}
  return transit<Done>();
}

inline void Done::on_entry(const char * t)
{
  auto & m = outermost_context();
  m.enter(t);
  m.finished = true;
}
inline sc::result Done::react(const EvTick &) {return discard_event();}

}

#endif
