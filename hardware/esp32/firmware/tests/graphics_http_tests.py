"""Run the actual artwork HTTP fetcher against a persistent-connection fake."""
from pathlib import Path
import subprocess,tempfile
fw=Path(__file__).resolve().parents[1];src=(fw/'runtime/network.cpp').read_text();start=src.index('struct GraphicsFetch:');end=src.index('\n};',start)+3
def take(name):
 a=src.index(name);b=src.index('{',a);depth=1;c=b+1
 while depth:depth+=(src[c]=='{')-(src[c]=='}');c+=1
 return src[a:c]
code=r'''
#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <string>
namespace graphics {struct Entry {unsigned size;unsigned char sha[32];};struct Sink{virtual ~Sink()=default;virtual bool write(const void*,unsigned)=0;};struct Fetch{virtual ~Fetch()=default;virtual bool fetch(const Entry&,Sink&)=0;};std::string hex(const unsigned char*){return "hash";}}
std::string graphicsBase(){return "https://example.invalid/graphics/";}
struct Client{unsigned received=0;};using esp_http_client_handle_t=Client*;
constexpr int ESP_OK=0,MALLOC_CAP_SPIRAM=1,MALLOC_CAP_8BIT=2;
unsigned created=0,closed=0,cleaned=0,opens=0,chunkLimit=8;bool stale=false,badLength=false,cut=false,autoJob=false,externalPower=true,artworkBackground=false,updateRequestQueued=false,cancelAfterChunk=false;
bool wifiOn=true;bool wifiWanted(){return wifiOn;}
void* heap_caps_malloc(unsigned n,int){return std::malloc(n);}void heap_caps_free(void* p){std::free(p);}void vTaskDelay(int){if(cancelAfterChunk)updateRequestQueued=true;}
Client* clientFor(const char*){++created;return new Client;}
int esp_http_client_set_url(Client*,const char*){return 0;}
int esp_http_client_open(Client* c,int){++opens;c->received=0;if(stale){stale=false;return -1;}return 0;}
std::int64_t esp_http_client_fetch_headers(Client*){return badLength?7:8;}int esp_http_client_get_status_code(Client*){return 200;}
int esp_http_client_read(Client* c,char* out,unsigned n){if(cut&&c->received)return -1;unsigned count=std::min({n,8-c->received,chunkLimit});if(cut)count=std::min(count,4u);for(unsigned i=0;i<count;++i)out[i]=char(c->received+i);c->received+=count;return count;}
bool esp_http_client_is_complete_data_received(Client* c){return c->received==8;}
void esp_http_client_close(Client*){++closed;}void esp_http_client_cleanup(Client* c){++cleaned;delete c;}
'''+take('bool continueArtworkTransfer()')+'\n'+src[start:end]+r'''
struct Sink:graphics::Sink{std::vector<unsigned char> data;bool write(const void* p,unsigned n)override{const auto* b=static_cast<const unsigned char*>(p);data.insert(data.end(),b,b+n);return true;}};
int main(){graphics::Entry e{8,{}};{GraphicsFetch fetch;Sink a,b;assert(fetch.fetch(e,a)&&fetch.fetch(e,b)&&created==1&&!cleaned&&a.data==b.data&&a.data.size()==8);stale=true;Sink c;assert(fetch.fetch(e,c)&&created==2&&cleaned==1&&c.data==a.data);badLength=true;Sink d;assert(!fetch.fetch(e,d)&&d.data.empty());badLength=false;cut=true;Sink x;const auto count=opens;assert(!fetch.fetch(e,x)&&opens==count+1&&x.data.size()==4);cut=false;wifiOn=false;Sink off;const auto beforeOff=opens;assert(!fetch.fetch(e,off)&&off.data.empty()&&opens==beforeOff);wifiOn=true;autoJob=true;externalPower=false;Sink y;assert(!fetch.fetch(e,y)&&y.data.empty()&&opens==beforeOff);
 // Background artwork yields to queued OTA before opening a socket, and at
 // the next bounded read when the request arrives during a file transfer.
 autoJob=false;artworkBackground=true;updateRequestQueued=true;Sink queued;assert(!fetch.fetch(e,queued)&&queued.data.empty()&&opens==beforeOff);
 updateRequestQueued=false;cancelAfterChunk=true;chunkLimit=4;Sink interrupted;const auto beforeCancel=opens;assert(!fetch.fetch(e,interrupted)&&interrupted.data.size()==4&&opens==beforeCancel+1&&!fetch.client&&created==cleaned);
 cancelAfterChunk=false;updateRequestQueued=false;Sink resumed;assert(fetch.fetch(e,resumed)&&resumed.data==a.data&&opens==beforeCancel+2);
 // The same queued request does not cancel required foreground OTA artwork.
 artworkBackground=false;updateRequestQueued=true;Sink required;assert(fetch.fetch(e,required)&&required.data==a.data);
 }assert(created==cleaned&&cleaned==closed);puts("PASS actual HTTP artwork fetcher: TLS reuse, stale connection reconnect before bytes, exact sizes, short transfers not duplicated, Off/unplug and bounded queued-OTA cancellation/resume, foreground isolation and complete cleanup");}
'''
with tempfile.TemporaryDirectory(prefix='ew-graphics-http-')as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
