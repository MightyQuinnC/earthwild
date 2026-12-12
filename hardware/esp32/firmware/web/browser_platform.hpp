#pragma once
#include "platform_store.hpp"
namespace hw {
class BrowserPlatformStore final : public PlatformStore {
public:
 ReadStatus read(unsigned,std::vector<std::uint8_t>&) override;
 bool write(unsigned,const std::vector<std::uint8_t>&) override;
 ReadStatus readValue(const char*,std::vector<std::uint8_t>&) override;
 bool writeValue(const char*,const std::vector<std::uint8_t>&) override;
};
}
