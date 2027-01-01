#pragma once
#include <cstddef>
#include <cstdint>

namespace hw { class ArchiveBlobStore; }
namespace hearthwild {
using EntityId = std::uint64_t;
struct GameUuid { std::uint64_t low=0, high=0; };
struct ArchiveRef { std::uint64_t sequence=0; std::uint32_t checksum=0, reserved=0; };
enum class ArchiveStatus : std::uint8_t { Ok, Missing, Full, Corrupt, IoError, Unsupported };
enum FamilyFlags : std::uint8_t { FamilyCold=1, FamilyHibernating=2, FamilyBred=4, FamilyDeparted=8, FamilyBaseMask=48 };
struct FamilyNode {
  EntityId id=0, parentA=0, parentB=0, partnerId=0;
  std::uint64_t generation=0;
  std::uint8_t species=0, sex=0, stage=0, flags=0;
  char nickname[20]{};
};
// Cold payload is the exact current Monster POD, copied only after its format
// and byte count are checked. No pointers or native addresses enter the log.
constexpr std::size_t kArchivePetBytes=192;
constexpr std::uint16_t kArchivePetFormat=3;
struct PetRecord {
  FamilyNode family{};
  std::uint16_t format=kArchivePetFormat, monsterBytes=0;
  std::uint8_t monster[kArchivePetBytes]{};
};
struct CoupleRecord {
  EntityId a=0, b=0, children[2]{};
  std::uint8_t childCount=0, affection=0;
  std::uint16_t reserved=0;
  std::uint32_t separatedAwakeMinutes=0;
};
struct FamilyOrigin { EntityId local=0; GameUuid game{}; EntityId birth=0; };
struct TradeReceipt { GameUuid transaction{}; EntityId outgoing=0,incoming=0; };
enum class ArchiveRecordKind : std::uint8_t { Birth=1, Couple=2, ColdPet=3, Origin=4, Trade=5 };
struct ArchiveRecord {
  ArchiveRecordKind kind=ArchiveRecordKind::Birth;
  FamilyNode birth{};
  CoupleRecord couple{};
  PetRecord pet{};
  FamilyOrigin origin{};
  TradeReceipt trade{};
};
// At most twins plus two cold nursery evictions and a couple in one transaction.
// The codec rejects oversized batches rather than truncating any record.
constexpr std::uint8_t kArchiveBatchRecords=8;
struct ArchiveBatch { std::uint8_t count=0; ArchiveRecord records[kArchiveBatchRecords]{}; };
class FamilyArchive {
public:
  explicit FamilyArchive(hw::ArchiveBlobStore& store):store_(store){}
  ArchiveStatus origin(GameUuid, ArchiveRef, EntityId, FamilyOrigin&) const;
  ArchiveStatus findOrigin(GameUuid, ArchiveRef, GameUuid source,EntityId birth,EntityId& local) const;
  ArchiveStatus tradeReceipt(GameUuid, ArchiveRef, GameUuid transaction,TradeReceipt&) const;
  ArchiveStatus readBatch(GameUuid, ArchiveRef, ArchiveBatch&, ArchiveRef& previous) const;
  ArchiveStatus appendBatch(GameUuid, ArchiveRef expectedHead, const ArchiveBatch&, ArchiveRef& stagedHead);
  ArchiveStatus getPet(GameUuid, ArchiveRef, EntityId, PetRecord&) const;
  ArchiveStatus getBond(GameUuid, ArchiveRef, EntityId a, EntityId b, CoupleRecord&) const;
  ArchiveStatus parents(GameUuid, ArchiveRef, EntityId, FamilyNode&) const;
  ArchiveStatus listPets(GameUuid, ArchiveRef, EntityId after, FamilyNode* rows,
                         std::uint8_t capacity, std::uint8_t& count, bool& more) const;
  ArchiveStatus listChildren(GameUuid, ArchiveRef, EntityId parent, EntityId after,
                             FamilyNode* rows, std::uint8_t capacity,
                             std::uint8_t& count, bool& more) const;
  ArchiveStatus related(GameUuid, ArchiveRef, EntityId a, EntityId b, bool& value) const;
private:
  hw::ArchiveBlobStore& store_;
};
} // namespace hearthwild
