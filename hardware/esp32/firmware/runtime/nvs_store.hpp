#pragma once
#include "save_journal.hpp"
#include "nvs.h"
namespace hw {
class NvsStore final : public RecordStore {
public:
  // A missing read-only namespace is an empty store and is never created.
  bool open(const char* namespaceName, bool readOnly=false);
  ~NvsStore() override;
  ReadStatus read(unsigned slot, std::vector<std::uint8_t>& bytes) override;
  bool write(unsigned slot, const std::vector<std::uint8_t>& bytes) override;
  ReadStatus readFormatReady(std::uint32_t& schema);
  // Commits and verifies the marker; never replaces a different ready schema.
  bool writeFormatReady(std::uint32_t schema);
private:
  nvs_handle_t handle_=0;
  bool readOnly_=false, absent_=false;
};
}
