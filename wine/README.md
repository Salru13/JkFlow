# Wine PS4 runtime (JkFlow 1.01)

JkFlow 1.01 ships the same Wine PS4 runtime as JkFlow 1.00: no Wine module,
Wine DLL or prefix seed file changed. Everything below was written for 1.00
and is still valid for 1.01, except three files that are not Wine:

- `sce_module/libvulkan.prx` (Mesa) is new, see `mesa/` of this repository;
- the copy of the 1.00 `libvulkan.prx` in `win/wine/lib/wine/x86_64-unix/`
  was never loaded and is removed in 1.01;
- `dxvknative.prx` (Native DXVK, in `sce_module/` and
  `win/wine/lib/wine/x86_64-unix/`) is new.

`runtime-files.tsv` and the table in `BUILD.md` list the 1.01 files. The
title changes of 1.01 are in `title/` of this repository.


This folder is the corresponding source of the Wine-based PS4 runtime shipped
in JkFlow 1.00 (LGPL-2.1-or-later): the Unix-side modules in `sce_module/`
(ntdll, wineserver, win32u, ws2_32, winevulkan, the WoW64 modules and the
other Wine prx files), the Windows-side Wine DLLs in `win/wine/` and the Wine
prefix seed. It also holds the base of the title (`eboot.bin`,
`relocated_wine_app.prx`), which is the Wine PS4 app with the JkFlow launcher
linked in: `patches/title-base/` takes the title sources from upstream to the
base title tree; `title/` of this repository holds the JkFlow 1.00 changes on
top of it.

What is not complete is listed under "Gaps" in `BUILD.md`.

| Path | What |
|---|---|
| `UPSTREAM.md` | The exact upstream commits (Wine, the Wine console port, its PS4 port), the SDK bundle and toolchain, and the files that are listed by hash instead of copied (generated sources, prebuilt upstream PE files). |
| `patches/` | Our changes as unified diffs against those commits, one series per tree, in apply order (`patches/series.txt`). New files are included as diffs. `patches/title-base/0001-title-base.patch` is the title base (series part 4). |
| `build/` | The build scripts of every build stage of the shipped modules, as they were run (build-host paths replaced by `$JKFLOW_BUILD_ROOT`), and the build entries of the base title tree and of the JkFlow 1.00 title (`build/title/`). |
| `tools/paths_clean.py` | The post-link path clean of the Wine modules (steps paths6 and paths6b). |
| `BUILD.md` | How each shipped module was built, the post-link steps, and a table of every module with its SHA-256 in the package, its source patches and how far the published source has been checked against it. |
| `runtime-files.tsv` | Every file of the package's `win/wine/` tree (1774 files in 1.01) with its SHA-256 as shipped and its origin. |
