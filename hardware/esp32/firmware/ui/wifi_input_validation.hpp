#pragma once
#include "../runtime/wifi_profiles.hpp"
namespace hw {
// Blank is valid for a genuine open network or reuse of a saved secret. A
// newly discovered secured network must not accidentally become an open one.
inline const char* wifiInputPasswordError(const char* password,bool required){
  if(!password||(required&&!password[0]))return "Enter this network's Wi-Fi password.";
  if(wifiPersonalPassword(password))return nullptr;
  return std::strlen(password)==64?"64-digit keys need only 0-9 and A-F.":"Use 8-63 characters or 64 hex digits.";
}
}
