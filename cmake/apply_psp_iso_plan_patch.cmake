# Add plan configuration and bounded trace export under the V6 flag.
set(_v6_h "${BEN10_P3P3DS_ROOT}/core/include/p3p3ds/vfs.hpp")
file(READ "${_v6_h}" _v6)
if(NOT _v6 MATCHES "PSP_ISO_PLAN_API")
  set(_old [=[    [[nodiscard]] IsoReadCache::Stats cache_stats() const {]=])
  set(_new [=[    // PSP_ISO_PLAN_API
#ifdef PSP_ISO_PLAN_V6
    void configure_iso_plan(const std::uint64_t *blocks, std::size_t count, std::uint64_t expected_size) {
        std::lock_guard guard(*lock_);
        cache_->configure_plan(blocks, expected_size==image_size_ ? count : 0);
    }
    [[nodiscard]] std::uint64_t iso_image_size() const noexcept { return image_size_; }
    [[nodiscard]] auto iso_trace() const {
        std::lock_guard guard(*lock_);
        return cache_->trace(); // copy under lock
    }
    [[nodiscard]] std::size_t iso_plan_count() const {
        std::lock_guard guard(*lock_);
        return cache_->plan_count();
    }
#endif
    [[nodiscard]] IsoReadCache::Stats cache_stats() const {]=])
  string(FIND "${_v6}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "V6 ISO cache API drift")
  endif()
  string(REPLACE "${_old}" "${_new}" _v6 "${_v6}")
  file(WRITE "${_v6_h}" "${_v6}")
endif()
