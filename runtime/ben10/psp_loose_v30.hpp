#pragma once
// Host-built index: immutable disc tree, O(log n) lookup, no SD directory
// scans. Original byte ranges are exposed to the guest, not renamed assets.
#include "p3p3ds/vfs.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <limits>
#include <stdexcept>
#ifdef PSP_GE_V39
#include "psp_read_ahead_v39.hpp"
#endif
namespace ben10::v30 {
class LooseDisc final : public p3p3ds::vfs::FileSystem {
    using Source=p3p3ds::vfs::Source;
    using Entry=p3p3ds::vfs::Entry;
    struct Node { Entry entry;std::string path;std::vector<std::string> children; };
    std::filesystem::path root_;
    std::map<std::string,Node> nodes_;
#ifdef PSP_GE_V39
    std::shared_ptr<psp::v39::ReadAhead> prefetch_;
#endif
    struct File final : Source {
        mutable std::mutex lock;
        mutable std::FILE *file{};
        std::uint64_t length{};
        mutable std::uint64_t position{};
#ifdef PSP_GE_V39
        std::shared_ptr<psp::v39::ReadAhead> prefetch;
        std::shared_ptr<const psp::v39::ReadAhead::File> prefetch_file;
        mutable std::uint64_t last_end_{~std::uint64_t(0)};
        void enable(const std::shared_ptr<psp::v39::ReadAhead>& worker,const std::filesystem::path& p){
            if(worker&&worker->active())try{
                prefetch_file=std::make_shared<const psp::v39::ReadAhead::File>(psp::v39::ReadAhead::File{p.string(),length});prefetch=worker;
            }catch(const std::bad_alloc&){}
        }
#endif
        File(const std::filesystem::path &p,std::uint64_t n):file(std::fopen(p.string().c_str(),"rb")),length(n) {}
        ~File() override {if(file)std::fclose(file);}
        std::uint64_t size()const override{return length;}
        std::size_t read(std::uint64_t off,void *dst,std::size_t n)const override {
            if(!file||off>=length||off>static_cast<std::uint64_t>(std::numeric_limits<long>::max()))return 0;
            n=static_cast<std::size_t>(std::min<std::uint64_t>(n,length-off));
            std::lock_guard<std::mutex> guard(lock);
#ifdef PSP_GE_V39
            if(prefetch && prefetch->get(prefetch_file,off,dst,n)){
                last_end_=off+n;prefetch->next(prefetch_file,last_end_);return n;
            }
            const bool sequential=last_end_==off;
#endif
            if(position!=off && std::fseek(file,static_cast<long>(off),SEEK_SET))return 0;
            const auto got=std::fread(dst,1,n,file);position=off+got;
#ifdef PSP_GE_V39
            last_end_=off+got;
            // Avoid speculative SD traffic for random small reads.
            if(prefetch && got==n && (sequential || n>=psp::v39::ReadAhead::block))prefetch->next(prefetch_file,last_end_);
#endif
            return got;
        }
    };
    static std::string upper(std::string_view s) {
        std::string k(s);for(auto &c:k)c=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));return k;
    }
    static std::uint32_t read32(std::FILE *f) {
        unsigned char b[4];if(std::fread(b,1,4,f)!=4)throw std::runtime_error("Truncated resources.index");
        return std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);
    }
    const Node *find(std::string_view path)const {
        const auto normalized=p3p3ds::vfs::normalize(path);if(!normalized)return nullptr;
        auto it=nodes_.find(upper(*normalized));return it==nodes_.end()?nullptr:&it->second;
    }
public:
#ifdef PSP_GE_V39
    bool enable_prefetch(){
        if(prefetch_&&prefetch_->active())return true;
        try{
            auto worker=std::make_shared<psp::v39::ReadAhead>();
            if(!worker->start())return false;
            prefetch_=std::move(worker);return true;
        }catch(const std::bad_alloc&){return false;}
    }
    psp::v39::ReadAhead::Stats prefetch_stats() const{return prefetch_?prefetch_->stats():psp::v39::ReadAhead::Stats{};}
#endif
    explicit LooseDisc(std::filesystem::path root):root_(std::move(root)) {
        struct Close {void operator()(std::FILE *f)const noexcept {std::fclose(f);}};
        using F=std::unique_ptr<std::FILE,Close>;
        F f(std::fopen((root_.parent_path()/"resources.index").string().c_str(),"rb"));
        if(!f)throw std::runtime_error("resources.index missing; copy the V30 index next to resources/");
        char magic[8];if(std::fread(magic,1,8,f.get())!=8||std::string_view(magic,8)!="PSPLS030")throw std::runtime_error("Invalid resources.index");
        const auto count=read32(f.get());if(count>99999u)throw std::runtime_error("Too many loose resources");
        nodes_.emplace("",Node{Entry{"",true,0},"",{}});
        std::size_t total=0;
        for(std::uint32_t i=0;i<count;++i) {
            const auto n=read32(f.get()),flags=read32(f.get()),size=read32(f.get());
            if(!n||n>1024||flags>1||(flags&&size)||size>0x7fffffffu||(total+=n)>16u*1024u*1024u)throw std::runtime_error("Invalid loose resource entry");
            std::string path(n,'\0');if(std::fread(path.data(),1,n,f.get())!=n)throw std::runtime_error("Resource path truncated");
            const auto norm=p3p3ds::vfs::normalize(path);
            if(!norm||*norm!=path||path.front()=='/'||path.find(':')!=std::string::npos||path.find('\\')!=std::string::npos||path.find('\0')!=std::string::npos)throw std::runtime_error("Unsafe loose resource path");
            const auto slash=path.rfind('/'),namepos=slash==std::string::npos?0:slash+1;
            const auto key=upper(path),parent=upper(path.substr(0,namepos?namepos-1:0));
            auto it=nodes_.find(parent);
            if(it==nodes_.end()||!it->second.entry.directory||nodes_.contains(key)||namepos>=path.size())throw std::runtime_error("Invalid resource hierarchy");
            it->second.children.push_back(key);
            nodes_.emplace(key,Node{Entry{path.substr(namepos),flags!=0,size},path,{}});
        }
        if(std::fgetc(f.get())!=EOF)throw std::runtime_error("Trailing resources.index data");
    }
    std::shared_ptr<const Source> open(std::string_view p)const override {
        auto *n=find(p);if(!n||n->entry.directory)return {};
        auto source=std::make_shared<File>(root_/n->path,n->entry.size);
        if(!source->file)return {};
        // Reject incomplete SD copies instead of returning zero-filled data.
        if(std::fseek(source->file,0,SEEK_END)||std::ftell(source->file)!=static_cast<long>(n->entry.size))return {};
        source->position=n->entry.size;
#ifdef PSP_GE_V39
        source->enable(prefetch_,root_/n->path);
#endif
        return source;
    }
    std::optional<Entry> stat(std::string_view p)const override {
        if(auto *n=find(p))return n->entry;
        return std::nullopt;
    }
    std::optional<std::vector<Entry>> list(std::string_view p)const override {
        const auto *n=find(p);if(!n||!n->entry.directory)return std::nullopt;
        std::vector<Entry> result;result.reserve(n->children.size());
        for(const auto &k:n->children)result.push_back(nodes_.at(k).entry);
        return result;
    }
};
}
