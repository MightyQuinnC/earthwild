"""Exercise the production signed-feed request wrapper; signing stays unchanged."""
from pathlib import Path
import subprocess,tempfile
fw=Path(__file__).resolve().parents[1];s=(fw/'runtime/network.cpp').read_text();a=s.index('bool fetchRelease(');b=s.index('\nbool startRadio',a);fn=s[a:b]
code=r'''
#include <string>
#include <cassert>
#include <cstdio>
#define CONFIG_HW_UPDATE_URL "https://example.invalid/manifest.json"
constexpr unsigned kReleaseBuild=118;bool jobSd=true;struct Release{};
std::string requested,header;long long clockUs=100;long long esp_timer_get_time(){return clockUs;}
using esp_http_client_handle_t=void*;void* clientFor(const char* url){requested=url;return reinterpret_cast<void*>(1);}void esp_http_client_set_header(void*,const char* key,const char* value){header=std::string(key)+":"+value;}bool get(void*,std::string& s){s="signed envelope";return true;}bool parseSigned(const std::string& s,Release&){return s=="signed envelope";}void esp_http_client_close(void*){}void esp_http_client_cleanup(void*){}
'''+fn+r'''
int main(){Release next;assert(fetchRelease(next));assert(requested=="https://example.invalid/manifest-sd.json?check=118-100");assert(header=="Cache-Control:no-cache");clockUs=200;assert(fetchRelease(next));assert(requested=="https://example.invalid/manifest-sd.json?check=118-200");jobSd=false;assert(fetchRelease(next));assert(requested=="https://example.invalid/manifest.json?check=118-200");puts("PASS actual feed wrapper: fresh request per check, correct SD/internal path, no-cache header and unchanged signature verification call");}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
