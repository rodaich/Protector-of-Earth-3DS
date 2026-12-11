# Generic PSP IO ABI and range fixes for the pinned source.
set(_io_file "${CMAKE_CURRENT_LIST_DIR}/../third_party/P3P3DS/core/src/hle/iofilemgr.cpp")
file(READ "${_io_file}" _io_src)
if(NOT _io_src MATCHES "PSP.s 32-bit seek variants")
  function(_psp_io_replace old new)
    string(REPLACE "${old}" "${new}" _patched "${_io_src}")
    if(_patched STREQUAL _io_src)
      message(FATAL_ERROR "Pinned IO implementation drift; refusing generic IO patch")
    endif()
    set(_io_src "${_patched}" PARENT_SCOPE)
  endfunction()
  _psp_io_replace([=[#include <iostream>]=] [=[#include <iostream>
#include <limits>]=])
  _psp_io_replace([=[    devices_[std::move(device)] = Device{std::move(fs), writable};]=] [=[    if (!fs || device.empty() || device.back() != ':' || device.find(':') != device.size()-1u) return;
    for (auto &ch : device) ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    devices_[std::move(device)] = Device{std::move(fs), writable};]=])
  _psp_io_replace([=[    const auto path = vfs::normalize(std::string_view(prefix).substr(colon + 1)).value_or("");
    aliases_[lower(prefix.substr(0, colon + 1) + path)] = Device{std::move(fs), writable};]=] [=[    if (!fs || colon == std::string::npos || colon == 0u) return;
    const auto path = vfs::normalize(std::string_view(prefix).substr(colon + 1));
    if (!path) return; // Never turn an invalid traversal into a device-wide alias.
    aliases_[lower(prefix.substr(0, colon + 1) + *path)] = Device{std::move(fs), writable};]=])
  _psp_io_replace([=[    else if ((flags & kOpenWriteMask) != 0u && !resolved->writable) result = static_cast<std::int32_t>(SCE_ERROR_ERRNO_READ_ONLY);]=] [=[    else if ((flags & kOpenWriteMask) != 0u) {
        // The current VFS Source interface is read-only even when a mount
        // advertises writable intent. Never report a write-open as successful.
        result = static_cast<std::int32_t>(resolved->writable ? SCE_ERROR_KERNEL_UNSUPPORTED_OPERATION : SCE_ERROR_ERRNO_READ_ONLY);
    }]=])
  _psp_io_replace([=[        if (size != 0u && !rt.memory().contains(buffer, size)) return static_cast<std::int32_t>(0x800200D3u);]=] [=[        if (!f.source) return static_cast<std::int32_t>(SCE_ERROR_KERNEL_BAD_FILE_DESCRIPTOR);
        if (size != 0u && (!buffer || !rt.memory().contains(buffer, size))) return static_cast<std::int32_t>(0x800200D3u);
        if (!size || f.position >= f.source->size()) return 0;
        const auto available = f.source->size()-f.position;
        size=static_cast<std::uint32_t>(std::min<std::uint64_t>(size,available));]=])
  _psp_io_replace([=[        std::int64_t base = 0;
        if (whence == 1u) base = static_cast<std::int64_t>(f.position);
        else if (whence == 2u) base = static_cast<std::int64_t>(f.source->size());
        else if (whence != 0u) return static_cast<std::int32_t>(SCE_ERROR_KERNEL_INVALID_ARGUMENT_IO);
        const auto target = base + offset;
        if (target < 0) return static_cast<std::int32_t>(SCE_ERROR_ERRNO_INVALID_ARGUMENT);]=] [=[        if (!f.source) return static_cast<std::int32_t>(SCE_ERROR_KERNEL_BAD_FILE_DESCRIPTOR);
        std::uint64_t unsigned_base = 0;
        if (whence == 1u) unsigned_base = f.position;
        else if (whence == 2u) unsigned_base = f.source->size();
        else if (whence != 0u) return static_cast<std::int32_t>(SCE_ERROR_KERNEL_INVALID_ARGUMENT_IO);
        constexpr auto max = std::numeric_limits<std::int64_t>::max();
        if (unsigned_base > static_cast<std::uint64_t>(max))
            return static_cast<std::int32_t>(SCE_ERROR_ERRNO_INVALID_ARGUMENT);
        const auto base=static_cast<std::int64_t>(unsigned_base);
        if (offset < -base || offset > max-base)
            return static_cast<std::int32_t>(SCE_ERROR_ERRNO_INVALID_ARGUMENT);
        const auto target = base + offset;]=])
  _psp_io_replace([=[    // Async completion (uOFW do_get_async_stat).]=] [=[    // PSP's 32-bit seek variants take offset and whence in a1/a2, not a2:a3/t0.
    reg(0x68963324u, [&io, do_seek](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
        auto *f=io.get(static_cast<std::int32_t>(ctx.gpr[4]));
        if (!f || f->directory) { ctx.set_gpr(2,SCE_ERROR_KERNEL_BAD_FILE_DESCRIPTOR); return; }
        if (f->async.pending) { ctx.set_gpr(2,SCE_ERROR_KERNEL_ASYNC_BUSY); return; }
        ctx.set_gpr(2,static_cast<std::uint32_t>(do_seek(*f,static_cast<std::int32_t>(ctx.gpr[5]),ctx.gpr[6])));
    });
    reg(0x1B385D8Fu, [&io, do_seek, start_async](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
        auto *f=io.get(static_cast<std::int32_t>(ctx.gpr[4]));
        if (!f || f->directory) { ctx.set_gpr(2,SCE_ERROR_KERNEL_BAD_FILE_DESCRIPTOR); return; }
        if (f->async.pending) { ctx.set_gpr(2,SCE_ERROR_KERNEL_ASYNC_BUSY); return; }
        if (ctx.gpr[6]>2u) { ctx.set_gpr(2,SCE_ERROR_KERNEL_INVALID_ARGUMENT_IO); return; }
        start_async(*f,do_seek(*f,static_cast<std::int32_t>(ctx.gpr[5]),ctx.gpr[6]),IoManager::kCommandLatencyUs);
        ctx.set_gpr(2,0u);
    });

    // Async completion (uOFW do_get_async_stat).]=])
  _psp_io_replace([=[bool poll, bool callbacks) {
        const auto fd = static_cast<std::int32_t>(ctx.gpr[4]);
        const auto res = ctx.gpr[5];]=] [=[bool poll, bool callbacks, std::uint32_t res) {
        const auto fd = static_cast<std::int32_t>(ctx.gpr[4]);]=])
  _psp_io_replace([=[async_stat(rt, ctx, true, false);]=] [=[async_stat(rt, ctx, true, false, ctx.gpr[5]);]=])
  _psp_io_replace([=[async_stat(rt, ctx, false, false);]=] [=[async_stat(rt, ctx, false, false, ctx.gpr[5]);]=])
  _psp_io_replace([=[async_stat(rt, ctx, false, true);]=] [=[async_stat(rt, ctx, false, true, ctx.gpr[5]);]=])
  _psp_io_replace([=[    reg(0xB293727Fu, [&io]]=] [=[    reg(0xCB05F8D6u, [async_stat](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
        // sceIoGetAsyncStat(fd, poll, result): pointer is in a2, not a1.
        async_stat(rt,ctx,ctx.gpr[5]!=0u,false,ctx.gpr[6]);
    });
    reg(0xB293727Fu, [&io]]=])
  file(WRITE "${_io_file}" "${_io_src}")
endif()
message(STATUS "Applied generic PSP asynchronous IO and range fixes")
