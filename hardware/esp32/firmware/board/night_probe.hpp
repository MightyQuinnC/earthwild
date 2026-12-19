#pragma once
#include <cstdint>
namespace hw {
enum class NightProbeAction{Resume,ChargerService,KeepSleeping};
inline NightProbeAction nightProbe(std::int64_t now,std::int64_t wake,bool valid,bool plugged,std::int64_t serviceAfter){
 if(!valid||now>=wake||wake-now>28800)return NightProbeAction::Resume;
 return plugged&&now>=serviceAfter?NightProbeAction::ChargerService:NightProbeAction::KeepSleeping;
}
}
