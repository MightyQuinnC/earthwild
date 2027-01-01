"""Run real BSP startup and pinned constructors/cleanup with host fault injection.

Hardware I/O is fake; controller constructors and their failure destructors
are extracted from the exact pinned sources used by the firmware build.
No watch, serial port, network, card or player save is accessed.
"""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

fw = Path(__file__).resolve().parents[1]
bsp = fw / 'vendor/waveshare__esp32_s3_touch_amoled_2_06/esp32_s3_touch_amoled_2_06.c'
cst = fw / 'managed_components/espressif__esp_lcd_touch_cst816s/esp_lcd_touch_cst816s.c'
ft = fw / 'managed_components/espressif__esp_lcd_touch_ft5x06/esp_lcd_touch_ft5x06.c'


def function(path, name):
    text = path.read_text()
    match = re.search(r'(?:static\s+)?esp_err_t\s+' + name + r'\([^;{}]*\)\s*\{', text, re.S)
    assert match, (path, name)
    start, end, depth = match.start(), match.end(), 1
    while depth:
        depth += (text[end] == '{') - (text[end] == '}')
        end += 1
    return text[start:end] + '\n'


prefix = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
typedef int esp_err_t;
enum { ESP_OK=0, ESP_ERR_INVALID_ARG=1, ESP_ERR_NOT_FOUND=2,
       ESP_ERR_INVALID_STATE=3, ESP_ERR_NO_MEM=4, ESP_ERR_TIMEOUT=5 };
enum { GPIO_NUM_NC=-1, GPIO_MODE_OUTPUT=1, GPIO_MODE_INPUT=2,
       GPIO_INTR_POSEDGE=1, GPIO_INTR_NEGEDGE=2, BSP_LCD_TOUCH_RST=9,
       BSP_LCD_TOUCH_INT=38, BSP_LCD_H_RES=410, BSP_LCD_V_RES=502,
       CONFIG_BSP_I2C_CLK_SPEED_HZ=100000, portMUX_FREE_VAL=0, MALLOC_CAP_DEFAULT=0 };
