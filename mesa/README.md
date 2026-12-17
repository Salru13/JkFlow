# Vulkan driver (Mesa / RADV) of JkFlow

Mesa / RADV is MIT-licensed (`LICENSES/Mesa-MIT.txt`). Base: Mesa 26.3.0-devel
(commit `1a59cc14`) with the Mesa changes of the upstream PS4 port, as
shipped in the SDK bundle `orbis-sdk-v1` (see `wine/UPSTREAM.md`).

The JkFlow 1.01 driver is `sce_module/libvulkan.prx`, SHA-256
`82eb4ab09efe3026e5a2a632c42b9479df5b888215d11d7bb2ea886679d6050b`.

| File | What |
|---|---|
| `patches/wsi-async-present.patch` | `src/vulkan/wsi/wsi_orbis.c`, `wsi_common_headless.c` and the new `wsi_orbis_present_queue.h`: the display flip rate chosen by the title (60/30/20 Hz) is kept across re-attach, and the present is handed to one worker thread per swapchain instead of waiting on the submit thread. `ORBIS_WSI_SYNC_PRESENT=1` keeps the synchronous present. The patch includes the earlier flip-rate change. Unchanged since 1.00. |
| `patches/orbis-drm-gpu-report.patch` | `src/amd/common/ac_orbis_drm.c` (PS4 DRM backend): the hung-submit report is off unless asked for, a one-time note when the GPU falls behind, and no shader dump from an unmapped address. Apply it first. |
| `patches/vk-lift.patch` | `src/amd/vulkan/radv_cmd_buffer.c` and `src/amd/common/ac_orbis_drm.c`: "vk-lift", per-draw CPU savings selected by the bit mask `ORBIS_VKLIFT` (unset or 0 = unchanged driver; JkFlow 1.01 sets `0x4cd`). They are ports of the upstream Mesa merge requests 43481, 44898 and 45376 to this base, and a pipeline switch that keeps shaders it does not change, after the idea of [ps4-kit](https://github.com/iHaiDeeZ/ps4-kit) patches 0028 and 0032 (MIT, Copyright 2026 ShiroKlein). The patch also holds a per-title switch file route of another title; JkFlow does not use it and its path is blanked in the shipped file. |
| `wrapper/pw_vulkan_radv_ps4.c`, `wrapper/pw_jkflow_rad_env.h` | LGPL-2.1-or-later. The driver's PS4 entry points (`vkGetInstanceProcAddr`, `vkGetDeviceProcAddr`) and its start-up settings, as built for 1.01: the JkFlow process name, the driver log at error level in the title's logs folder only when Logging is on, and the launcher's settings file accepted only as one `ORBIS_VKLIFT=0x...` line. |
| `wrapper/test_rad_env.c` | Host test of that settings reader. |
| `pgo/radv_pgo_stub.c` | An empty function linked in place of the profile counter of the profiling build. |

## How the 1.01 driver was built

- `radv_cmd_buffer.c` and `ac_orbis_drm.c` (with the patches above) and the
  unchanged `radv_descriptor_update_template.c` are compiled with clang 18
  and the Mesa build's own compile commands, plus profile-guided
  optimisation: `-fprofile-use=<profile> -mllvm -pgso=false -mllvm
  -inline-cold-callsite-threshold=250 -mllvm -inlinecold-threshold=250`. The
  profile was recorded from Blur races with an instrumented build of the same
  sources; it is not published (it holds build-host paths, and the MIT licence
  does not require it).
- The other driver objects, including the window-system objects of
  `wsi-async-present.patch`, are those of the JkFlow 1.00 driver build.
- The entry file of `wrapper/` is compiled with `-std=c11 -O2 -fPIC` and
  linked first, as in 1.00.
- After the link, equal-length string swaps send the developer switch files
  and the per-title switch file route to `/dev/null/...`, as the post-link
  cleans of 1.00 do (`wine/BUILD.md`).

What else is in `libvulkan.prx` and is not published here as a patch (Mesa
is MIT, which does not require source): the Mesa changes of the upstream PS4
port (above).
