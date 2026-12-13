#pragma once
// Portable workspace contract. The eventual ASI host supplies its own absolute
// module path (GetModuleFileNameW(hHudimizer)), never the game's current directory.
#include "txd_surface.hpp"
#include <filesystem>
#include <optional>
namespace safs {
class Workspace {
    std::filesystem::path root_;
    std::optional<Surface> current_;
    unsigned page_=44;
public:
    bool attach(const std::filesystem::path& asi) {
        clear();root_.clear();
        if(!asi.is_absolute()||!asi.has_filename())return false;
        root_=asi.parent_path()/"hudimizer";return true;
    }
    const std::filesystem::path& root()const{return root_;}
    void clear(){current_.reset();page_=44;}
    bool load(unsigned page){
        if(root_.empty()||page>=44){clear();return false;}
        if(current_&&page_==page)return true;
        const std::string id{char('0'+page/10),char('0'+page%10)};
        Surface candidate;
        if(!load_txd_page(root_/id,page,candidate)){clear();return false;}
        current_=std::move(candidate);page_=page;return true;
    }
    const Surface* current()const{return current_?&*current_:nullptr;}
    unsigned page()const{return page_;}
};
}
