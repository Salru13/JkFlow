#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright 2026 XxXJoker13XxX and contributors
"""Writes <app_root>/jkflow-files/release.txt (src/bl_release.h format) over a
package-inputs folder or a staged package tree: the files that are ours.

    python3 -I make_release.py APP_ROOT BUILD_ID

Listed (every one must be there):
  - every file under blur-files/ (V7, S7, the c988 client, dxvk.conf,
    manifest.txt, model-base.ini, the dxvk cache, the PS3 button icons ...);
  - the title and our native modules, at both places the package carries them:
    sce_module/{relocated_wine_app,dxvknative,libvulkan,wowblur}.prx and
    win/wine/lib/wine/x86_64-unix/{dxvknative,wowblur}.prx (no libvulkan there since PKG 299:
    the loader opens it from sce_module only, audit finding 4),
    win/wine/lib/wine/x86_64-windows/wowblur.dll.
Never eboot.bin (the PS4 rewrites it at install), sce_sys/ (kept outside
/app0) or jkflow-files/release.txt / release.sig themselves."""
import hashlib
import os
import sys

HEADER = 'JKFLOW-RELEASE 1'
FILES_DIR = 'jkflow-files'
OURS = [
    'sce_module/relocated_wine_app.prx',
    'sce_module/dxvknative.prx',
    'sce_module/libvulkan.prx',
    'sce_module/wowblur.prx',
    'win/wine/lib/wine/x86_64-unix/dxvknative.prx',
    'win/wine/lib/wine/x86_64-unix/wowblur.prx',
    'win/wine/lib/wine/x86_64-windows/wowblur.dll',
]
NEVER = ('eboot.bin',)


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()


def rels_of(root):
    rels = []
    base = os.path.join(root, 'blur-files')
    if not os.path.isdir(base):
        sys.exit('make_release: no blur-files/ in ' + root)
    for d, dirs, files in os.walk(base, followlinks=True):
        dirs.sort()
        for n in files:
            p = os.path.join(d, n)
            if os.path.isfile(p):
                rels.append(os.path.relpath(p, root).replace(os.sep, '/'))
    for rel in OURS:
        if not os.path.isfile(os.path.join(root, rel)):
            sys.exit('make_release: missing ' + rel)
        rels.append(rel)
    return sorted(set(rels))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    root, build = sys.argv[1], sys.argv[2]
    if '\n' in build or not build.strip():
        sys.exit('make_release: bad build id')
    lines = [HEADER, 'build ' + build]
    for rel in rels_of(root):
        if '..' in rel or rel.startswith('/') or '\\' in rel or rel in NEVER or rel.startswith(FILES_DIR + '/') \
                or rel.startswith('sce_sys/'):
            sys.exit('make_release: refused path ' + rel)
        lines.append('%s  %s' % (sha(os.path.join(root, rel)), rel))
    out = os.path.join(root, FILES_DIR)
    os.makedirs(out, exist_ok=True)
    for stale in ('release.txt', 'release.sig'):
        try:
            os.remove(os.path.join(out, stale))
        except FileNotFoundError:
            pass
    with open(os.path.join(out, 'release.txt'), 'w', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')
    print('release.txt: %d files' % (len(lines) - 2))


if __name__ == '__main__':
    main()
