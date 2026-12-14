#pragma once
#include <cstdint>
namespace hw {
// Volatile session only: never persist a Bluetooth ON flag into player saves.
struct LinkSession {
 enum class Phase:unsigned char { Off, Searching, Interacting };
 Phase phase=Phase::Off;std::uint64_t startedMs=0;
 bool active()const{return phase!=Phase::Off;}
 void begin(std::uint64_t now){phase=Phase::Searching;startedMs=now;}
 void interacting(){if(active())phase=Phase::Interacting;}
 void complete(){phase=Phase::Off;startedMs=0;}
 bool expired(std::uint64_t now)const{return phase==Phase::Searching&&now-startedMs>=120000;}
};
}
