#include "../runtime/link_session.hpp"
#include <cassert>
#include <cstdio>
int main(){hw::LinkSession s;assert(!s.active()&&!s.expired(500000));s.begin(50);assert(s.active()&&!s.expired(120049)&&s.expired(120050));s.complete();assert(!s.active());s.begin(900);s.interacting();assert(s.active()&&!s.expired(999999));s.complete();assert(!s.active());s.complete();s.interacting();assert(!s.active());s.begin(3000);assert(!s.expired(122999)&&s.expired(123000));s.complete();auto reboot=hw::LinkSession{};assert(!reboot.active());puts("PASS temporary Link session: bounded discovery timeout, interaction remains active until explicit completion, cancellation/idempotence, fresh reopen and no resume after reboot");}
