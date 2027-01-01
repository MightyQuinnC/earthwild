#pragma once
#define EM_JS(ret,name,args,...) ret name args;
#define EMSCRIPTEN_KEEPALIVE
extern double emscripten_get_now();
extern void emscripten_set_main_loop(void(*)(),int,int);
