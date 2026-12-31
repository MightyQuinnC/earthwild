#pragma once
#include "step_inbox.hpp"
#include <atomic>
#include <cstdint>
namespace hw {
// No save data. Network operations own transitions; motion reads timestamps.
class UpdateActivity {
 std::atomic<bool> paused_{false};
 std::atomic<std::uint64_t> cutoffUs_{0};
 StepInbox* steps_=nullptr; // Bind once before network workers start.
public:
 void bind(StepInbox& steps){steps_=&steps;steps.setPaused(paused());}
 void begin(std::uint64_t now){if(steps_)steps_->setPaused(true);paused_=true;cutoffUs_=now;}
 void finish(std::uint64_t now,bool ready=false){if(!paused())return;cutoffUs_=now;if(!ready){if(steps_)steps_->setPaused(false);paused_=false;}}
 bool paused()const{return paused_.load();}
 std::uint64_t cutoffUs()const{return cutoffUs_.load();}
 bool acceptsSample(std::uint64_t acquiredUs)const{return !paused()&&acquiredUs>cutoffUs();}
};
}
