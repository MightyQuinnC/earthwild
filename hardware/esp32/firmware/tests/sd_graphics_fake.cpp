#include "../runtime/graphics_store.hpp"
#include "sd-generated/graphics-index.hpp"
#include <cstdlib>
#include <cstdio>
#include <cstring>
namespace hw::graphics {
bool isKnownMissing(std::uint16_t id){const auto* missing=std::getenv("EARTHWILD_SD_MISSING_ID");return std::getenv("EARTHWILD_SD_FAIL_READ")!=nullptr||(missing&&std::strtoul(missing,nullptr,10)==id);}
bool read(std::uint16_t id,unsigned char* out,unsigned size){if(isKnownMissing(id))return false;if(!id||id>entry_count||size!=entries[id-1].size)return false;const auto* root=std::getenv("EARTHWILD_SD_BLOBS");if(!root)return false;const auto file=std::string(root)+"/"+hex(entries[id-1].sha)+".bin";FILE* f=std::fopen(file.c_str(),"rb");if(!f)return false;const bool complete=std::fread(out,1,size,f)==size&&std::fgetc(f)==EOF;std::fclose(f);const auto hash=payloadDigest(out,size);return complete&&!std::memcmp(hash.data(),entries[id-1].sha,32);}
}
