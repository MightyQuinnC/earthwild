#include "../runtime/item_catalog.hpp"
#include <cassert>
#include <cstdlib>
#include <new>
#include <cstring>
#include <cstdio>
static bool denyState=false;
void* operator new(std::size_t n,const std::nothrow_t&)noexcept{if(denyState&&n==sizeof(hearthwild::State))return nullptr;return std::malloc(n);}
void operator delete(void* p,const std::nothrow_t&)noexcept{std::free(p);}
int main(){using namespace hw;using namespace hearthwild;auto s=createGame(17,720);s.settings.setupComplete=1;sealState(s);PlatformProfile p{};p.lureSteps=p.xpSteps=1200;const auto original=s;const auto profile=p;denyState=true;const auto r=catalogAddSteps(s,p,300,nullptr,true);assert(!r&&r.error==Error::Capacity&&!std::memcmp(&s,&original,sizeof(s))&&!std::memcmp(&p,&profile,sizeof(p)));assert(catalogAddSteps(s,p,0)&&!std::memcmp(&s,&original,sizeof(s)));denyState=false;assert(catalogAddSteps(s,p,1,nullptr,true)&&s.totalSteps==original.totalSteps+1&&p.lureSteps==1199&&p.xpSteps==1199);puts("PASS failed step snapshot allocation is atomic, zero-step no allocation, queued progress safely retryable");}
