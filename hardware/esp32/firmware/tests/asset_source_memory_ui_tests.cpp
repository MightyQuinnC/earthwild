#define main previous_touch_tests
#include "touch_controls_ui_tests.cpp"
#undef main
#include <type_traits>
int main(){
 using namespace hearthwild::art::codec;
 static_assert(sizeof(Source)==sizeof(void*));static_assert(std::is_trivially_copyable<Source>::value);
 struct PreviousSource{const unsigned char* bytes;std::uint16_t id;};
 struct PreviousAsset{PreviousSource source;unsigned size;unsigned short width,height;bool alpha;unsigned char* decoded;lv_image_dsc_t descriptor;unsigned last;unsigned char format;};
 static_assert(sizeof(Asset)<sizeof(PreviousAsset));
 alignas(4) const unsigned char pixels[]={11,22,33,44};Source builtin(pixels);assert(builtin.data()==pixels&&!builtin.external_id());SourceBytes bytes(builtin,sizeof(pixels));assert(bytes.data==pixels&&!bytes.owned);
 constexpr auto external=Source::external(474);assert(external.external_id()==474&&!external.data());auto copied=external;assert(copied.external_id()==474&&!copied.data());Source nil;assert(!nil.external_id()&&!nil.data());constexpr auto zero=Source::external(0);assert(!zero.data()&&!zero.external_id());constexpr auto limit=Source::external(65535);assert(limit.external_id()==65535&&!limit.data());
 lv_init();
 Asset a{builtin,4,1,2,false,nullptr,{},17,1};assert(a.raw_format==1&&a.last_use==17&&a.encoded_size==4&&a.encoded.data()==pixels&&!a.decoded);assert(offsetof(Asset,raw_format)==offsetof(Asset,alpha)+1);
 const auto baseline=cached_bytes;const auto* loaded=image(a);assert(loaded&&loaded->data_size==4&&!std::memcmp(loaded->data,pixels,4)&&cached_bytes==baseline+4);assert(image(a)==loaded);Asset group[]={a};trim(group,0);a.decoded=nullptr;a.descriptor={};assert(cached_bytes==baseline);
 for(auto invalid:{Asset{builtin,0,1,1,false},Asset{builtin,4,32768,32768,false,nullptr,{},0,3},Asset{builtin,4,1,2,false,nullptr,{},0,99},Asset{builtin,4,1,2,true,nullptr,{},0,1},Asset{builtin,4,1,2,false,nullptr,{},0,2}}){assert(!image(invalid)&&!invalid.decoded&&cached_bytes==baseline);}
 std::printf("PASS safe raw decode/cache reuse and release, invalid/overflow metadata clean fallback; builtin/external/null/copied artwork sources, original initializer order, flags in existing padding; image metadata %zu -> %zu bytes on host\n",sizeof(PreviousAsset),sizeof(Asset));
}
