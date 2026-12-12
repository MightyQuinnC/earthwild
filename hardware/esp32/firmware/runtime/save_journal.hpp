#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace hw {
enum class ReadStatus { Ok, Missing, Error };
class RecordStore {
public:
  virtual ~RecordStore() = default;
  virtual ReadStatus read(unsigned slot, std::vector<std::uint8_t>& bytes) = 0;
  // Must durably commit before returning true. Never erase the other slot.
  virtual bool write(unsigned slot, const std::vector<std::uint8_t>& bytes) = 0;
};
enum class LoadStatus { Loaded, Recovered, Empty, Corrupt, IoError };
constexpr bool canCreateFreshGame(LoadStatus active,LoadStatus legacy) {
  return active==LoadStatus::Empty&&legacy==LoadStatus::Empty;
}
using PayloadValidator = bool (*)(const void*, std::size_t);
using PayloadDigest = std::array<std::uint8_t,32>;
PayloadDigest payloadDigest(const void* bytes,std::size_t size);
struct JournalRootIdentity {
  std::uint64_t sequence=0;
  PayloadDigest payloadDigest{};
};
std::uint32_t crc32(const void* bytes, std::size_t length);

class SaveJournal {
public:
  static constexpr std::size_t kMaxPayload = 65536;
  explicit SaveJournal(RecordStore& store, std::uint32_t schema) : store_(store), schema_(schema) {}
  LoadStatus load(void* payload, std::size_t capacity, std::size_t& size,
                  PayloadValidator validate = nullptr);
  bool save(const void* payload, std::size_t size);
  std::uint64_t sequence() const { return sequence_; }
  // Both physically retained, validated records; never infer the older root by
  // subtracting one from sequence(). Runtime sidecars protect each of these.
  unsigned retainedRoots(JournalRootIdentity out[2]) const;
private:
  RecordStore& store_;
  std::uint32_t schema_;
  std::uint64_t sequence_ = 0;
  int latestSlot_ = -1;
  JournalRootIdentity retained_[2]{};
};
} // namespace hw
