#include "ben10_hle_services.hpp"
#include "ben10_hle_modules.hpp"
#include "psp_ge_hle_renderer.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "p3p3ds/ge/renderer.hpp"
#include "psprecomp/guest_memory.hpp"
#include "psprecomp/runtime.hpp"

#include <bit>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <string>
#include <cstdio>

namespace {
struct GeCapture { unsigned triangles{}; unsigned states{}; unsigned primitives[7]{}; unsigned texture_draws{}; std::uint32_t last_texture_enable{},last_vtype{},last_texaddr{},last_texsize{},last_texformat{}; unsigned last_uv_format{}; unsigned alpha_test_enabled{},alpha_test_function{},alpha_test_reference{},alpha_test_mask{}; unsigned alpha_blend_enabled{},blend_equation{},blend_source_factor{},blend_destination_factor{}; };
void capture_triangle(void *user, const PoeGePipelineVertex *,
                      const PoeGePipelineVertex *, const PoeGePipelineVertex *) {
    ++static_cast<GeCapture *>(user)->triangles;
}
void capture_state(void *user, psprecomp::GuestMemory &,
                   const p3p3ds::ge::GeRegisters &registers, const PoeGeState &state, const ben10::PspGeHleTextureView &texture) {
    auto &capture=*static_cast<GeCapture *>(user);
    ++capture.states;
    capture.last_texture_enable=registers.reg[0x1E];
    capture.last_vtype=registers.reg[0x12];
    capture.last_texaddr=registers.reg[0xA0];
    capture.last_texsize=registers.reg[0xB8];
    capture.last_texformat=registers.reg[0xC3];
    capture.last_uv_format=state.vertex_layout.texcoord_type;
    capture.alpha_test_enabled=state.alpha_test_enabled;
    capture.alpha_test_function=state.alpha_test_function;
    capture.alpha_test_reference=state.alpha_test_reference;
    capture.alpha_test_mask=state.alpha_test_mask;
    capture.alpha_blend_enabled=state.alpha_blend_enabled;
    capture.blend_equation=state.blend_equation;
    capture.blend_source_factor=state.blend_source_factor;
    capture.blend_destination_factor=state.blend_destination_factor;
    assert(state.has_vertex_type && state.vertex_layout_valid);
    if(state.has_primitive && state.primitive_type<7u) ++capture.primitives[state.primitive_type];
    assert(state.morph_weights[0]==1.0f);
    if(texture.valid) {
        ++capture.texture_draws;
        assert(texture.width==2u && texture.height==2u);
        assert(texture.size==16u);
    }
}
std::uint32_t f24(float value) {
    std::uint32_t bits{}; std::memcpy(&bits,&value,sizeof(bits)); return bits>>8u;
}
}
int main() {
    psprecomp::Runtime runtime;
    p3p3ds::KernelState kernel;
    GeCapture ge_capture{};
    ben10::register_psp_hle_modules(runtime, kernel, &capture_triangle, &ge_capture, &capture_state, &ge_capture);

    // The three title-required InterruptManager imports retain per-kernel
    // subinterrupt state, validate the PSP ABI and reject invalid transitions.
    ben10::register_extra_psp_hle_services(runtime, kernel);
    constexpr std::uint32_t subintr_handler = 0x08000600u;
    runtime.memory().store32(subintr_handler, 0x03E00008u); // mapped guest code word
    psprecomp::AllegrexContext intr_ctx{};
    intr_ctx.gpr[4] = 5u; // interrupt number
    intr_ctx.gpr[5] = 2u; // subinterrupt
    intr_ctx.gpr[6] = subintr_handler;
    intr_ctx.gpr[7] = 0x08000700u; // opaque callback argument, retained verbatim
    runtime.invoke_import("InterruptManager", 0xCA04A2B9u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0u);

    // Duplicate registration must not overwrite the original callback tuple.
    intr_ctx = {};
    intr_ctx.gpr[4] = 5u; intr_ctx.gpr[5] = 2u;
    intr_ctx.gpr[6] = subintr_handler + 4u; intr_ctx.gpr[7] = 0x08000704u;
    runtime.invoke_import("InterruptManager", 0xCA04A2B9u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0x800200D2u);

    // Enable transitions the registered entry to enabled; repeated enable is
    // idempotent and remains successful.
    intr_ctx = {};
    intr_ctx.gpr[4] = 5u; intr_ctx.gpr[5] = 2u;
    runtime.invoke_import("InterruptManager", 0xFB8E22ECu, intr_ctx);
    assert(intr_ctx.gpr[2] == 0u);
    intr_ctx = {};
    intr_ctx.gpr[4] = 5u; intr_ctx.gpr[5] = 2u;
    runtime.invoke_import("InterruptManager", 0xFB8E22ECu, intr_ctx);
    assert(intr_ctx.gpr[2] == 0u);

    // Disable preserves the registration and can be reversed by enable.
    intr_ctx = {};
    intr_ctx.gpr[4] = 5u; intr_ctx.gpr[5] = 2u;
    runtime.invoke_import("InterruptManager", 0x8A389411u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0u);
    intr_ctx = {};
    intr_ctx.gpr[4] = 5u; intr_ctx.gpr[5] = 2u;
    runtime.invoke_import("InterruptManager", 0xFB8E22ECu, intr_ctx);
    assert(intr_ctx.gpr[2] == 0u);

    // Release clears registration; enabling/disabling/releasing a missing entry fails.
    intr_ctx = {};
    intr_ctx.gpr[4] = 5u; intr_ctx.gpr[5] = 2u;
    runtime.invoke_import("InterruptManager", 0xD61E6961u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0u);
    intr_ctx = {};
    intr_ctx.gpr[4] = 5u; intr_ctx.gpr[5] = 2u;
    runtime.invoke_import("InterruptManager", 0xFB8E22ECu, intr_ctx);
    assert(intr_ctx.gpr[2] == 0x8002013Au);
    intr_ctx = {};
    intr_ctx.gpr[4] = 5u; intr_ctx.gpr[5] = 2u;
    runtime.invoke_import("InterruptManager", 0xD61E6961u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0x8002013Au);
    intr_ctx = {};
    intr_ctx.gpr[4] = 5u; intr_ctx.gpr[5] = 2u;
    runtime.invoke_import("InterruptManager", 0x8A389411u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0x8002013Au);

    // Invalid interrupt/subinterrupt indices, unaligned handler and unmapped
    // handler addresses are rejected without creating a registration.
    intr_ctx = {};
    intr_ctx.gpr[4] = 67u; intr_ctx.gpr[5] = 0u;
    intr_ctx.gpr[6] = subintr_handler;
    runtime.invoke_import("InterruptManager", 0xCA04A2B9u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0x800200D2u);
    intr_ctx = {};
    intr_ctx.gpr[4] = 1u; intr_ctx.gpr[5] = 16u;
    intr_ctx.gpr[6] = subintr_handler;
    runtime.invoke_import("InterruptManager", 0xCA04A2B9u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0x800200D2u);
    intr_ctx = {};
    intr_ctx.gpr[4] = 1u; intr_ctx.gpr[5] = 1u;
    intr_ctx.gpr[6] = subintr_handler + 1u;
    runtime.invoke_import("InterruptManager", 0xCA04A2B9u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0x800200D2u);
    intr_ctx = {};
    intr_ctx.gpr[4] = 1u; intr_ctx.gpr[5] = 1u;
    intr_ctx.gpr[6] = 0x0BAD0000u;
    runtime.invoke_import("InterruptManager", 0xCA04A2B9u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0x800200D3u);
    assert(!runtime.stopped());

    // A registered/enabled PSP VBlank subinterrupt is dispatched as a guest
    // callback at sceDisplayWaitVblankStart, with (subintr, argument) in a0/a1.
    intr_ctx = {};
    intr_ctx.gpr[4] = 30u;
    intr_ctx.gpr[5] = 0u;
    intr_ctx.gpr[6] = subintr_handler;
    intr_ctx.gpr[7] = 0x08000740u;
    runtime.invoke_import("InterruptManager", 0xCA04A2B9u, intr_ctx);
    assert(intr_ctx.gpr[2] == 0u);
    intr_ctx = {};
    intr_ctx.gpr[4] = 30u;
    intr_ctx.gpr[5] = 0u;
    runtime.invoke_import("InterruptManager", 0xFB8E22ECu, intr_ctx);
    assert(intr_ctx.gpr[2] == 0u);
    kernel.threads().init_root_thread("vblank-test", 0x08000500u, 0x09FFF000u, 0u);
    psprecomp::AllegrexContext vblank_ctx{};
    vblank_ctx.pc = 0x08000500u;
    vblank_ctx.gpr[31] = 0x08000504u;
    runtime.invoke_import("sceDisplay", 0x984C27E7u, vblank_ctx);
    assert(vblank_ctx.pc == subintr_handler);
    assert(vblank_ctx.gpr[4] == 0u);
    assert(vblank_ctx.gpr[5] == 0x08000740u);

    // The reusable P3P3DS GE HLE module installs the real sceGe_user NIDs.
    // Verify dispatch through PSPRecomp's import table (not just NID audit data).
    psprecomp::AllegrexContext ge_ctx{};
    runtime.invoke_import("sceGe_user", 0xE47E40E4u, ge_ctx); // sceGeEdramGetAddr
    assert(ge_ctx.gpr[2] == kernel.ge().edram_base());
    ge_ctx = {};
    ge_ctx.gpr[4] = 0x0Cu;
    runtime.invoke_import("sceGe_user", 0xDC93CFEFu, ge_ctx); // sceGeGetCmd
    assert((ge_ctx.gpr[2] >> 24u) == 0x0Cu);

    // Build a tiny real GE list in guest RAM: identity WORLD/VIEW/PROJ,
    // PSP viewport, three float32 vertices, PRIM(TRIANGLES), END.
    constexpr std::uint32_t list=0x08001000u, vertex=0x08000100u;
    std::uint32_t cursor=list;
    auto command=[&](std::uint8_t op,std::uint32_t arg) {
        runtime.memory().store32(cursor,(static_cast<std::uint32_t>(op)<<24u)|(arg&0xFFFFFFu));
        cursor+=4u;
    };
    runtime.memory().store32(vertex+0u,std::bit_cast<std::uint32_t>(-0.5f));
    runtime.memory().store32(vertex+4u,std::bit_cast<std::uint32_t>(-0.5f));
    runtime.memory().store32(vertex+8u,std::bit_cast<std::uint32_t>(0.0f));
    runtime.memory().store32(vertex+12u,std::bit_cast<std::uint32_t>(0.5f));
    runtime.memory().store32(vertex+16u,std::bit_cast<std::uint32_t>(-0.5f));
    runtime.memory().store32(vertex+20u,std::bit_cast<std::uint32_t>(0.0f));
    runtime.memory().store32(vertex+24u,std::bit_cast<std::uint32_t>(0.0f));
    runtime.memory().store32(vertex+28u,std::bit_cast<std::uint32_t>(0.5f));
    runtime.memory().store32(vertex+32u,std::bit_cast<std::uint32_t>(0.0f));
    command(0x10u,0x80000u); // BASE -> 0x08000000
    command(0x12u,0x180u);   // float32 XYZ
    command(0x01u,0x100u);   // VADDR
    auto matrix43=[&](std::uint8_t number,std::uint8_t data) {
        command(number,0u);
        const float m[12]={1,0,0, 0,1,0, 0,0,1, 0,0,0};
        for(float v:m) command(data,f24(v));
    };
    matrix43(0x3Au,0x3Bu); // WORLD
    matrix43(0x3Cu,0x3Du); // VIEW
    command(0x3Eu,0u);     // PROJ matrix index
    for(unsigned i=0;i<16u;++i) command(0x3Fu,f24((i==0u||i==5u||i==10u||i==15u)?1.0f:0.0f));
    command(0x42u,f24(240.0f)); command(0x43u,f24(136.0f));
    command(0x44u,f24(32767.5f)); command(0x45u,f24(240.0f));
    command(0x46u,f24(136.0f)); command(0x47u,f24(32767.5f));
    command(0x22u,1u); // ATE enable
    command(0xDBu,(0xFFu<<16u)|(128u<<8u)|7u); // ATEST: GEQUAL, ref=128, full mask
    command(0x21u,1u); // ABE enable
    command(0xDFu,(3u<<8u)|(2u<<4u)); // ALPHA: ADD, SRC_ALPHA, ONE_MINUS_SRC_ALPHA
    command(0x04u,0x00030003u); // three triangle vertices
    command(0x0Cu,0u);          // END
    ge_ctx={}; ge_ctx.gpr[4]=list; ge_ctx.gpr[5]=0u;
    ge_ctx.gpr[6]=0xFFFFFFFFu; ge_ctx.gpr[7]=0u;
    runtime.invoke_import("sceGe_user",0xAB49E76Au,ge_ctx); // sceGeListEnQueue
    assert(static_cast<std::int32_t>(ge_ctx.gpr[2])>0);
    assert(ge_capture.triangles==1u);
    assert(ge_capture.states==1u);
    assert(ge_capture.primitives[3]==1u);
    assert(ge_capture.alpha_test_enabled==1u);
    assert(ge_capture.alpha_test_function==7u);
    assert(ge_capture.alpha_test_reference==128u);
    assert(ge_capture.alpha_test_mask==0xFFu);
    assert(ge_capture.alpha_blend_enabled==1u);
    assert(ge_capture.blend_equation==0u);
    assert(ge_capture.blend_source_factor==2u);
    assert(ge_capture.blend_destination_factor==3u);

    // PICA sink receives the non-triangle PSP primitive families as triangles:
    // point -> 1 quad, line/line-strip -> 1 quad, sprite -> 1 textured quad.
    auto run_primitive=[&](std::uint32_t list_address,std::uint32_t type,std::uint32_t count) {
        cursor=list_address;
        command(0x10u,0x80000u);
        command(0x01u,0x100u);
        command(0x04u,(type<<16u)|count);
        command(0x0Cu,0u);
        psprecomp::AllegrexContext call{};
        call.gpr[4]=list_address; call.gpr[5]=0u;
        call.gpr[6]=0xFFFFFFFFu; call.gpr[7]=0u;
        runtime.invoke_import("sceGe_user",0xAB49E76Au,call);
        assert(static_cast<std::int32_t>(call.gpr[2])>0);
    };
    const unsigned before_primitives=ge_capture.triangles;
    run_primitive(list+0x100u,0u,1u); // point
    run_primitive(list+0x200u,1u,2u); // line
    run_primitive(list+0x300u,2u,2u); // line strip
    run_primitive(list+0x400u,6u,2u); // sprite
    assert(ge_capture.triangles==before_primitives+8u);
    assert(ge_capture.primitives[0]==1u);
    assert(ge_capture.primitives[1]==1u);
    assert(ge_capture.primitives[2]==1u);
    assert(ge_capture.primitives[6]==1u);

    // A guest-memory RGB565 texture is decoded once and delivered to the
    // state callback as a stable RGBA view for the Citro3D upload/cache.
    constexpr std::uint32_t texture_addr=0x08002000u;
    const std::uint16_t texels[4]={0xF800u,0x07E0u,0x001Fu,0xFFFFu};
    for(unsigned i=0;i<4u;++i) runtime.memory().store16(texture_addr+i*2u,texels[i]);
    constexpr std::uint32_t textured_vertex=0x08000300u;
    const float textured_vertices[15]={
        0.0f,0.0f,-0.5f,-0.5f,0.0f,
        1.0f,0.0f, 0.5f,-0.5f,0.0f,
        0.5f,1.0f,0.0f, 0.5f,0.0f
    };
    for(unsigned i=0;i<15u;++i)
        runtime.memory().store32(textured_vertex+i*4u,std::bit_cast<std::uint32_t>(textured_vertices[i]));
    cursor=list+0x500u;
    command(0x10u,0x80000u);
    command(0x12u,0x183u); // float32 UV + float32 XYZ
    command(0x01u,0x300u);
    command(0x1Eu,1u);     // TEXTURE_ENABLE
    command(0xA0u,0x2000u);// TEXADDR0
    command(0xA8u,0x080002u); // TEXBUFWIDTH0: width 2, address high byte 0x08
    command(0xB8u,0x101u); // 2x2 TEXSIZE0
    command(0xC2u,0u);     // linear texture
    command(0xC3u,0u);     // PSM_5650
    command(0x04u,0x00030003u);
    command(0x0Cu,0u);
    psprecomp::AllegrexContext texture_call{};
    texture_call.gpr[4]=list+0x500u; texture_call.gpr[5]=0u;
    texture_call.gpr[6]=0xFFFFFFFFu; texture_call.gpr[7]=0u;
    runtime.invoke_import("sceGe_user",0xAB49E76Au,texture_call);
    assert(static_cast<std::int32_t>(texture_call.gpr[2])>0);
    if(ge_capture.texture_draws!=1u) {
        std::fprintf(stderr,"tex draw miss enable=%08x vtype=%08x uv=%u addr=%08x size=%08x fmt=%08x\\n",
            ge_capture.last_texture_enable,ge_capture.last_vtype,ge_capture.last_uv_format,
            ge_capture.last_texaddr,ge_capture.last_texsize,ge_capture.last_texformat);
    }
    assert(ge_capture.texture_draws==1u);

    constexpr std::uint32_t sema_info = 0x08000100u;
    constexpr std::uint32_t event_info = 0x08000200u;

    const auto sema = kernel.threads().create_sema("ben10_test_sema", 0x100u, 2, 7);
    assert(sema > 0);
    runtime.memory().store32(sema_info, 56u);
    psprecomp::AllegrexContext ctx{};
    ctx.gpr[4] = static_cast<std::uint32_t>(sema);
    ctx.gpr[5] = sema_info;
    runtime.invoke_import("ThreadManForUser", 0xBC6FEBC5u, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(runtime.memory().load32(sema_info) == 56u);
    assert(runtime.memory().load32(sema_info + 36u) == 0x100u);
    assert(runtime.memory().load32(sema_info + 40u) == 2u);
    assert(runtime.memory().load32(sema_info + 44u) == 2u);
    assert(runtime.memory().load32(sema_info + 48u) == 7u);
    assert(runtime.memory().load32(sema_info + 52u) == 0u);
    assert(runtime.memory().load8(sema_info + 4u) == 'b');

    const auto event = kernel.threads().create_event_flag("ben10_test_event", 0x200u, 0xA5u);
    assert(event > 0);
    runtime.memory().store32(event_info, 52u);
    ctx = {};
    ctx.gpr[4] = static_cast<std::uint32_t>(event);
    ctx.gpr[5] = event_info;
    runtime.invoke_import("ThreadManForUser", 0xA66B0120u, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(runtime.memory().load32(event_info) == 52u);
    assert(runtime.memory().load32(event_info + 36u) == 0x200u);
    assert(runtime.memory().load32(event_info + 40u) == 0xA5u);
    assert(runtime.memory().load32(event_info + 44u) == 0xA5u);
    assert(runtime.memory().load32(event_info + 48u) == 0u);
    assert(runtime.memory().load8(event_info + 4u) == 'b');

    // Invalid IDs return the documented PSP kernel object errors.
    ctx = {};
    ctx.gpr[4] = 0x7FFFFFFFu;
    ctx.gpr[5] = sema_info;
    runtime.invoke_import("ThreadManForUser", 0xBC6FEBC5u, ctx);
    assert(ctx.gpr[2] == 0x80020199u);
    ctx = {};
    ctx.gpr[4] = 0x7FFFFFFFu;
    ctx.gpr[5] = event_info;
    runtime.invoke_import("ThreadManForUser", 0xA66B0120u, ctx);
    assert(ctx.gpr[2] == 0x8002019Au);

    // Too-small guest structures are rejected without writing past the header.
    runtime.memory().store32(sema_info, 4u);
    ctx = {};
    ctx.gpr[4] = static_cast<std::uint32_t>(sema);
    ctx.gpr[5] = sema_info;
    runtime.invoke_import("ThreadManForUser", 0xBC6FEBC5u, ctx);
    assert(ctx.gpr[2] == 0x800200D3u);

    // scePowerRegisterCallback supports explicit slots and auto-allocation.
    const auto power_callback_uid = kernel.threads().create_callback("power-hle-test", 0x08000120u, 0u);
    assert(power_callback_uid > 0);
    ctx = {};
    ctx.gpr[4] = 0xFFFFFFFFu; // slot -1
    ctx.gpr[5] = static_cast<std::uint32_t>(power_callback_uid);
    runtime.invoke_import("scePower", 0x04B7766Eu, ctx);
    assert(ctx.gpr[2] == 0u);
    ctx = {};
    ctx.gpr[4] = 3u;
    ctx.gpr[5] = static_cast<std::uint32_t>(power_callback_uid);
    runtime.invoke_import("scePower", 0x04B7766Eu, ctx);
    assert(ctx.gpr[2] == 0u);
    ctx = {};
    ctx.gpr[4] = 16u;
    ctx.gpr[5] = static_cast<std::uint32_t>(power_callback_uid);
    runtime.invoke_import("scePower", 0x04B7766Eu, ctx);
    assert(ctx.gpr[2] == 0x800200D2u);
    ctx = {};
    ctx.gpr[4] = 4u;
    ctx.gpr[5] = 0x7FFFFFFFu;
    runtime.invoke_import("scePower", 0x04B7766Eu, ctx);
    assert(ctx.gpr[2] == 0x800201A1u);

    // sceIoDevctl must resolve the device and report unsupported operations
    // explicitly instead of pretending a driver-specific command succeeded.
    constexpr std::uint32_t devctl_device = 0x08000400u;
    constexpr std::uint32_t devctl_stack = 0x08000500u;
    const char unknown_device[] = "unknown0:";
    for (unsigned i = 0; i < sizeof(unknown_device); ++i)
        runtime.memory().store8(devctl_device + i, static_cast<std::uint8_t>(unknown_device[i]));
    runtime.memory().store32(devctl_stack + 16u, 0u); // outdata
    runtime.memory().store32(devctl_stack + 20u, 0u); // outlen
    ctx = {};
    ctx.gpr[4] = devctl_device;
    ctx.gpr[5] = 0x00200000u;
    ctx.gpr[6] = 0u;
    ctx.gpr[7] = 0u;
    ctx.gpr[29] = devctl_stack;
    runtime.invoke_import("IoFileMgrForUser", 0x54F5FB11u, ctx);
    assert(ctx.gpr[2] == 0x80020321u); // SCE_ERROR_KERNEL_NO_SUCH_DEVICE
    assert(!runtime.stopped());

    // StdioForUser returns the fixed PSP stdin/stdout/stderr descriptors.
    ctx = {};
    runtime.invoke_import("StdioForUser", 0x172D316Eu, ctx);
    assert(ctx.gpr[2] == 0u);
    ctx = {};
    runtime.invoke_import("StdioForUser", 0xA6BAB2E9u, ctx);
    assert(ctx.gpr[2] == 1u);
    ctx = {};
    runtime.invoke_import("StdioForUser", 0xF78BA90Au, ctx);
    assert(ctx.gpr[2] == 2u);

    // Callback count reflects queued notifications and rejects an unknown UID.
    const auto test_callback_uid = kernel.threads().create_callback("hle-count-test", 0x08000100u, 0u);
    assert(test_callback_uid > 0);
    assert(kernel.threads().notify_callback(runtime, test_callback_uid, 0x55u) == 0);
    ctx = {};
    ctx.gpr[4] = static_cast<std::uint32_t>(test_callback_uid);
    runtime.invoke_import("ThreadManForUser", 0x2A3D44FFu, ctx);
    assert(ctx.gpr[2] == 1u);
    ctx = {};
    ctx.gpr[4] = 0x7FFFFFFFu;
    runtime.invoke_import("ThreadManForUser", 0x2A3D44FFu, ctx);
    assert(ctx.gpr[2] == 0x800201A1u);

    // sceCtrlSetSamplingCycle validates PSP microsecond periods and returns
    // the previous setting instead of silently accepting unsupported values.
    ctx = {};
    ctx.gpr[4] = 7000u;
    runtime.invoke_import("sceCtrl", 0x6A2774F3u, ctx);
    assert(ctx.gpr[2] == 0u);
    ctx = {};
    ctx.gpr[4] = 0u;
    runtime.invoke_import("sceCtrl", 0x6A2774F3u, ctx);
    assert(ctx.gpr[2] == 7000u);
    ctx = {};
    ctx.gpr[4] = 1000u;
    runtime.invoke_import("sceCtrl", 0x6A2774F3u, ctx);
    assert(ctx.gpr[2] == 0x800001FEu);

    // sceCtrlGetIdleCancelThreshold supports optional pointers and validates
    // both alignment and guest-memory bounds before writing either output.
    kernel.input().idle_unhold = 12;
    kernel.input().idle_hold = 24;
    constexpr std::uint32_t idle_reset_ptr = 0x08000300u;
    constexpr std::uint32_t idle_back_ptr = 0x08000304u;
    ctx = {};
    ctx.gpr[4] = idle_reset_ptr;
    ctx.gpr[5] = idle_back_ptr;
    runtime.invoke_import("sceCtrl", 0x687660FAu, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(runtime.memory().load32(idle_reset_ptr) == 12u);
    assert(runtime.memory().load32(idle_back_ptr) == 24u);
    ctx = {};
    ctx.gpr[4] = idle_reset_ptr + 1u;
    ctx.gpr[5] = idle_back_ptr;
    runtime.invoke_import("sceCtrl", 0x687660FAu, ctx);
    assert(ctx.gpr[2] == 0x80111101u);
    ctx = {};
    ctx.gpr[4] = 0u;
    ctx.gpr[5] = 0u;
    runtime.invoke_import("sceCtrl", 0x687660FAu, ctx);
    assert(ctx.gpr[2] == 0u);

    // Guest-visible PSP CPU frequency is fixed to the standard 333 MHz mode.
    ctx = {};
    runtime.invoke_import("scePower", 0xFDB5BFE9u, ctx);
    assert(ctx.gpr[2] == 333u);
    assert(!runtime.stopped());

    // sceImposeSetLanguageMode is used by the title during startup.
    // The PSP language/button preferences are accepted without changing
    // native 3DS input configuration.
    ctx = {};
    ctx.gpr[4] = 1u; // Japanese
    ctx.gpr[5] = 1u; // button assignment
    runtime.invoke_import("sceImpose", 0x36AA6E91u, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(!runtime.stopped());

    // sceUtilityLoadModule virtualizes known PSP firmware module IDs.
    // AV modules are serviced by the native audio/codec HLE layer on 3DS.
    ctx = {};
    ctx.gpr[4] = 0x0300u; // PSP_MODULE_AV_AVCODEC
    runtime.invoke_import("sceUtility", 0x2A2B3DE0u, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(!runtime.stopped());
    ctx = {};
    ctx.gpr[4] = 0x0301u; // PSP_MODULE_AV_SASCORE
    runtime.invoke_import("sceUtility", 0x2A2B3DE0u, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(!runtime.stopped());
    ctx = {};
    ctx.gpr[4] = 0x7FFFu; // unknown module ID
    runtime.invoke_import("sceUtility", 0x2A2B3DE0u, ctx);
    assert(ctx.gpr[2] == 0x8002013Au);
    assert(!runtime.stopped());

    // RegisterExitCallback validates a real PSP callback UID without stopping.
    const auto exit_callback_uid = kernel.threads().create_callback("exit-hle-test", 0x08000140u, 0u);
    assert(exit_callback_uid > 0);
    ctx = {};
    ctx.gpr[4] = static_cast<std::uint32_t>(exit_callback_uid);
    runtime.invoke_import("LoadExecForUser", 0x4AC57943u, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(!runtime.stopped());
    ctx = {};
    ctx.gpr[4] = 0x7FFFFFFFu;
    runtime.invoke_import("LoadExecForUser", 0x4AC57943u, ctx);
    assert(ctx.gpr[2] == 0x800201A1u);
    assert(!runtime.stopped());

    // The title's import table also names the exit registration export
    // sceKernelRegisterExitCall (NID 0xA2479E5B). It must resolve to the
    // same callback-UID handler and allow user_main to continue.
    ctx = {};
    ctx.gpr[4] = static_cast<std::uint32_t>(exit_callback_uid);
    runtime.invoke_import("LoadExecForUser", 0xA2479E5Bu, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(!runtime.stopped());
    ctx = {};
    ctx.gpr[4] = 0x7FFFFFFFu;
    runtime.invoke_import("LoadExecForUser", 0xA2479E5Bu, ctx);
    assert(ctx.gpr[2] == 0x800201A1u);
    assert(!runtime.stopped());

    // Two live runtimes must not observe one another's sampling settings.
    ctx = {};
    ctx.gpr[4] = 13333u;
    runtime.invoke_import("sceCtrl", 0x6A2774F3u, ctx);
    assert(ctx.gpr[2] == 0u);
    {
        psprecomp::Runtime another_runtime;
        p3p3ds::KernelState another_kernel;
        ben10::register_extra_psp_hle_services(another_runtime, another_kernel);
        psprecomp::AllegrexContext another_ctx{};
        another_ctx.gpr[4] = 10000u;
        another_runtime.invoke_import("sceCtrl", 0x6A2774F3u, another_ctx);
        assert(another_ctx.gpr[2] == 0u);
        another_ctx = {};
        another_ctx.gpr[4] = 0u;
        another_runtime.invoke_import("sceCtrl", 0x6A2774F3u, another_ctx);
        assert(another_ctx.gpr[2] == 10000u);
    }
    ctx = {};
    ctx.gpr[4] = 13333u;
    runtime.invoke_import("sceCtrl", 0x6A2774F3u, ctx);
    assert(ctx.gpr[2] == 13333u);

    // Fresh registration resets the sampler and the callback slot allocator,
    // as well as subinterrupt handlers.
    ben10::register_extra_psp_hle_services(runtime, kernel);
    ctx = {};
    ctx.gpr[4] = 30u;
    ctx.gpr[5] = 0u;
    runtime.invoke_import("InterruptManager", 0xFB8E22ECu, ctx);
    assert(ctx.gpr[2] == 0x8002013Au);
    assert(!runtime.stopped());

    ctx = {};
    ctx.gpr[4] = 0u;
    runtime.invoke_import("sceCtrl", 0x6A2774F3u, ctx);
    assert(ctx.gpr[2] == 0u);
    ctx = {};
    ctx.gpr[4] = 0xFFFFFFFFu;
    ctx.gpr[5] = static_cast<std::uint32_t>(power_callback_uid);
    runtime.invoke_import("scePower", 0x04B7766Eu, ctx);
    assert(ctx.gpr[2] == 0u);

    // sceKernelExitGame must stop the guest with a diagnostic reason.
    ctx = {};
    runtime.invoke_import("LoadExecForUser", 0x05572A5Fu, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(runtime.stopped());
    assert(runtime.stop_reason().find("sceKernelExitGame") != std::string::npos);
    return 0;
}
