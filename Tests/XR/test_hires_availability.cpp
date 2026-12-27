#include "TxFilterExport.h"
#include <png.h>
#include <filesystem>
#include <cassert>
#include <iostream>
#include <chrono>
namespace fs=std::filesystem;
int main(){
 const auto root=fs::absolute(fs::path("Tests/XR/results")/("hires-fixture-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())));
 const auto cache=root/"cache",pack=root/"packs",dump=root/"dump",rom=pack/"XR_ASSET_TEST";
 fs::create_directories(cache);fs::create_directories(rom);fs::create_directories(dump);
 assert(!txfilter_has_hires());
 const int options=RICE_HIRESTEXTURES|FILE_HIRESTEXCACHE|DUMP_HIRESTEXCACHE|DUMP_TEX;
 const auto init=[&]{assert(txfilter_init(256,256,32,options,1024*1024,cache.wstring().c_str(),dump.wstring().c_str(),pack.wstring().c_str(),L"XR_ASSET_TEST",nullptr));};
 init();assert(!txfilter_has_hires()); // enabled/dump-capable library with no loaded replacements
 png_image image{};image.version=PNG_IMAGE_VERSION;image.width=2;image.height=2;image.format=PNG_FORMAT_RGBA;
 const unsigned char pixels[16]={255,0,0,255,0,255,0,255,0,0,255,255,255,255,255,255};
 const auto png=rom/"XR_ASSET_TEST#12345678#0#2_all.png";
 // libpng takes a narrow path. Keep the temp/user directory out of that path.
 const auto relative=png.lexically_relative(fs::current_path()).string();
 assert(png_image_write_to_file(&image,relative.c_str(),0,pixels,0,nullptr));
 assert(txfilter_reloadhirestex());assert(txfilter_has_hires());
 GHQTexInfo info{};assert(txfilter_hirestex(0,Checksum(0x12345678,0),nullptr,N64FormatSize(0,2),&info));assert(info.width==2&&info.height==2&&info.data);
 txfilter_dumpcache();txfilter_shutdown();assert(!txfilter_has_hires());
 const auto hts=cache/"XR_ASSET_TEST_HIRESTEXTURES.hts";assert(fs::is_regular_file(hts)&&fs::file_size(hts)>0);
 fs::rename(rom,pack/"removed-test-source"); // force real HTS-only load, no source folder
 init();assert(txfilter_has_hires());info={};assert(txfilter_hirestex(0,Checksum(0x12345678,0),nullptr,N64FormatSize(0,2),&info)&&info.width==2);
 txfilter_shutdown();assert(!txfilter_has_hires());
 // A cache-only pack must survive a manual reload with an empty source
 // directory. A subsequent valid source with the same key must replace it.
 init();
 const auto before=fs::file_size(hts);
 fs::create_directories(rom/"nested");
 assert(!txfilter_reloadhirestex() && txfilter_has_hires() && fs::file_size(hts)==before);
 info={};assert(txfilter_hirestex(0,Checksum(0x12345678,0),nullptr,N64FormatSize(0,2),&info)&&info.width==2);
 png_image replacement{};replacement.version=PNG_IMAGE_VERSION;replacement.width=4;replacement.height=4;replacement.format=PNG_FORMAT_RGBA;
 unsigned char updated[64];for(auto& v:updated)v=255;
 const auto nested=(rom/"nested"/png.filename()).lexically_relative(fs::current_path()).string();
 assert(png_image_write_to_file(&replacement,nested.c_str(),0,updated,0,nullptr));
 assert(txfilter_reloadhirestex() && txfilter_has_hires());
 info={};assert(txfilter_hirestex(0,Checksum(0x12345678,0),nullptr,N64FormatSize(0,2),&info)&&info.width==4 && info.height==4);
 txfilter_shutdown();
 // Starting a different game with the same texture checksum must not inherit the pack.
 assert(txfilter_init(256,256,32,options,1024*1024,cache.wstring().c_str(),dump.wstring().c_str(),pack.wstring().c_str(),L"XR_OTHER_TEST",nullptr));
 assert(!txfilter_has_hires());info={};assert(!txfilter_hirestex(0,Checksum(0x12345678,0),nullptr,N64FormatSize(0,2),&info));
 txfilter_shutdown();assert(!txfilter_has_hires());
 std::cout<<"Loaded-hires API PASS: empty pack, PNG hot reload/lookup, HTS-only lookup without source folder, game isolation, shutdown; dump-capable initialization preserved\n";
}
