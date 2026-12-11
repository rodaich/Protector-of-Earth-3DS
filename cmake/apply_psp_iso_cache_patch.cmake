# Optional bounded cache for the read-only ISO backend. Apply after bounds checks.
set(_cache_root "${CMAKE_CURRENT_LIST_DIR}/../third_party/P3P3DS/core")
set(_cache_h "${_cache_root}/include/p3p3ds/vfs.hpp")
set(_cache_c "${_cache_root}/src/vfs.cpp")
configure_file("${CMAKE_CURRENT_LIST_DIR}/../runtime/ben10/psp_iso_read_cache.hpp"
               "${_cache_root}/include/p3p3ds/psp_iso_read_cache.hpp" COPYONLY)
file(READ "${_cache_h}" _hcode)
file(READ "${_cache_c}" _ccode)
function(_cache_replace var old new)
  string(FIND "${${var}}" "${old}" _offset)
  if(_offset EQUAL -1)
    message(FATAL_ERROR "Pinned ISO cache patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" _result "${${var}}")
  set(${var} "${_result}" PARENT_SCOPE)
endfunction()
if(NOT _hcode MATCHES "PSP_ISO_CACHE_PATCH")
  _cache_replace(_hcode [=[#include <cstdint>]=] [=[#include <cstdint>
#include "p3p3ds/psp_iso_read_cache.hpp" // PSP_ISO_CACHE_PATCH]=])
  _cache_replace(_hcode [=[    [[nodiscard]] std::size_t file_count() const noexcept { return files_; }]=] [=[    [[nodiscard]] std::size_t file_count() const noexcept { return files_; }
    [[nodiscard]] IsoReadCache::Stats cache_stats() const {
        std::lock_guard guard(*lock_);
        return cache_->stats();
    }]=])
  _cache_replace(_hcode [=[    std::uint64_t image_size_{};]=] [=[    std::uint64_t image_size_{};
    std::shared_ptr<IsoReadCache> cache_ = std::make_shared<IsoReadCache>();]=])
  file(WRITE "${_cache_h}" "${_hcode}")
endif()
if(NOT _ccode MATCHES "PSP_ISO_CACHE_PATCH")
  _cache_replace(_ccode [=[IsoSource(std::shared_ptr<std::ifstream> stream, std::shared_ptr<std::mutex> lock, std::uint64_t offset, std::uint64_t size)
        : stream_(std::move(stream)), lock_(std::move(lock)), offset_(offset), size_(size) {}]=] [=[IsoSource(std::shared_ptr<std::ifstream> stream, std::shared_ptr<std::mutex> lock, std::uint64_t offset, std::uint64_t size,
              std::shared_ptr<IsoReadCache> cache, std::uint64_t image_size)
        : stream_(std::move(stream)), lock_(std::move(lock)), offset_(offset), size_(size),
          cache_(std::move(cache)), image_size_(image_size) {} // PSP_ISO_CACHE_PATCH]=])
  _cache_replace(_ccode [=[        stream_->clear();
        stream_->seekg(static_cast<std::streamoff>(offset_ + offset));
        stream_->read(static_cast<char *>(destination), static_cast<std::streamsize>(length));
        return static_cast<std::size_t>(stream_->gcount());]=] [=[        #ifdef PSP_ISO_CACHE
        return cache_->read(image_size_, offset_ + offset, destination, length,
            [&](std::uint64_t pos, void *out, std::size_t n) {
                stream_->clear();
                stream_->seekg(static_cast<std::streamoff>(pos));
                stream_->read(static_cast<char *>(out), static_cast<std::streamsize>(n));
                return static_cast<std::size_t>(stream_->gcount());
            });
        #else
        stream_->clear();
        stream_->seekg(static_cast<std::streamoff>(offset_ + offset));
        stream_->read(static_cast<char *>(destination), static_cast<std::streamsize>(length));
        return static_cast<std::size_t>(stream_->gcount());
        #endif]=])
  _cache_replace(_ccode [=[    std::uint64_t offset_, size_;]=] [=[    std::uint64_t offset_, size_;
    std::shared_ptr<IsoReadCache> cache_;
    std::uint64_t image_size_;]=])
  _cache_replace(_ccode [=[return std::make_shared<IsoSource>(stream_, lock_, static_cast<std::uint64_t>(it->second.lba) * kSector, it->second.size);]=] [=[return std::make_shared<IsoSource>(stream_, lock_, static_cast<std::uint64_t>(it->second.lba) * kSector, it->second.size, cache_, image_size_);]=])
  file(WRITE "${_cache_c}" "${_ccode}")
endif()
message(STATUS "Applied optional bounded 2 MiB ISO read cache")
