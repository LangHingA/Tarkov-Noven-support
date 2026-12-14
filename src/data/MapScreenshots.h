#pragma once
#include "data/MapReference.h"
#include <charconv>
#include <filesystem>
#include <optional>
#include <set>

namespace noven::data {
// ????????????????????????
// Parse native filenames only, without interpreting orientation or the trailing scalar.
inline std::optional<MapWorldPosition> ScreenshotPosition(std::wstring_view name){
    if(name.size()<24||name.size()>255||!name.ends_with(L".png"))return {};
    std::string ascii;
    for(auto c:name){if(c>127)return {};ascii.push_back(static_cast<char>(c));}
    std::string_view s(ascii);
    for(char c:std::string_view("0000-00-00[00-00]_")){
        if(c=='0'?(s.front()<'0'||s.front()>'9'):s.front()!=c)return {};
        s.remove_prefix(1);
    }
    double values[8]{};
    for(int i=0;i<8;++i){
        if(i){
            const char delimiter=i==3||i==7?'_':',';
            if(!s.starts_with(delimiter))return {};
            s.remove_prefix(1);
            while(s.starts_with(' '))s.remove_prefix(1);
        }
        auto [end,ec]=std::from_chars(s.data(),s.data()+s.size(),values[i]);
        if(ec!=std::errc{}||!std::isfinite(values[i]))return {};
        s.remove_prefix(end-s.data());
    }
    if(s.starts_with(" (")){
        s.remove_prefix(2);
        auto n=s.find_first_not_of("0123456789");
        if(!n||s.substr(n)!=").png")return {};
    }else if(s!=".png")return {};
    return MapWorldPosition{values[0],values[1],values[2]};
}

class MapScreenshots {
    std::filesystem::path directory_;
    std::optional<std::filesystem::file_time_type> modified_;
    std::set<std::wstring> known_;
public:
    bool unavailable{};
    explicit MapScreenshots(std::filesystem::path directory):directory_(std::move(directory)){Poll();}
    std::optional<MapWorldPosition> Poll(){
        namespace fs=std::filesystem;
        std::error_code ec;
        const auto modified=fs::last_write_time(directory_,ec);
        unavailable=bool(ec);
        if(ec||modified_==modified)return {};
        // ?????????????????????????
        // Baseline existing names so edits and deletions never replay old positions.
        std::set<std::wstring> names;
        std::optional<MapWorldPosition> latest;
        auto newest=fs::file_time_type::min();
        for(fs::directory_iterator it(directory_,ec),end;!ec&&it!=end;it.increment(ec)){
            const auto name=it->path().filename().wstring();
            if(!name.ends_with(L".png")||!it->is_regular_file(ec))continue;
            names.insert(name);
            if(!modified_||known_.contains(name))continue;
            if(auto position=ScreenshotPosition(name)){
                auto time=it->last_write_time(ec);
                if(!ec&&time>=newest){newest=time;latest=position;}
            }
        }
        if(ec){unavailable=true;return {};}
        known_=std::move(names);
        modified_=modified;
        return latest;
    }
};
}
