"""Drive actual BOOT request/worker dispatch bodies with delayed codec setup."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];source=(root/'voice/hw_voice.cpp').read_text()
def take(name):
 start=source.index(name);first=source.index('{',start);depth=1;end=first+1
 while depth:depth+=(source[end]=='{')-(source[end]=='}');end+=1
 return source[start:end]
header=(root/'voice/hw_voice.h').read_text().replace('#pragma once','').replace('#include "esp_err.h"','using esp_err_t=int;')
code='''#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>
'''+header+'''
#define portENTER_CRITICAL(...) ((void)0)
#define portEXIT_CRITICAL(...) ((void)0)
#define ESP_LOGI(...) ((void)0)
[[maybe_unused]] constexpr const char* TAG="test";int state_lock=0,worker=1;
enum class Request{Idle,Starting,Hold,Finish,Cancel};Request request=Request::Idle;
uint32_t generation=0;bool has_result=false;hw_voice_status_t status{};hw_voice_result_t pending_result{};
unsigned notifications=0,codecCalls=0,reads=0,sessions=0;int inject=0;bool capture=false,requested=false;
void xTaskNotifyGive(int){++notifications;}
void message(char* out,const char* text){std::snprintf(out,120,"%s",text);}
namespace hw {void audio_request_listening(bool yes){requested=yes;}bool audio_capture_active(){return capture;}
void audio_set_listening(bool yes){++codecCalls;requested=yes;capture=yes&&inject!=3;if(yes&&inject==1)hw_voice_finish();if(yes&&inject==2)hw_voice_cancel();}}
'''+take('Request current(')+'''
void run_session(uint32_t token,uint32_t id){++sessions;if(current(token)==Request::Hold){assert(capture&&requested);++reads;hw_voice_finish();}hw::audio_set_listening(false);assert(!capture);if(generation==token&&(request==Request::Finish||request==Request::Cancel)){pending_result={};pending_result.session_id=id;pending_result.canceled=request==Request::Cancel;pending_result.recognized=!pending_result.canceled&&reads;has_result=true;request=Request::Idle;status.listening=status.finishing=false;}}
'''+ '\n'.join(take(x)for x in ['void service_request()', 'extern "C" bool hw_voice_start(', 'extern "C" void hw_voice_finish(', 'extern "C" void hw_voice_cancel(', 'extern "C" bool hw_voice_quiescent(', 'extern "C" bool hw_voice_poll('])+'''
int main(){status.initialized=status.available=true;assert(hw_voice_quiescent()&&!hw_voice_start(0));
 for(unsigned i=0;i<1000;++i){const auto calls=codecCalls;reads=0;inject=i%5==2?1:i%5==3?2:0;assert(hw_voice_start(i+1)&&request==Request::Starting&&!status.listening&&!hw_voice_quiescent()&&codecCalls==calls);assert(!hw_voice_start(i+2));if(i%5==0)hw_voice_finish();if(i%5==1)hw_voice_cancel();assert(codecCalls==calls);service_request();assert(hw_voice_quiescent()&&!capture&&!requested&&request==Request::Idle);hw_voice_result_t result{};assert(hw_voice_poll(&result)&&result.session_id==i+1&&!hw_voice_poll(&result));if(i%5!=4)assert(reads==0);else assert(reads==1);if(i%5==1||i%5==3)assert(result.canceled&&!result.recognized);}
 inject=3;assert(hw_voice_start(1500));service_request();assert(hw_voice_quiescent()&&!capture&&!requested);hw_voice_result_t failed{};assert(hw_voice_poll(&failed)&&failed.session_id==1500&&!failed.recognized&&std::strstr(failed.message,"microphone"));
 status.available=false;assert(!hw_voice_start(2000));const auto before=sessions;service_request();assert(sessions==before);puts("PASS 1000 actual async BOOT requests: no codec operation on start/release/cancel, release-before-open and cancel-during-open close cleanly, one session result, microphone-open failure, readiness/power gate and no stale/missing requests");}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
