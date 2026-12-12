#pragma once
#include "archive_blobs.hpp"

namespace hw {
class BrowserArchiveBlobStore final : public ArchiveBlobStore {
public:
  BlobStatus open();
  BlobStatus read(std::uint64_t, std::vector<std::uint8_t>&) override;
  BlobStatus reserveSequence(std::uint64_t&) override;
  BlobStatus writeNew(std::uint64_t, const std::vector<std::uint8_t>&) override;
private:
  bool ready_=false;
  std::uint64_t highWater_=0;
};
}
