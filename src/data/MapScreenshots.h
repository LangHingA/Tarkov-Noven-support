#pragma once
#include "data/MapReference.h"
#include <windows.h>
#include <charconv>
#include <filesystem>
#include <optional>
#include <set>

namespace noven::data {
// 只解析原生截图文件名，不解释朝向和末尾标量。
// Parse native filenames only, without interpreting orientation or the trailing scalar.
inline std::optional<MapWorldPosition> ScreenshotPosition(std::wstring_view name){
    if(name.size()<24||name.size()>255||!name.ends_with(L".png"))return {};
    std::string ascii;
    for(auto c:name){if(c>127)return {};ascii.push_back(static_cast<char>(c));}
    std::string_view s(ascii);
    s.remove_suffix(4);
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
        if(!n||n==s.npos||s.substr(n)!=")")return {};
    }else if(!s.empty())return {};
    return MapWorldPosition{values[0],values[1],values[2]};
}

class MapScreenshots {
    std::filesystem::path directory_;
    HANDLE change_{INVALID_HANDLE_VALUE};
    void Close(){
        if(change_!=INVALID_HANDLE_VALUE)FindCloseChangeNotification(change_);
        change_=INVALID_HANDLE_VALUE;
    }
    std::set<std::wstring> known_;
public:
    bool unavailable{};
    MapScreenshots(const MapScreenshots&)=delete;
    MapScreenshots& operator=(const MapScreenshots&)=delete;
    ~MapScreenshots(){Close();}
    explicit MapScreenshots(std::filesystem::path directory):directory_(std::move(directory)){Poll();}
    std::optional<MapWorldPosition> Poll(){
        namespace fs=std::filesystem;
        std::error_code ec;
        if(change_==INVALID_HANDLE_VALUE){
            change_=FindFirstChangeNotificationW(directory_.c_str(),FALSE,FILE_NOTIFY_CHANGE_FILE_NAME);
            unavailable=change_==INVALID_HANDLE_VALUE;
            if(unavailable)return {};
        }else{
            const auto status=WaitForSingleObject(change_,0);
            if(status==WAIT_TIMEOUT)return {};
            if(status!=WAIT_OBJECT_0||!FindNextChangeNotification(change_)){
                Close();unavailable=true;return {};
            }
        }
        // 首次扫描只建立基线，避免修改或删除文件时重放旧位置。
        // Baseline existing names so edits and deletions never replay old positions.
        std::set<std::wstring> names;
        std::optional<MapWorldPosition> latest;
        auto newest=fs::file_time_type::min();
        for(fs::directory_iterator it(directory_,ec),end;!ec&&it!=end;it.increment(ec)){
            const auto name=it->path().filename().wstring();
            if(!name.ends_with(L".png")||!it->is_regular_file(ec))continue;
            names.insert(name);
            if(known_.contains(name))continue;
            if(auto position=ScreenshotPosition(name)){
                auto time=it->last_write_time(ec);
                if(!ec&&time>=newest){newest=time;latest=position;}
            }
        }
        if(ec){Close();unavailable=true;return {};}
        known_=std::move(names);
        return latest;
    }
};
}
