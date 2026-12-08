#pragma once
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
namespace caro::pixel {
// Separate UI defaults; never modifies a saved match. Missing/invalid file = defaults.
struct Preferences { int theme{0}; bool block{false},sound{true}; };
inline Preferences readPreferences(const std::filesystem::path& path="pixel_settings.dat"){
    std::ifstream in(path);std::string magic,extra;int version=0,theme=0,block=0,sound=0;
    if(!(in>>magic>>version>>theme>>block>>sound)||magic!="CARO_PIXEL_SETTINGS"||version!=1||theme<0||theme>2||(block!=0&&block!=1)||(sound!=0&&sound!=1)||(in>>extra))return {};
    return {theme,block!=0,sound!=0};
}
inline bool writePreferences(const Preferences& p,const std::filesystem::path& path="pixel_settings.dat"){
    if(p.theme<0||p.theme>2)return false;
    auto temp=path;temp+=".tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    std::ofstream out(temp,std::ios::trunc);if(!out)return false;
    out<<"CARO_PIXEL_SETTINGS 1 "<<p.theme<<' '<<p.block<<' '<<p.sound<<'\n';out.close();
    std::error_code ec;if(!out){std::filesystem::remove(temp,ec);return false;}
    std::filesystem::rename(temp,path,ec);if(ec){std::filesystem::remove(temp,ec);return false;}return true;
}
}
