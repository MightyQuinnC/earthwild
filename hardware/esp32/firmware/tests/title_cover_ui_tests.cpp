#define main prior_touch_cases
#include "touch_controls_ui_tests.cpp"
#undef main
int main(){lv_init();const auto* image=art::title_cover();assert(image&&image->header.w==368&&image->header.h==448&&image->data_size==329728&&hw::crc32(image->data,image->data_size)==art::titleCoverChecksum);assert(art::title_cover()==image);art::release_title();assert(!art::titleData);image=art::title_cover();assert(image&&hw::crc32(image->data,image->data_size)==art::titleCoverChecksum);art::release_title();puts("PASS actual title bitmap decoder: exact approved RGB565 CRC/dimensions, cache reuse, released RAM and reload; lossless artwork");}
