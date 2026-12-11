# Bounds-check the generic ISO9660 reader, independent of any title content.
set(_vfs_root "${CMAKE_CURRENT_LIST_DIR}/../third_party/P3P3DS/core")
set(_h "${_vfs_root}/include/p3p3ds/vfs.hpp")
set(_c "${_vfs_root}/src/vfs.cpp")
file(READ "${_h}" _iso_h)
file(READ "${_c}" _iso_c)
if(NOT _iso_h MATCHES "image_size_")
  set(_a [=[    std::shared_ptr<std::ifstream> stream_;]=])
  set(_b [=[    std::uint64_t image_size_{};
    std::shared_ptr<std::ifstream> stream_;]=])
  string(REPLACE "${_a}" "${_b}" _new "${_iso_h}")
  if(_new STREQUAL _iso_h)
    message(FATAL_ERROR "ISO VFS header drift")
  endif()
  file(WRITE "${_h}" "${_new}")
endif()
if(NOT _iso_c MATCHES "ISO directory extent outside image")
  function(_iso_replace old new)
    string(REPLACE "${old}" "${new}" _patched "${_iso_c}")
    if(_patched STREQUAL _iso_c)
      message(FATAL_ERROR "ISO VFS implementation drift")
    endif()
    set(_iso_c "${_patched}" PARENT_SCOPE)
  endfunction()
  _iso_replace([=[    std::uint8_t pvd[kSector];
    stream_->seekg(16 * kSector);]=] [=[    stream_->seekg(0, std::ios::end);
    const auto end=stream_->tellg();
    if (end < 0) throw std::runtime_error("cannot size ISO image");
    image_size_=static_cast<std::uint64_t>(end);
    std::uint8_t pvd[kSector];
    stream_->seekg(16 * kSector);]=])
  _iso_replace([=[    if (stream_->gcount() != kSector || std::memcmp(pvd + 1, "CD001", 5) != 0)]=] [=[    if (stream_->gcount() != kSector || pvd[0]!=1u || pvd[6]!=1u || std::memcmp(pvd + 1, "CD001", 5) != 0)]=])
  _iso_replace([=[    nodes_[""] = Node{"", true, le32(root + 2), le32(root + 10), {}};]=] [=[    if (root[0]<34u || !(root[25]&2u)) throw std::runtime_error("invalid ISO root directory record");
    nodes_[""] = Node{"", true, le32(root + 2), le32(root + 10), {}};]=])
  _iso_replace([=[    if (depth > 32) return;
    std::vector<std::uint8_t> data(size);]=] [=[    if (depth > 32) throw std::runtime_error("ISO directory nesting limit exceeded");
    const auto extent=static_cast<std::uint64_t>(lba)*kSector;
    if (extent>image_size_ || size>image_size_-extent)
        throw std::runtime_error("ISO directory extent outside image");
    // Bound a single directory allocation on a memory-constrained host.
    if (size>16u*1024u*1024u) throw std::runtime_error("ISO directory too large");
    std::vector<std::uint8_t> data(size);]=])
  _iso_replace([=[    std::uint32_t offset = 0;
    while (offset < data.size()) {]=] [=[    if (stream_->gcount()!=static_cast<std::streamsize>(size))
        throw std::runtime_error("short ISO directory read");
    std::uint32_t offset = 0;
    while (offset < data.size()) {]=])
  _iso_replace([=[        if (offset + length > data.size() || length < 34u) break;]=] [=[        if (length < 34u || length > data.size()-offset || length>kSector-(offset%kSector))
            throw std::runtime_error("invalid ISO directory record length");]=])
  _iso_replace([=[        const std::uint8_t name_length = record[32];
        if (name_length == 1u]=] [=[        const std::uint8_t name_length = record[32];
        if (name_length==0u || name_length>length-33u)
            throw std::runtime_error("invalid ISO record name length");
        if (name_length == 1u]=])
  _iso_replace([=[        const bool directory = (record[25] & 2u) != 0u;]=] [=[        if (name.empty() || name.find('/')!=std::string::npos || name.find('\\')!=std::string::npos || name.find('\0')!=std::string::npos)
            throw std::runtime_error("invalid ISO file name");
        const auto file_extent=static_cast<std::uint64_t>(le32(record+2))*kSector;
        const auto file_size=le32(record+10);
        if (file_extent>image_size_ || file_size>image_size_-file_extent)
            throw std::runtime_error("ISO file extent outside image");
        if (record[25]&0x80u) throw std::runtime_error("unsupported ISO multi-extent file");
        const bool directory = (record[25] & 2u) != 0u;]=])
  _iso_replace([=[        nodes_[key].children.push_back(child);]=] [=[        if (nodes_.contains(child) || nodes_.size()>=100000u)
            throw std::runtime_error("duplicate ISO entry or directory entry limit");
        nodes_[key].children.push_back(child);]=])
  file(WRITE "${_c}" "${_iso_c}")
endif()
message(STATUS "Applied generic ISO9660 extent and record validation")
