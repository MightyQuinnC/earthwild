#include "../core/hearthwild.hpp"
#include "../runtime/save_journal.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

struct Store : hw::RecordStore {
  std::vector<std::uint8_t> bytes[2]; bool interrupted=false;
  hw::ReadStatus read(unsigned n,std::vector<std::uint8_t>& out) override {
    out=bytes[n];return out.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;
  }
  bool write(unsigned n,const std::vector<std::uint8_t>& value) override {
    bytes[n]=value;
    if(interrupted) {bytes[n].resize(40);return false;}return true;
  }
};
bool check(const void* p,std::size_t size) {
  if(size!=sizeof(hearthwild::State)) return false;
  hearthwild::State s{};std::memcpy(&s,p,size);return hearthwild::validateState(s);
}
int main() {
  using namespace hearthwild;
  Store backend;hw::SaveJournal saves(backend,kSaveVersion);
  auto state=createGame(42,480);assert(validateState(state));
  assert(saves.save(&state,sizeof(state)));
  addSteps(state,300);assert(saves.save(&state,sizeof(state)));
  const auto paidSteps=state.totalSteps;
  addSteps(state,300);backend.interrupted=true;assert(!saves.save(&state,sizeof(state)));
  State recovered{};std::size_t size=0;hw::SaveJournal reboot(backend,kSaveVersion);
  assert(reboot.load(&recovered,sizeof(recovered),size,check)==hw::LoadStatus::Recovered);
  assert(recovered.totalSteps==paidSteps&&validateState(recovered));
  backend.interrupted=false;
  // A corrupt graph with a valid transport checksum must still be rejected.
  state.monsters[0].species=255;sealState(state);assert(saves.save(&state,sizeof(state)));
  hw::SaveJournal unsafe(backend,kSaveVersion);
  assert(unsafe.load(&recovered,sizeof(recovered),size,check)==hw::LoadStatus::Recovered);
  assert(recovered.totalSteps==paidSteps&&validateState(recovered));
  std::printf("game autosave: interrupted credit and invalid graph recover the last complete game\n");
}
