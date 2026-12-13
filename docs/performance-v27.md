# V27 — selective GPU retry and fragment fast path
V26 A/B on Azahar: candidate gameplay 1.236 guest vblanks/s with persistent
texture cache and 1.267 without (different candidate windows and input timing;
not physical AOT FPS). Both reached gameplay. Cache is now opt-in with
v26-textures.flag. This does not prove a hardware regression.
V26 optimized reported 236 mismatches, only 2 submitted GPU frames, 56.7s
native preparation and 619.8s software rasterization in 1546s wall time.
The 2-frame V25 retry wastes work in sustained fallback. V27 backs off
2,4,8,16,32 guest presentation intervals on consecutive failed probes,
resets on a successful native presentation or invalid scanout; blank/
duplicate intervals do not falsely signal GPU recovery. Clears and all guest EDRAM writes remain
authoritative. No asynchronous changes or GPU readback assumptions.
V27 also tests alpha before mapping destinations for non-clear pixels,
and avoids calculating depth and mapping depth memory when the original
write path cannot read or write depth. Existing clear, blend, masks,
coverage and depth comparison retained. Reference switch v27-reference.flag
disables both changes (same V26 I/O and default texture settings).
Both test profiles use the same generic interpreter build, same user-supplied
ISO and independent disposable saves. The workflow stops after ~180s from
first detected HUD, or the original timeout; compare visually confirmed
screens and matching VBlank windows. No 30fps or hardware claim.
