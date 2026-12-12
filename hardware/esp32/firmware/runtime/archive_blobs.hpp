#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace hw {
// A blob is an immutable, bounded archive batch, not an activation record.
// Only the accepted game journal's exact archive reference makes it visible.
constexpr std::size_t kArchiveBlobBytes = 4096;
enum class BlobStatus : std::uint8_t {
  Ok, Missing, Full, Corrupt, IoError, Unsupported, Exists, Invalid
};

// Single writer. Reads may be repeated; sequence reservation may leave gaps.
// Implementations never replace an existing key, even for an identical retry.
class ArchiveBlobStore {
public:
  virtual ~ArchiveBlobStore() = default;
  virtual BlobStatus read(std::uint64_t sequence,
                          std::vector<std::uint8_t>& bytes) = 0;
  virtual BlobStatus reserveSequence(std::uint64_t& sequence) = 0;
  virtual BlobStatus writeNew(std::uint64_t sequence,
                              const std::vector<std::uint8_t>& bytes) = 0;
};

// One prefix plus at most thirteen base-36 digits fits NVS's 15-byte key limit.
bool archiveBlobKey(std::uint64_t sequence, char (&key)[16]);
bool parseArchiveBlobKey(const char* key, std::uint64_t& sequence);
}
