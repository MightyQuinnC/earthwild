#include "../board/touch_wake.hpp"
#include <cassert>
#include <cstdio>
int main(){hw::TouchWakeGate gate;assert(!gate.suppress(true));gate.arm();for(unsigned n=0;n<100;++n)assert(gate.suppress(true)&&gate.waiting);assert(gate.suppress(false)&&!gate.waiting);assert(!gate.suppress(true));gate.arm();assert(gate.suppress(false)&&!gate.waiting);assert(!gate.suppress(true));puts("PASS wake gesture press/hold/release swallowed, next tap works, quick already-released wake and repeat sleep cycles");}
