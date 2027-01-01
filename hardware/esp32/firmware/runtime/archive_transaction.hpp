#pragma once
#include "hearthwild.hpp"

namespace hw {
// These functions stage immutable blobs only. The caller must durably save the
// candidate's final head in its game journal before publishing the candidate.
// Pass long-lived scratch so boot/UI stacks never contain an ArchiveBatch.
hearthwild::ArchiveStatus stageInitialFamily(hearthwild::State& candidate,
  hearthwild::FamilyArchive&, hearthwild::ArchiveBatch& scratch);
hearthwild::ArchiveStatus stageFamilyDelta(const hearthwild::State& before,
  hearthwild::State& candidate, hearthwild::FamilyArchive&,
  hearthwild::ArchiveBatch& scratch, bool& appended);
hearthwild::ArchiveStatus verifyFamilyHead(const hearthwild::State&,
  hearthwild::FamilyArchive&, hearthwild::ArchiveBatch& scratch);
hearthwild::ArchiveStatus listColdFamily(const hearthwild::State&,
  hearthwild::FamilyArchive&, hearthwild::EntityId after,
  hearthwild::FamilyNode* rows, std::uint8_t capacity,
  std::uint8_t& count, bool& more, bool includeAllBases=false);
}
