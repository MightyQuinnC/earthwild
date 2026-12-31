#include "graphics_store.hpp"
#include <cstring>
#include <array>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
namespace hw::graphics {
std::string hex(const unsigned char* sha){char text[65]{};for(unsigned i=0;i<32;++i)std::snprintf(text+i*2,3,"%02x",sha[i]);return text;}
namespace {
unsigned u32(const unsigned char* p){return unsigned(p[0])|(unsigned(p[1])<<8)|(unsigned(p[2])<<16)|(unsigned(p[3])<<24);}
bool match(const Entry& e,const unsigned char* data,unsigned size){const auto hash=payloadDigest(data,size);return size==e.size&&!std::memcmp(hash.data(),e.sha,32);}
bool dir(const std::string& p){struct stat st{};if(!stat(p.c_str(),&st))return S_ISDIR(st.st_mode);return errno==ENOENT&&mkdir(p.c_str(),0755)==0;}
enum class FileState{Missing,Valid,Invalid,IoError};
FileState inspect(const std::string& path,const Entry& e){
 FILE* f=std::fopen(path.c_str(),"rb");if(!f)return errno==ENOENT?FileState::Missing:FileState::IoError;
 std::array<unsigned char,2048> bytes{};PayloadHasher hash;unsigned total=0;
 while(total<e.size){const auto wanted=std::min<unsigned>(bytes.size(),e.size-total);const auto got=std::fread(bytes.data(),1,wanted,f);if(!got)break;hash.update(bytes.data(),got);total+=got;}
 const auto extra=std::fgetc(f);const bool io=std::ferror(f)!=0;std::fclose(f);
 if(io)return FileState::IoError;
 const auto digest=hash.finish();
 return total==e.size&&extra==EOF&&!std::memcmp(digest.data(),e.sha,32)?FileState::Valid:FileState::Invalid;
}
struct FileSink:Sink{FILE* f;unsigned expected,received=0;bool failed=false;FileSink(FILE* file,unsigned size):f(file),expected(size){}bool write(const void* p,unsigned size)override{if(failed||size>expected-received){failed=true;return false;}if(size&&std::fwrite(p,1,size,f)!=size){failed=true;return false;}received+=size;return true;}};
}
bool decodeIndex(const std::vector<unsigned char>& bytes,const unsigned char* expectedSha,std::vector<Entry>& out){
 if(bytes.size()<16||std::memcmp(bytes.data(),"EWGI",4)||u32(bytes.data()+4)!=1||u32(bytes.data()+12)!=40)return false;
 const auto count=u32(bytes.data()+8);if(!count||count>max_entries||bytes.size()!=16+std::size_t(count)*40)return false;
 const auto hash=payloadDigest(bytes.data(),bytes.size());if(!expectedSha||std::memcmp(hash.data(),expectedSha,32))return false;
 std::vector<Entry> next;next.reserve(count);for(unsigned i=0;i<count;++i){const auto* row=bytes.data()+16+i*40;const auto size=u32(row+4);if(u32(row)!=i+1||!size||size>max_asset_bytes)return false;Entry entry{};entry.size=size;std::memcpy(entry.sha,row+8,32);next.push_back(entry);}out=std::move(next);return true;
}
std::string Store::path(const Entry& e,bool partial)const{return root_+"/gfx/"+hex(e.sha)+(partial?".part":".bin");}
bool Store::open(){return dir(root_)&&dir(root_+"/gfx");}
bool Store::read(const Entry& e,unsigned char* out,unsigned size)const{
 if(!out||!size||size!=e.size||size>max_asset_bytes)return false;
 FILE* f=std::fopen(path(e).c_str(),"rb");if(!f)return false;
 const bool complete=std::fread(out,1,size,f)==size&&std::fgetc(f)==EOF&&!std::ferror(f);std::fclose(f);return complete&&match(e,out,size);
}
bool Store::valid(const Entry& e)const{if(!e.size||e.size>max_asset_bytes)return false;return inspect(path(e),e)==FileState::Valid;}
bool Store::install(const Entry& e,Fetch& fetch,bool(*continueWork)()){
 error_="";
 if(continueWork&&!continueWork())return fail("Artwork repair paused");
 if(!e.size||e.size>max_asset_bytes)return fail("Invalid artwork size");
 const auto partial=path(e,true),final=path(e);const auto old=inspect(final,e);
 if(old==FileState::Valid)return true;
 if(old==FileState::IoError)return fail("SD read failed");
 auto pending=inspect(partial,e);if(pending==FileState::IoError)return fail("SD partial read failed");
 if(pending!=FileState::Valid){
  bool completed=false;
  for(unsigned attempt=0;attempt<3&&!completed;++attempt){
   if(continueWork&&!continueWork())return fail("Artwork repair paused");
   FILE* f=std::fopen(partial.c_str(),"wb");if(!f)return fail("SD file creation failed");
   FileSink sink(f,e.size);const bool transfer=fetch.fetch(e,sink);bool ok=transfer&&!sink.failed&&sink.received==e.size;
   const bool diskFailed=sink.failed;bool syncFailed=false;
   if(ok){syncFailed=std::fflush(f)!=0||fsync(fileno(f))!=0;ok=!syncFailed;}
   const bool closeFailed=std::fclose(f)!=0;
   const auto checked=ok&&!closeFailed?inspect(partial,e):FileState::Invalid;
   completed=checked==FileState::Valid;
   if(!completed)std::remove(partial.c_str());
   if(diskFailed||syncFailed||closeFailed)return fail("SD write or sync failed");
   if(checked==FileState::IoError)return fail("SD verification read failed");
  }
  if(!completed)return fail("Download or hash check failed; retry");
 }
 // Preserve a complete replacement across power loss; never remove good art.
 const auto current=inspect(final,e);
 if(current==FileState::Valid){std::remove(partial.c_str());return true;}
 if(current==FileState::IoError)return fail("SD destination read failed");
 if(current==FileState::Invalid&&std::remove(final.c_str())!=0)return fail("SD corrupt-file replacement failed");
 if(std::rename(partial.c_str(),final.c_str())!=0)return fail("SD file rename failed");
 return true;
}
}
