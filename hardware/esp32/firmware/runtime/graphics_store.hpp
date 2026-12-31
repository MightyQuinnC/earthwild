#pragma once
#include "save_journal.hpp"
#include <array>
#include <cstdio>
#include <string>
#include <vector>
namespace hw::graphics {
constexpr unsigned max_entries=4096,max_asset_bytes=1024*1024;
struct Entry{std::uint32_t size;unsigned char sha[32];};
std::string hex(const unsigned char* sha);
bool decodeIndex(const std::vector<unsigned char>& bytes,const unsigned char* expectedSha,std::vector<Entry>& out);
struct Sink{virtual ~Sink()=default;virtual bool write(const void*,unsigned)=0;};
struct Fetch{virtual ~Fetch()=default;virtual bool fetch(const Entry&,Sink&)=0;};
class Store {
 std::string root_;
 const char* error_="";
 bool fail(const char* message){error_=message;return false;}
 std::string path(const Entry&,bool partial=false)const;
public:
 explicit Store(std::string root):root_(std::move(root)){}
 bool open();
 bool valid(const Entry&)const;
 bool read(const Entry&,unsigned char* out,unsigned size)const;
 // A failed or interrupted transfer never replaces a verified file. Previously
 // used content-addressed artwork is retained for the previous firmware.
 bool install(const Entry&,Fetch&,bool(*continueWork)()=nullptr);
 const char* error()const{return error_;}
};
}
