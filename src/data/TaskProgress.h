#pragma once
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

namespace noven::data {
// 任务 ID 可跨模式重复。完成和追踪互斥，仅在写入成功后更新界面。
// IDs can repeat across modes. Tracking and completion are exclusive and commit after saving.
class TaskProgress final {
public:
    enum class State {None,Tracked,Completed};
    using Key=std::pair<std::string,std::string>;
    State Get(const Key& key) const{
        const auto it=entries_.find(key);
        return it==entries_.end()?State::None:it->second;
    }
    bool Load(const std::filesystem::path& path){
        path_=path;entries_.clear();writable_=false;
        std::error_code error;
        if(!std::filesystem::exists(path,error))return writable_=!error;
        std::ifstream file(path);
        decltype(entries_) next;
        std::string mode,id,status;
        while(file>>mode){
            if(!(file>>id>>status)||(mode!="regular"&&mode!="pve")||(status!="tracked"&&status!="completed"))return false;
            next[{mode,id}]=status=="tracked"?State::Tracked:State::Completed;
        }
        if(!file.eof()||file.bad())return false;
        entries_=std::move(next);return writable_=true;
    }
    bool Set(const Key& key,State state){
        if(!writable_)return false;
        auto next=entries_;
        if(state==State::None)next.erase(key);else next[key]=state;
        if(!path_.empty()){
            auto temp=path_;temp+=L".tmp";
            std::ofstream out(temp,std::ios::trunc);
            for(const auto& [k,s]:next)
                out<<k.first<<'\t'<<k.second<<'\t'<<(s==State::Tracked?"tracked":"completed")<<'\n';
            out.close();
            if(!out||!MoveFileExW(temp.c_str(),path_.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return false;
        }
        entries_=std::move(next);return true;
    }
private:
    std::filesystem::path path_;
    std::map<Key,State> entries_;
    bool writable_{true};
};
}
