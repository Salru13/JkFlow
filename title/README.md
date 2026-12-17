# JkFlow title integration

The JkFlow 1.01 title (title ID BLUR00001) is the relocatable Wine PS4 app
(`eboot.bin` + `sce_module/relocated_wine_app.prx`) with the JkFlow launcher
linked in. This folder holds the recipe that prepares the title tree, the
post-link cleans and the package-input script. `eboot.bin` is the 1.00 file.

## Where the title source comes from

1. The two upstream console-port commits named in `wine/UPSTREAM.md`.
2. `wine/patches/title-base/0001-title-base.patch` (`wine/patches/series.txt`,
   part 4): the base title tree `native298-package277`. Its build entry is
   `wine/build/title/build-launcher-base.sh.example`. One file of that tree,
   the Blur logo bitmap `src/pw_blur_logo.h` (Activision artwork),
   is not published; the series names it with its hash. The JkFlow title
   does not use it: `title-blur100.patch` removes its only user (an
   uncalled start page), so the title prx holds no copy of the bitmap.
3. `r1/title-r1.patch`, `prod-audit/title-prod.patch` and
   `title-blur100.patch` of this folder, applied by `prepare_blur100.py r4`,
   with the launcher sources of `launcher/` (the 1.01 launcher).
4. `jk101/` (JkFlow 1.01), applied by `jk101/apply_101.sh` on the prepared
   tree: TweetNaCl for the launcher (`launcher/third_party/tweetnacl`), the
   pad read between short sleep slices (`apply_pad_slice.py`,
   `pw_pad_slice.h`), the exact write of the DXVK configuration file
   (`wine64_main.dxvkconf.diff`) and the build ID `BLUR-1.01`.

## Files

| File | What |
|---|---|
| `prepare_blur100.py` | Prepares the title tree in the build root: copies the small source folders of the base tree, links the rest, sets the title IDs, copies `launcher/src` and the baked launcher files (`launcher/build/gen`), applies `r1/title-r1.patch`, `prod-audit/title-prod.patch` and `title-blur100.patch` and checks every patched file against its SHA-256. The build script it writes ends with `postlink_clean.py run`. |
| `title-blur100.patch`, `r1/title-r1.patch`, `prod-audit/title-prod.patch` | The title source changes, applied in that order (r1, then prod-audit, then blur100). |
| `jk101/apply_101.sh` | The 1.01 changes on a tree prepared by `prepare_blur100.py r4` (see above). |
| `jk101/apply_pad_slice.py`, `jk101/pw_pad_slice.h`, `jk101/test_pad_slice.c` | Input delay: the frame loop reads the pads between 4 ms sleep slices instead of once per 16 ms tick; the host test of the slice logic. |
| `jk101/wine64_main.dxvkconf.diff` | The DXVK configuration file is written in place with an exact length check, no temporary file. |
| `postlink_clean.py` | Post-link clean of the title prx: build-host path prefixes and developer env-file names are replaced by equal-length neutral ones, with a byte-level proof against the build's own conversion. `selftest` runs on synthetic bytes. |
| `postlink-path-map.example` | Format of the build-host path map that `postlink_clean.py run`/`scan` read from `POSTLINK_PATH_MAP`. |
| `postlink_devpaths.py` | The same method for the Wine modules: developer switch paths are made unopenable (`/dev/null/...`). |
| `make_package_inputs.sh` | Collects the pinned package inputs of 1.00 (title, Wine modules, seed, launcher files, licence texts) into a delta folder and a composed view, and runs `launcher/tools/scan_names.py` over both with `scan-allow.txt`. The 1.01 package replaces the files listed in `wine/README.md` and `mesa/README.md` on top of it. |
| `scan-allow.txt` | The approved exceptions for the name scan, each with its reason. |
| `tests/run_title_tests.sh` | Host tests of the title sources against a prepared tree. |

## Steps (Linux)

```bash
export JKFLOW_BUILD_ROOT=<build root>          # holds native298-package277 (see above) and the engine seed
bash launcher/tests/run.sh                      # bakes launcher/build/gen and runs the launcher tests
python3 -I title/prepare_blur100.py r4          # -> $JKFLOW_BUILD_ROOT/blur-launcher-r4
bash title/jk101/apply_101.sh "$JKFLOW_BUILD_ROOT/blur-launcher-r4"
export POSTLINK_PATH_MAP=<path map file>        # see title/postlink-path-map.example
bash "$JKFLOW_BUILD_ROOT/blur-launcher-r4/build-launcher.sh"
bash title/tests/run_title_tests.sh "$JKFLOW_BUILD_ROOT/blur-launcher-r4"
JKFLOW_STATE_CACHE=<dxvk-native.dxvk-cache> AMAX_ZIP=<amax_client_files.zip> BLUR12_ZIP=<blur_12.zip> \
    bash title/make_package_inputs.sh
```

The 1.01 title was built with the orbis-compat headers of the SDK bundle,
with one fix the 1.00 build already had: `SIGBUS` is the console's FreeBSD
value 10 (the bundle's `bits/signal.h` gives Linux's 7). `apply_101.sh` does
not change the SDK; add that define to the orbis-compat `signal.h` you build
with.

`make_package_inputs.sh` only hashes the two zips (to make sure no AMAX or
Activision file is shipped); it never copies them. The title's build entry
is described in `wine/BUILD.md` ("Title build entry"), the Wine PS4 runtime
in `wine/README.md`.
