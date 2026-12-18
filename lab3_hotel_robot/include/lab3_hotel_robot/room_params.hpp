#ifndef LAB3_HOTEL_ROBOT__ROOM_PARAMS_HPP_
#define LAB3_HOTEL_ROBOT__ROOM_PARAMS_HPP_

#include <functional>
#include <string>

namespace lab3
{

struct RoomParams
{
  bool pillows_present = false;
  bool sheets_present = true;
  bool has_stain = true;
  int stain_cleaned_on_attempt = 2;
  std::string season = "winter";
  double action_time = 0.5;
};

constexpr int kMaxStainAttempts = 3;

using LogFn = std::function<void(const std::string &)>;

}

#endif
