#pragma once
#include "archive_blobs.hpp"
#include "nvs.h"

namespace hw {
class NvsArchiveBlobStore final : public ArchiveBlobStore {
public:
  // Missing partitions and unknown/corrupt NVS are recoverable errors. Never
  // format, erase or touch the retained game-save namespaces on failure.
  BlobStatus open();
  ~NvsArchiveBlobStore() override;
  BlobStatus read(std::uint64_t, std::vector<std::uint8_t>&) override;
  BlobStatus reserveSequence(std::uint64_t&) override;
  BlobStatus writeNew(std::uint64_t, const std::vector<std::uint8_t>&) override;
private:
  nvs_handle_t handle_=0;
  std::uint64_t highWater_=0;
  bool ready_=false;
};
}