#define BIT64(n) (UINT64_C(1)<<(n))
#define pdMS_TO_TICKS(n) (n)
#define ESP_RETURN_ON_FALSE(c,e,...) do {if(!(c))return(e);}while(0)
#define ESP_RETURN_ON_ERROR(x,...) do {esp_err_t check=(x);if(check!=ESP_OK)return check;}while(0)
#define ESP_GOTO_ON_FALSE(c,e,label,...) do {if(!(c)){ret=(e);goto label;}}while(0)
#define ESP_GOTO_ON_ERROR(x,label,...) do {esp_err_t check=(x);if(check!=ESP_OK){ret=check;goto label;}}while(0)
static void log_message(const char* tag,const char* format,...){(void)tag;(void)format;}
#define ESP_LOGI(...) log_message(__VA_ARGS__)
#define ESP_LOGW(...) log_message(__VA_ARGS__)
#define ESP_LOGE(...) log_message(__VA_ARGS__)
static const char* TAG="touch-test";
static const char* esp_err_to_name(esp_err_t e){(void)e;return "injected";}
typedef struct FakeIO {unsigned address;}* esp_lcd_panel_io_handle_t;
typedef void* i2c_master_bus_handle_t;
static i2c_master_bus_handle_t i2c_handle=(void*)1;
typedef struct {unsigned dev_addr,scl_speed_hz;} esp_lcd_panel_io_i2c_config_t;
#define ESP_LCD_TOUCH_IO_I2C_CST816S_CONFIG() {.dev_addr=0x15,.scl_speed_hz=100000}
#define ESP_LCD_TOUCH_IO_I2C_FT5x06_CONFIG() {.dev_addr=0x38,.scl_speed_hz=100000}
typedef struct {int unused;} bsp_touch_config_t;
typedef struct esp_lcd_touch_t esp_lcd_touch_t;
typedef struct esp_lcd_touch_t* esp_lcd_touch_handle_t;
typedef struct {
 int x_max,y_max,rst_gpio_num,int_gpio_num;
 struct {int reset,interrupt;} levels;
 struct {int swap_xy,mirror_x,mirror_y;} flags;
 void (*interrupt_callback)(esp_lcd_touch_handle_t);
} esp_lcd_touch_config_t;
struct esp_lcd_touch_t {
 esp_lcd_panel_io_handle_t io;
 esp_err_t (*read_data)(esp_lcd_touch_handle_t);
 bool (*get_xy)(esp_lcd_touch_handle_t,uint16_t*,uint16_t*,uint16_t*,uint8_t*,uint8_t);
 esp_err_t (*get_track_id)(esp_lcd_touch_handle_t,uint8_t*,uint8_t);
 esp_err_t (*del)(esp_lcd_touch_handle_t);
 struct {struct {int owner;} lock;} data;
 esp_lcd_touch_config_t config;
};
typedef struct {int mode,intr_type;uint64_t pin_bit_mask;} gpio_config_t;
static esp_err_t probes[3][2],initializations[3][2],io_errors[3][2];
static unsigned resets,probe_count,io_allocs,io_frees,driver_allocs,driver_frees;
static unsigned gpio_cleans,delays,delay_total,bus_calls;
static bool fail_driver_alloc;
static esp_err_t bus_error,gpio_error;
static unsigned index_for(unsigned address){assert(address==0x15||address==0x38);return address==0x15?0:1;}
static esp_err_t bsp_i2c_init(void){++bus_calls;return bus_error;}
static esp_err_t gpio_set_direction(int pin,int mode){assert(pin==9&&mode==GPIO_MODE_OUTPUT);return gpio_error;}
static esp_err_t gpio_set_level(int pin,int level){assert(pin==9);if(!level)++resets;assert(resets<=3);return ESP_OK;}
static void vTaskDelay(unsigned ticks){assert(ticks==20||ticks==120);++delays;delay_total+=ticks;}
static esp_err_t gpio_config(const gpio_config_t* cfg){assert(cfg->mode==GPIO_MODE_INPUT&&cfg->pin_bit_mask==BIT64(38));return ESP_OK;}
static void gpio_reset_pin(int pin){assert(pin==38);++gpio_cleans;}
static void gpio_isr_handler_remove(int pin){assert(pin==38);}
static void esp_lcd_touch_register_interrupt_callback(esp_lcd_touch_handle_t t,void(*cb)(esp_lcd_touch_handle_t)){(void)t;(void)cb;}
static esp_err_t i2c_master_probe(i2c_master_bus_handle_t bus,unsigned address,unsigned timeout){assert(bus==i2c_handle&&timeout==100&&resets>=1&&resets<=3);++probe_count;return probes[resets-1][index_for(address)];}
static esp_err_t esp_lcd_new_panel_io_i2c(i2c_master_bus_handle_t bus,const esp_lcd_panel_io_i2c_config_t* cfg,esp_lcd_panel_io_handle_t* out){
 assert(bus==i2c_handle&&cfg->scl_speed_hz==100000);esp_err_t e=io_errors[resets-1][index_for(cfg->dev_addr)];if(e)return e;
 *out=malloc(sizeof(**out));assert(*out);(*out)->address=cfg->dev_addr;++io_allocs;return ESP_OK;
}
static esp_err_t esp_lcd_panel_io_del(esp_lcd_panel_io_handle_t io){assert(io);free(io);++io_frees;assert(io_frees<=io_allocs);return ESP_OK;}
static void* tracked_calloc(size_t count,size_t size){if(fail_driver_alloc){fail_driver_alloc=false;return NULL;}void* p=calloc(count,size);assert(p);++driver_allocs;return p;}
static void* heap_caps_calloc(size_t count,size_t size,int caps){(void)caps;return tracked_calloc(count,size);}
static void tracked_free(void* p){assert(p);free(p);++driver_frees;assert(driver_frees<=driver_allocs);}
static esp_err_t dummy_read(esp_lcd_touch_handle_t t){(void)t;return ESP_OK;}
static bool dummy_xy(esp_lcd_touch_handle_t t,uint16_t* x,uint16_t* y,uint16_t* s,uint8_t* n,uint8_t m){(void)t;(void)x;(void)y;(void)s;(void)n;(void)m;return false;}
static esp_err_t dummy_track(esp_lcd_touch_handle_t t,uint8_t* id,uint8_t n){(void)t;(void)id;(void)n;return ESP_OK;}
#define esp_lcd_touch_cst816s_read_data dummy_read
#define esp_lcd_touch_ft5x06_read_data dummy_read
#define esp_lcd_touch_cst816s_get_xy dummy_xy
#define esp_lcd_touch_ft5x06_get_xy dummy_xy
#define esp_lcd_touch_ft5x06_get_track_id dummy_track
static esp_err_t touch_cst816s_reset(esp_lcd_touch_handle_t t){assert(t->config.rst_gpio_num==GPIO_NUM_NC);return ESP_OK;}
static esp_err_t touch_ft5x06_reset(esp_lcd_touch_handle_t t){assert(t->config.rst_gpio_num==GPIO_NUM_NC);return ESP_OK;}
static esp_err_t touch_cst816s_read_id(esp_lcd_touch_handle_t t){assert(t->io->address==0x15);return initializations[resets-1][0];}
static esp_err_t touch_ft5x06_init(esp_lcd_touch_handle_t t){assert(t->io->address==0x38);return initializations[resets-1][1];}
#define calloc tracked_calloc
#define free tracked_free
'''

constructors = (
    function(cst, 'esp_lcd_touch_cst816s_del')
    + function(cst, 'esp_lcd_touch_new_i2c_cst816s')
    + function(ft, 'esp_lcd_touch_ft5x06_del')
    + function(ft, 'esp_lcd_touch_new_i2c_ft5x06')
    + '\n#undef calloc\n#undef free\n'
)

scenarios = r'''
static void clear_faults(void){
 assert(io_allocs==io_frees&&driver_allocs==driver_frees);
 memset(probes,0,sizeof(probes));memset(initializations,0,sizeof(initializations));memset(io_errors,0,sizeof(io_errors));
 for(unsigned a=0;a<3;++a)for(unsigned c=0;c<2;++c)probes[a][c]=ESP_ERR_NOT_FOUND;
 resets=probe_count=io_allocs=io_frees=driver_allocs=driver_frees=gpio_cleans=delays=delay_total=bus_calls=0;
 bus_error=gpio_error=ESP_OK;fail_driver_alloc=false;
}
static void finish(esp_lcd_touch_handle_t touch,unsigned expected_address){
 assert(touch&&touch->io->address==expected_address&&io_allocs==io_frees+1&&driver_allocs==driver_frees+1);
 esp_lcd_panel_io_handle_t io=touch->io;assert(touch->del(touch)==ESP_OK);assert(esp_lcd_panel_io_del(io)==ESP_OK);
 assert(io_allocs==io_frees&&driver_allocs==driver_frees);
}
int main(void){
 esp_lcd_touch_handle_t touch=(void*)1;
 clear_faults();assert(bsp_touch_new(NULL,NULL)==ESP_ERR_INVALID_ARG&&!bus_calls&&!resets);
 clear_faults();bus_error=ESP_ERR_INVALID_STATE;assert(bsp_touch_new(NULL,&touch)==bus_error&&!touch&&!resets);
 clear_faults();gpio_error=ESP_ERR_INVALID_STATE;assert(bsp_touch_new(NULL,&touch)==gpio_error&&!touch&&!probe_count);
 clear_faults();probes[0][0]=ESP_OK;assert(bsp_touch_new(NULL,&touch)==ESP_OK&&resets==1&&probe_count==1);finish(touch,0x15);
 clear_faults();probes[0][1]=ESP_OK;assert(bsp_touch_new(NULL,&touch)==ESP_OK&&resets==1&&probe_count==2);finish(touch,0x38);
 // Observed sequence: a 0x15 ACK followed by CST ID failure must not prevent
 // the actual FT6146 at 0x38 from starting in the SAME boot attempt.
 clear_faults();probes[0][0]=probes[0][1]=ESP_OK;initializations[0][0]=ESP_ERR_INVALID_STATE;
 assert(bsp_touch_new(NULL,&touch)==ESP_OK&&resets==1&&probe_count==2&&io_frees==1&&driver_frees==1&&gpio_cleans==1);finish(touch,0x38);
 clear_faults();probes[0][1]=probes[1][1]=ESP_OK;initializations[0][1]=ESP_ERR_TIMEOUT;
 assert(bsp_touch_new(NULL,&touch)==ESP_OK&&resets==2&&io_frees==1&&driver_frees==1);finish(touch,0x38);
 clear_faults();probes[0][0]=ESP_ERR_TIMEOUT;probes[0][1]=ESP_ERR_INVALID_STATE;probes[1][1]=ESP_OK;
 assert(bsp_touch_new(NULL,&touch)==ESP_OK&&resets==2&&probe_count==4);finish(touch,0x38);
 clear_faults();assert(bsp_touch_new(NULL,&touch)==ESP_ERR_NOT_FOUND&&!touch&&resets==3&&probe_count==6&&delays==6&&delay_total==420&&!io_allocs&&!driver_allocs);
 clear_faults();for(unsigned a=0;a<3;++a){probes[a][0]=probes[a][1]=ESP_OK;initializations[a][0]=ESP_ERR_INVALID_STATE;initializations[a][1]=ESP_ERR_TIMEOUT;}
 assert(bsp_touch_new(NULL,&touch)==ESP_ERR_TIMEOUT&&!touch&&resets==3&&io_allocs==6&&io_frees==6&&driver_allocs==6&&driver_frees==6&&gpio_cleans==6);
 clear_faults();probes[0][0]=ESP_OK;fail_driver_alloc=true;
 assert(bsp_touch_new(NULL,&touch)==ESP_ERR_NO_MEM&&!touch&&resets==1&&probe_count==1&&io_allocs==1&&io_frees==1&&!driver_allocs);
 clear_faults();probes[0][1]=ESP_OK;io_errors[0][1]=ESP_ERR_NO_MEM;
 assert(bsp_touch_new(NULL,&touch)==ESP_ERR_NO_MEM&&!touch&&resets==1&&!io_allocs&&!driver_allocs);
 clear_faults();puts("PASS 12 real BSP/pinned-constructor scenarios: both controller models, rejected-CST-to-FT fallback, transient ID/init/probe recovery, three-reset bound, 420ms reset budget, partial GPIO/driver/IO cleanup, OOM fast-fail, invalid inputs and zero leaked handles");
 return 0;
}
'''

with tempfile.TemporaryDirectory(prefix='earthwild-touch-startup-') as directory:
    output = Path(directory)
    source = output / 'test.c'
    source.write_text(prefix + constructors + function(bsp, 'bsp_touch_new') + scenarios)
    sanitizers = 'address,undefined' if '--asan' in sys.argv[1:] else 'undefined'
    subprocess.run(['clang', '-std=c11', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=' + sanitizers, '-fno-omit-frame-pointer',
                    str(source), '-o', str(output / 'test')], check=True)
    subprocess.run([str(output / 'test')], check=True)
