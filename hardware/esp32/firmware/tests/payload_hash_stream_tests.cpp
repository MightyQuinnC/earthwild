#include "../runtime/save_journal.hpp"
#include "../runtime/graphics_store.hpp"
#include <cassert>
#include <cstring>
#include <string>
#include <vector>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <new>
#include <cstdlib>
static bool lowMemory=false;static std::size_t largest=0;
void* operator new(std::size_t size){if(lowMemory&&size>8192)throw std::bad_alloc();if(lowMemory&&size>largest)largest=size;if(auto* p=std::malloc(size?size:1))return p;throw std::bad_alloc();}
void operator delete(void* p)noexcept{std::free(p);}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p)noexcept{::operator delete(p);}
std::string hex(hw::PayloadDigest digest){char out[65]{};for(unsigned i=0;i<32;++i)std::snprintf(out+i*2,3,"%02x",digest[i]);return out;}
void known(const std::string& input,const char* expected){assert(hex(hw::payloadDigest(input.data(),input.size()))==expected);for(unsigned chunk=1;chunk<=257;++chunk){hw::PayloadHasher hash;for(std::size_t i=0;i<input.size();i+=chunk)hash.update(input.data()+i,std::min<std::size_t>(chunk,input.size()-i));assert(hex(hash.finish())==expected&&hex(hash.finish())==expected);}}
int main(){
 known("","e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");known("abc","ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
 known("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq","248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
 const std::string million(1000000,'a');known(million,"cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
 hw::PayloadHasher continued;continued.update("a",1);const auto prefix=continued.finish();continued.update("bc",2);assert(hex(continued.finish())=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"&&prefix==hw::payloadDigest("a",1));
 namespace fs=std::filesystem;const auto root=fs::temp_directory_path()/"earthwild-stream-hash-synthetic";fs::remove_all(root);hw::graphics::Store store(root.string());fs::create_directories(root);assert(store.open());hw::graphics::Entry entry{};entry.size=million.size();const auto digest=hw::payloadDigest(million.data(),million.size());std::memcpy(entry.sha,digest.data(),digest.size());const auto file=root/"gfx"/(hex(digest)+".bin");std::ofstream out(file,std::ios::binary);out.write(million.data(),million.size());out.close();lowMemory=true;assert(store.valid(entry));lowMemory=false;assert(largest<8192);std::ofstream damage(file,std::ios::binary|std::ios::app);damage.put('x');damage.close();lowMemory=true;assert(!store.valid(entry));lowMemory=false;fs::remove_all(root);
 puts("PASS unchanged SHA-256 known vectors (empty/abc/56-byte/million-a), 257 chunk partitions, non-mutating finalization, 1MiB SD verification with heap allocations over8KiB denied and exact-size corruption rejection");
}
