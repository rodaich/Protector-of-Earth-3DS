set(_pack_src "${BEN10_P3P3DS_ROOT}/core/src/vfs.cpp")
file(READ "${_pack_src}" _pack_c)
if(NOT _pack_c MATCHES "PSPRPK08")
  set(_anchor [=[    image_size_=static_cast<std::uint64_t>(end);]=])
  set(_replacement [=[    image_size_=static_cast<std::uint64_t>(end);
#ifdef PSP_RESOURCE_PACK_V8
    stream_->seekg(0);
    std::uint8_t header[16]{};
    stream_->read(reinterpret_cast<char*>(header),16);
    if (stream_->gcount()==16 && std::memcmp(header,"PSPRPK08",8)==0) {
        const auto count=le32(header+8), bytes=le32(header+12);
        if(count>99999u || bytes>16u*1024u*1024u || 16ull+bytes>image_size_)
            throw std::runtime_error("invalid resource pack index");
        const auto payload=(16ull+bytes+kSector-1)/kSector*kSector;
        std::uint64_t pos=16;
        nodes_[""]=Node{"",true,0,0,{}};
        for(std::uint32_t i=0;i<count;++i) {
            std::uint8_t rec[16]{};
            if(pos+16>16ull+bytes) throw std::runtime_error("truncated resource index");
            stream_->read(reinterpret_cast<char*>(rec),16);
            const auto n=le32(rec), flags=le32(rec+4), lba=le32(rec+8), len=le32(rec+12);
            pos+=16;
            if(stream_->gcount()!=16 || !n || n>1024 || pos+n>16ull+bytes || flags>1)
                throw std::runtime_error("invalid resource record");
            std::string path(n,'\0');
            stream_->read(path.data(),n); pos+=n;
            if(stream_->gcount()!=n || path.find('\\')!=std::string::npos || path.find(':')!=std::string::npos || path.find('\0')!=std::string::npos)
                throw std::runtime_error("invalid resource path");
            const auto slash=path.rfind('/');
            const auto name=slash==std::string::npos?path:path.substr(slash+1);
            const auto parent=slash==std::string::npos?std::string{}:upper(path.substr(0,slash));
            const auto key=upper(path);
            const auto off=static_cast<std::uint64_t>(lba)*kSector;
            if(name.empty() || name=="." || name==".." || path.front()=='/' || !nodes_.contains(parent) || !nodes_.at(parent).directory || nodes_.contains(key) ||
                (flags ? (lba||len) : (off<payload || off>image_size_ || len>image_size_-off)))
                throw std::runtime_error("invalid resource extent or hierarchy");
            nodes_[parent].children.push_back(key);
            nodes_[key]=Node{name,flags!=0,lba,len,{}};
            if(!flags) ++files_;
        }
        if(pos!=16ull+bytes) throw std::runtime_error("resource index size mismatch");
        return;
    }
    stream_->clear();
#endif
]=])
  string(REPLACE "${_anchor}" "${_replacement}" _patched "${_pack_c}")
  if(_patched STREQUAL _pack_c)
    message(FATAL_ERROR "Resource pack VFS patch drift")
  endif()
  file(WRITE "${_pack_src}" "${_patched}")
endif()
