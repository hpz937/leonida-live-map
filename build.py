#!/usr/bin/env python3
"""Build bc-trainer.elf from src/ with clang + ld.lld (LLVM 18 or newer).

    python3 build.py                 # uses clang and ld.lld from PATH
    LLVM_BIN=/path/to/llvm/bin python3 build.py

Works on Linux and Windows. Same flags and link order as the shipped bin/bc-trainer.elf.
"""
import glob, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
EXE = '.exe' if os.name == 'nt' else ''


def tool(name):
    d = os.environ.get('LLVM_BIN')
    p = os.path.join(d, name + EXE) if d else shutil.which(name)
    if not p or not os.path.exists(p):
        sys.exit('%s not found: install LLVM (clang + lld) or set LLVM_BIN' % name)
    return p


CFLAGS = ('-Isrc -target x86_64-pc-freebsd12-elf -ffreestanding -fno-builtin -nostdlib -fPIC -O2 -std=gnu17 '
          '-mavx2 -mfma -mbmi -mbmi2 -momit-leaf-frame-pointer -flto -Wall -Wextra').split()
KEEP = ('script_hook pad_hook acq_hook teleport_tick gfx_tick g_orig g_args g_fnGettimeofday g_fnUtcToLocal g_acq_orig '
        'g_evt g_hookLog g_dbgOn g_padTsc g_dbgSig g_dbgX g_dbgW g_dbgY g_dbgThrW g_dbgThrR g_animOn g_iconsOn '
        'g_vsDist g_fakeFrames g_fakePad').split()

clang, lld = tool('clang'), tool('ld.lld')
os.makedirs(os.path.join(HERE, 'build'), exist_ok=True)
objs = []
for c in sorted(glob.glob(os.path.join(HERE, 'src', '*.c')) + glob.glob(os.path.join(HERE, 'src', 'tables', '*.c'))):
    o = os.path.join('build', os.path.basename(c)[:-2] + '.o')
    objs.append(o)
    if subprocess.run([clang, *CFLAGS, '-c', os.path.relpath(c, HERE), '-o', o], cwd=HERE).returncode:
        sys.exit('compile failed: ' + c)
out = os.path.join(HERE, 'lmap-trainer.elf')
r = subprocess.run([lld, '-shared', '-Bsymbolic', '--no-undefined', '-z', 'max-page-size=0x4000', '--build-id=none',
                    '-e', 'menu_entry', '-T', 'menu.ld', *sum((['-u', k] for k in KEEP), []), '-o', out, *objs], cwd=HERE)
if r.returncode:
    sys.exit('link failed')
print('built', out)
