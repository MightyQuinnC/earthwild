#!/usr/bin/env python3
"""Check USB-host sleep policy using the pinned IDF monitor when available.
No port/device access. This does not diagnose a particular host USB stall.
"""
from pathlib import Path
import os,subprocess,tempfile
fw=Path(__file__).resolve().parents[1]
assert 'CONFIG_USJ_NO_AUTO_LS_ON_CONNECTION=y' in (fw/'sdkconfig.defaults').read_text()
assert 'CONFIG_PM_ENABLE=y' in (fw/'sdkconfig.defaults').read_text()
assert 'CONFIG_FREERTOS_USE_TICKLESS_IDLE=y' in (fw/'sdkconfig.defaults').read_text()
assert 'cfg.light_sleep_enable=true' in (fw/'runtime/power_mode.cpp').read_text()
assert 'esp_deep_sleep_start()' in (fw/'board/hw_board.cpp').read_text()
active=fw/'build-watch206-sd/sdkconfig'
if active.exists():assert 'CONFIG_USJ_NO_AUTO_LS_ON_CONNECTION=y' in active.read_text()
roots=[Path(os.environ['IDF_PATH'])] if os.environ.get('IDF_PATH') else []
roots.append(Path.home()/'.cache/hearthwild-esp32/esp-idf-v5.5.5')
source=next((p/'components/esp_driver_usb_serial_jtag/src/usb_serial_jtag_connection_monitor.c' for p in roots if (p/'components/esp_driver_usb_serial_jtag/src/usb_serial_jtag_connection_monitor.c').exists()),None)
if source is None:
 print('PASS USB sleep guard configured; battery light/deep sleep retained. SKIP actual IDF monitor harness: SDK source unavailable.')
 raise SystemExit(0)
s=source.read_text()
def body(name):
 start=s.index(name);first=s.index('{',start);depth=1;end=first+1
 while depth:depth+=(s[end]=='{')-(s[end]=='}');end+=1
 return s[first:end]
code=r"""
#include <cassert>
#include <cstdio>
#define IRAM_ATTR
#define USB_SERIAL_JTAG_LL_PHY_DEPENDS_ON_BBPLL 0
#define USB_SERIAL_JTAG_INTR_SOF 1
#define pdMS_TO_TICKS(x) (x)
#define USJ_DISCONNECT_CONFIRM_PERIOD_MS 3
#define ALLOWED_NO_SOF_TICKS pdMS_TO_TICKS(USJ_DISCONNECT_CONFIRM_PERIOD_MS)
#define ESP_RETURN_ON_ERROR(code,...) do{if((code)!=0)return -1;}while(0)
constexpr int ESP_PM_NO_LIGHT_SLEEP=1;
static volatile bool s_usb_serial_jtag_conn_status;
static unsigned remaining_allowed_no_sof_ticks=0;
static int s_usb_serial_jtag_pm_lock=0;
unsigned held=0,acquires=0,releases=0;bool sof=false;
int esp_pm_lock_create(int type,int,const char*,int* out){assert(type==ESP_PM_NO_LIGHT_SLEEP);*out=1;return 0;}
void esp_pm_lock_acquire(int lock){assert(lock==1&&held==0);++held;++acquires;}
void esp_pm_lock_release(int lock){assert(lock==1&&held==1);--held;++releases;}
bool usb_serial_jtag_ll_get_intraw_mask(){return sof;}
void usb_serial_jtag_ll_clr_intsts_mask(int){sof=false;}
int esp_register_freertos_tick_hook(void(*)()){return 0;}
"""+'static void usb_serial_jtag_sof_tick_hook(void)'+body('static void IRAM_ATTR usb_serial_jtag_sof_tick_hook(void)')+'\nint initMonitor()'+body('ESP_SYSTEM_INIT_FN(usb_serial_jtag_conn_status_init')+r"""
void feed(bool connected){sof=connected;usb_serial_jtag_sof_tick_hook();}
int main(){assert(initMonitor()==0);
#if CONFIG_USJ_NO_AUTO_LS_ON_CONNECTION
 assert(held==1); // Safe until the host-detection tolerance expires.
 for(unsigned i=0;i<3;++i){feed(false);assert(held==1);}feed(false);assert(!held&&!s_usb_serial_jtag_conn_status);
 feed(true);assert(held==1&&s_usb_serial_jtag_conn_status);
 for(unsigned i=0;i<1000;++i){feed(true);assert(held==1);}assert(acquires==2&&releases==1);
 for(unsigned i=0;i<4;++i)feed(false);assert(!held&&!s_usb_serial_jtag_conn_status);
 feed(true);assert(held==1);for(unsigned i=0;i<4;++i)feed(false);assert(!held&&acquires==releases);
#else
 for(unsigned i=0;i<1000;++i)feed(true);assert(held==0&&acquires==0&&releases==0);
#endif
}
"""
with tempfile.TemporaryDirectory()as temp:
 p=Path(temp);(p/'monitor.cpp').write_text(code)
 for enabled in [0,1]:
  subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-Wno-unused-variable','-fsanitize=undefined','-DCONFIG_USJ_NO_AUTO_LS_ON_CONNECTION='+str(enabled),str(p/'monitor.cpp'),'-o',str(p/'monitor')],check=True)
  subprocess.run([str(p/'monitor')],check=True)
print('PASS actual IDF USB monitor: host-attached NO_LIGHT_SLEEP lease, no duplicate lease, disconnect/charge-only releases, reconnect reacquires; battery automatic light sleep and overnight deep sleep configuration retained')
