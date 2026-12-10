# Generic scheduler lifecycle extension for the pinned PSP HLE core.
# Refuse to patch an incompatible upstream implementation.
set(_thread_root "${CMAKE_CURRENT_LIST_DIR}/../third_party/P3P3DS/core")
set(_h "${_thread_root}/include/p3p3ds/hle/threadman.hpp")
set(_c "${_thread_root}/src/hle/threadman.cpp")
file(READ "${_h}" _header)
set(_decl [=[    std::int32_t terminate_thread(psprecomp::Runtime &rt, std::int32_t uid, bool delete_after);
]=])
if(NOT _header MATCHES "std::int32_t terminate_thread")
  set(_anchor [=[    std::int32_t delete_thread(std::int32_t uid);]=])
  string(REPLACE "${_anchor}" "${_decl}${_anchor}" _new "${_header}")
  if(_new STREQUAL _header)
    message(FATAL_ERROR "ThreadManager header drift; cannot apply lifecycle patch")
  endif()
  file(WRITE "${_h}" "${_new}")
endif()
file(READ "${_c}" _source)
if(NOT _source MATCHES "ThreadManager::terminate_thread")
  set(_anchor [=[std::int32_t ThreadManager::delete_thread(std::int32_t uid) {]=])
  set(_impl [=[std::int32_t ThreadManager::terminate_thread(psprecomp::Runtime &rt, std::int32_t uid, bool delete_after) {
    if (uid == 0 || uid == current_thread_id_) return SCE_KERNEL_ERROR_ILLEGAL_THID;
    auto *t = get_thread(uid);
    if (!t) return SCE_KERNEL_ERROR_UNKNOWN_THID;
    const bool inactive = t->status == InternalThreadState::Dormant || t->status == InternalThreadState::Stopped;
    if (inactive && !delete_after) return SCE_KERNEL_ERROR_DORMANT;
    if (!inactive) {
        constexpr auto terminated = kernel_error(0x800201ACu);
        // Unlink first: a terminated waiter must not consume future signals.
        remove_from_object(*t);
        remove_ready(uid);
        t->wait = {};
        t->callback.reset();
        t->callback_pending_run = false;
        t->guest_calls.clear();
        t->suspended = false;
        t->status = InternalThreadState::Stopped;
        t->exit_status = terminated;
        t->current_priority = t->initial_priority;
        // Wake any observer waiting for this thread's exit, including a
        // callback-enabled waiter currently scheduled to run its callback.
        std::vector<std::int32_t> observers;
        for (auto &[other_uid, other] : threads_)
            if (other_uid != uid && other.wait.type == WaitType::ThreadEnd && other.wait.object == uid)
                observers.push_back(other_uid);
        for (auto observer : observers) wake(rt, observer, terminated);
        // Match the scheduler's normal exit path: regular mutexes are released;
        // lightweight mutexes residing in guest memory remain unchanged.
        for (auto &[mutex_uid, mutex] : mutexes_) {
            if (mutex.count == 0 || mutex.owner != uid) continue;
            mutex.count = 0;
            mutex.owner = 0;
            release_mutex_waiters(rt, mutex);
        }
        rt.event("thread_terminate", {{"uid",u(uid)}, {"delete",delete_after ? 1u : 0u}});
    }
    if (delete_after) return delete_thread(uid);
    return 0;
}

]=])
  string(REPLACE "${_anchor}" "${_impl}${_anchor}" _new "${_source}")
  if(_new STREQUAL _source)
    message(FATAL_ERROR "ThreadManager implementation drift; cannot apply lifecycle patch")
  endif()
  set(_source "${_new}")
endif()
# Thread deletion invalidates callbacks owned by that UID as well.
if(NOT _source MATCHES "Thread deletion invalidates owned callbacks")
  set(_old [=[    remove_ready(uid);
    threads_.erase(uid);
    return 0;
}]=])
  set(_new [=[    remove_ready(uid);
    // Thread deletion invalidates owned callbacks.
    for (auto it = callbacks_.begin(); it != callbacks_.end();) {
        if (it->second.owner_thread_uid == uid) it = callbacks_.erase(it);
        else ++it;
    }
    threads_.erase(uid);
    return 0;
}]=])
  string(REPLACE "${_old}" "${_new}" _patched "${_source}")
  if(_patched STREQUAL _source)
    message(FATAL_ERROR "Thread deletion implementation drift; refusing cleanup patch")
  endif()
  set(_source "${_patched}")
endif()
# A terminated thread is dormant from the guest's perspective and can restart.
if(NOT _source MATCHES "Restarting a stopped thread")
  set(_old [=[    if (target->status != InternalThreadState::Dormant) return SCE_KERNEL_ERROR_NOT_DORMANT;]=])
  set(_new [=[    // Restarting a stopped thread is legal.
    if (target->status != InternalThreadState::Dormant && target->status != InternalThreadState::Stopped)
        return SCE_KERNEL_ERROR_NOT_DORMANT;]=])
  string(REPLACE "${_old}" "${_new}" _patched "${_source}")
  if(_patched STREQUAL _source)
    message(FATAL_ERROR "Thread start implementation drift; refusing restart patch")
  endif()
  set(_source "${_patched}")
  set(_old [=[    target->context = psprecomp::AllegrexContext{};
    target->context.pc = target->entry_pc;]=])
  set(_new [=[    if (target->status == InternalThreadState::Stopped) {
        target->entry_executed = false;
        target->callback.reset();
        target->callback_pending_run = false;
        target->guest_calls.clear();
        target->suspended = false;
        if ((target->attributes & kThreadAttrNoFillStack) == 0u)
            for (std::uint32_t offset = 0; offset < target->stack_size; offset += 4u)
                memory.store32(target->stack_address + offset, 0xFFFFFFFFu);
        const auto k0 = target->stack_top - 256u;
        memory.zero(k0, 256u);
        memory.store32(target->stack_address, static_cast<std::uint32_t>(thid));
        memory.store32(k0 + 0xC0u, static_cast<std::uint32_t>(thid));
        memory.store32(k0 + 0xC8u, target->stack_address);
        memory.store32(k0 + 0xF8u, 0xFFFFFFFFu);
        memory.store32(k0 + 0xFCu, 0xFFFFFFFFu);
    }
    target->context = psprecomp::AllegrexContext{};
    target->context.pc = target->entry_pc;]=])
  string(REPLACE "${_old}" "${_new}" _patched "${_source}")
  if(_patched STREQUAL _source)
    message(FATAL_ERROR "Thread context implementation drift; refusing stack reset patch")
  endif()
  set(_source "${_patched}")
endif()
file(WRITE "${_c}" "${_source}")
message(STATUS "Applied generic PSP thread termination and callback cleanup")
