#pragma once
#include "platform_store.hpp"
#include "nvs.h"
namespace hw {
class NvsPlatformStore final : public PlatformStore {
public:
 bool open(bool readOnly=false,const char* namespaceName="platform_v1");
 ~NvsPlatformStore() override;
 ReadStatus read(unsigned,std::vector<std::uint8_t>&) override;
 bool write(unsigned,const std::vector<std::uint8_t>&) override;
 ReadStatus readValue(const char*,std::vector<std::uint8_t>&) override;
 bool writeValue(const char*,const std::vector<std::uint8_t>&) override;
private:
 nvs_handle_t handle_=0;
 bool readOnly_=false,absent_=false;
};
}
