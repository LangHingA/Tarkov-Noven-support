#pragma once
#include <windows.h>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

namespace noven::data {
// 实际建造等级按游戏模式隔离；写入成功后才发布新状态。
// Built levels are isolated by game mode and published only after a successful save.
class HideoutProgress final {
public:
    using Key = std::pair<std::string, std::string>;
    std::int64_t Get(const Key& key) const {
        const auto it = levels_.find(key);
        return it == levels_.end() ? 0 : it->second;
    }
    bool Load(const std::filesystem::path& path) {
        path_ = path; levels_.clear(); writable_ = false;
        std::error_code error;
        if (!std::filesystem::exists(path, error)) return writable_ = !error;
        std::ifstream file(path);
        decltype(levels_) next;
        std::string mode, station; std::int64_t level{};
        while (file >> mode) {
            if (!(file >> station >> level) || !Valid({mode, station}) || level <= 0
                || !next.emplace(Key{mode, station}, level).second) return false;
        }
        if (!file.eof() || file.bad()) return false;
        levels_ = std::move(next); return writable_ = true;
    }
    bool Set(const Key& key, std::int64_t level) {
        if (!writable_ || !Valid(key) || level < 0) return false;
        auto next = levels_;
        if (level == 0) next.erase(key); else next[key] = level;
        if (!path_.empty()) {
            auto temp = path_; temp += L".tmp";
            std::ofstream out(temp, std::ios::trunc);
            for (const auto& [k, value] : next) out << k.first << '\t' << k.second << '\t' << value << '\n';
            out.close();
            if (!out || !MoveFileExW(temp.c_str(), path_.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return false;
        }
        levels_ = std::move(next); return true;
    }
private:
    static bool Valid(const Key& key) {
        return (key.first == "regular" || key.first == "pve" || key.first == "pvp-season")
            && !key.second.empty() && key.second.find_first_not_of(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") == std::string::npos;
    }
    std::filesystem::path path_;
    std::map<Key, std::int64_t> levels_;
    bool writable_{true};
};
}
