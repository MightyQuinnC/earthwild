#pragma once
// Disposable archive-query fixtures for native touch and screenshot tooling.
// Production providers use the committed per-game archive, never these records.
#include "hearthwild_ui.hpp"
#include <algorithm>
#include <cstdio>
#include <vector>

namespace family_fixture {
using namespace hearthwild;
inline constexpr EntityId base = EntityId{1} << 44;
inline constexpr unsigned depth = 300;
inline constexpr EntityId rootId = base + depth * 2 + 1;
inline State *state = nullptr;
inline std::vector<FamilyNode> nodes;
inline std::vector<EntityId> children, cold;
inline ArchiveStatus status = ArchiveStatus::Ok;
inline EntityId lastFocus = 0, restoredId = 0;
inline unsigned archivedIndex = kNoIndex, restoreCalls = 0;
inline FamilyNode make(EntityId id, const char *name, unsigned species = 0) {
  FamilyNode n{};
  n.id = id;
  n.generation = 1;
  n.species = species;
  n.stage = 3;
  std::snprintf(n.nickname, sizeof(n.nickname), "%s", name);
  return n;
}
inline void reset(State &s) {
  state = &s;
  nodes.clear();
  children.clear();
  cold.clear();
  status = ArchiveStatus::Ok;
  lastFocus = restoredId = 0;
  archivedIndex = kNoIndex;
  restoreCalls = 0;
  for (unsigned i = 0; i <= depth; ++i) {
    char name[24];
    std::snprintf(name, sizeof(name), "Ancestor %u", i);
    auto n = make(base + i * 2 + 1, i == depth ? "Dewdrop" : name, i % 4);
    n.generation = i + 1;
    if (i) {
      n.parentA = base + (i - 1) * 2 + 1;
      n.parentB = base + i * 2;
      nodes.push_back(make(n.parentB, "Founder", (i + 1) % 4));
    }
    nodes.push_back(n);
  }
  nodes.back().partnerId = rootId + 1;
  auto partner = make(rootId + 1, "Ember", 3);
  partner.partnerId = rootId;
  nodes.push_back(partner);
  for (unsigned i = 0; i < 5; ++i) {
    char name[24];
    std::snprintf(name, sizeof(name), "Heir %u", i + 1);
    auto n = make(base + 1001 + i, name, 13 + i);
    n.parentA = rootId;
    n.parentB = partner.id;
    n.generation = depth + 2;
    nodes.push_back(n);
    children.push_back(n.id);
  }
  for (unsigned i = 0; i < 7; ++i) {
    char name[24];
    std::snprintf(name, sizeof(name), "Sleeper %u", i + 1);
    auto n = make(base + 2001 + i, name);
    n.flags = FamilyCold | FamilyHibernating;
    nodes.push_back(n);
    cold.push_back(n.id);
  }
}
inline EntityId root(unsigned char) { return rootId; }
inline ArchiveStatus node(EntityId id, FamilyNode &out) {
  lastFocus = id;
  if (status != ArchiveStatus::Ok)
    return status;
  for (const auto &n : nodes)
    if (n.id == id) {
      out = n;
      return ArchiveStatus::Ok;
    }
  return ArchiveStatus::Missing;
}
inline ArchiveStatus page(const std::vector<EntityId> &ids, EntityId after, FamilyNode *rows,
                          unsigned char cap, unsigned char &count, bool &more) {
  count = 0;
  more = false;
  if (status != ArchiveStatus::Ok)
    return status;
  for (const auto id : ids)
    if (id > after) {
      if (count == cap) {
        more = true;
        break;
      }
      if (node(id, rows[count]) != ArchiveStatus::Ok)
        return ArchiveStatus::Missing;
      ++count;
    }
  return ArchiveStatus::Ok;
}
inline ArchiveStatus child_page(EntityId parent, EntityId after, FamilyNode *rows,
                                unsigned char cap, unsigned char &count, bool &more) {
  const std::vector<EntityId> empty;
  return page(parent == rootId ? children : empty, after, rows, cap, count, more);
}
inline ArchiveStatus cold_page(EntityId after, FamilyNode *rows, unsigned char cap,
                               unsigned char &count, bool &more) {
  return page(cold, after, rows, cap, count, more);
}
inline Result restore(EntityId id) {
  ++restoreCalls;
  restoredId = id;
  if (!state || !atHome(*state))
    return {Error::NeedHome};
  if (state->monsterCount >= kMaxMonsters)
    return {Error::Capacity};
  FamilyNode n{};
  if (node(id, n) != ArchiveStatus::Ok)
    return {Error::ArchiveUnavailable};
  const auto index = state->monsterCount++;
  state->monsters[index] = state->monsters[0];
  auto &m = state->monsters[index];
  m.id = m.lineageId = id;
  std::snprintf(m.nickname, sizeof(m.nickname), "%s", n.nickname);
  m.hibernating = 0;
  state->lineage[index] = {id, 0, 0, 1};
  state->lineageCount = state->monsterCount;
  state->nextMonsterId = std::max(state->nextMonsterId, id + 1);
  ++state->ownedSpecies[m.species];
  sealState(*state);
  cold.erase(std::remove(cold.begin(), cold.end(), id), cold.end());
  return {Error::None, Changed, id};
}
inline Result archive(unsigned char index) {
  archivedIndex = index;
  if (!state)
    return {Error::Invalid};
  const auto first = act(*state, {ActionKind::SetHibernation, index, 1});
  if (!first)
    return first;
  FamilyNode n{};
  if (familyNode(*state, state->monsters[index].id, n) != ArchiveStatus::Ok)
    return {Error::ArchiveUnavailable};
  n.flags |= FamilyCold | FamilyHibernating;
  nodes.push_back(n);
  cold.push_back(n.id);
  std::sort(cold.begin(), cold.end());
  return coldArchive(*state, index);
}
inline UiHooks hooks() {
  UiHooks h{};
  h.family_root = root;
  h.family_node = node;
  h.family_children = child_page;
  h.stable_cold_page = cold_page;
  h.archive_pet = archive;
  h.restore_pet = restore;
  return h;
}
} // namespace family_fixture
