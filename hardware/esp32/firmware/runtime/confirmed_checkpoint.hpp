#pragma once
#include "save_journal.hpp"

namespace hw {
// A failed root readback may follow a completed write. Freeze that live branch
// until startup selects a verified bundle; do not retry an older live branch.
// Flag may be bool (single-thread browser) or atomic<bool> (native runtime).
template<class Flag>
bool saveConfirmedCheckpoint(SaveJournal& journal,Flag& enabled,
                             const void* payload,std::size_t bytes) {
  if(!enabled) return false;
  if(journal.save(payload,bytes)) return true;
  enabled=false;return false;
}
}
