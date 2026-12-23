#!/usr/bin/env python3
"""Download the map data (tiles and markers, about 62 MB) into this project's data/ folder.

  python3 get-data.py               download into data/
  python3 get-data.py --force       download again over an existing copy
  python3 get-data.py --dir DIR     another folder (then start the map with LMAP_DATA=DIR)

The pack is leonidasmap-data.zip from LeonidasMap's releases, CC BY 4.0 (see LICENSE-DATA.txt in it).
Only the pack's own files are written: your collected list, pins and trail in the same folder stay.
Standard library only.
"""
import argparse, hashlib, os, shutil, sys, tempfile, urllib.request, zipfile

# To move to a newer pack, change both lines (GitHub shows the sha256 next to each release file).
URL = 'https://github.com/Cowboy9793/LeonidasMap/releases/download/v0.9.54/leonidasmap-data.zip'
SHA256 = 'a0b8baa5823aa44d67424b81f3e9493c10e0fe3d9c125726530b719b44d13240'

HERE = os.path.dirname(os.path.abspath(__file__))
OLD_DIR = os.path.join(os.path.expanduser('~'), 'leonidasmap-data')   # where the README used to put it


def wanted(name):
    parts = name.split('/')
    if name.endswith('/') or '\\' in name or ':' in name or '..' in parts:
        return False
    return name in ('config.json', 'markers.json', 'LICENSE-DATA.txt') or parts[0] == 'tiles'


def download(out):
    digest, done = hashlib.sha256(), 0
    with urllib.request.urlopen(URL, timeout=60) as r:
        total = int(r.headers.get('Content-Length') or 0)
        while True:
            chunk = r.read(1 << 20)
            if not chunk:
                break
            out.write(chunk)
            digest.update(chunk)
            done += len(chunk)
            if sys.stdout.isatty():
                print('\r  %d of %d MB' % (done >> 20, total >> 20), end='', flush=True)
    if sys.stdout.isatty():
        print()
    if digest.hexdigest() != SHA256:
        sys.exit('the download is damaged or not the expected file (sha256 %s); nothing was extracted' % digest.hexdigest())


def extract(zf, dest):
    # config.json goes last: lmap.sh takes it as the sign that the data is complete.
    if os.path.exists(os.path.join(dest, 'config.json')):
        os.remove(os.path.join(dest, 'config.json'))   # --force: an interrupted run must not look complete
    names = sorted((n for n in zf.namelist() if wanted(n)), key=lambda n: n == 'config.json')
    for name in names:
        path = os.path.join(dest, *name.split('/'))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with zf.open(name) as src, open(path, 'wb') as out:
            shutil.copyfileobj(src, out)
    return len(names)


def main():
    ap = argparse.ArgumentParser(description='Download the map data into data/.')
    ap.add_argument('--dir', help='where to put it (default: data/ in this project)')
    ap.add_argument('--force', action='store_true', help='download again over an existing copy (resets config.json)')
    a = ap.parse_args()
    if hasattr(os, 'geteuid') and os.geteuid() == 0:
        sys.exit('run this as your own user, without sudo (the map server has to write to the folder)')
    dest = os.path.abspath(a.dir or os.path.join(HERE, 'data'))

    if os.path.isfile(os.path.join(dest, 'config.json')) and not a.force:
        print('map data is already in %s (--force downloads it again)' % dest)
        return
    if not a.dir and not os.path.exists(dest) and os.path.isfile(os.path.join(OLD_DIR, 'config.json')):
        sys.exit('You already have the map data in %s, with your collected list and pins.\n'
                 'Move it here instead of downloading it again:\n  mv "%s" "%s"' % (OLD_DIR, OLD_DIR, dest))

    print('downloading %s' % URL)
    try:
        with tempfile.TemporaryFile() as tmp:
            download(tmp)
            print('extracting to %s' % dest)
            with zipfile.ZipFile(tmp) as zf:
                count = extract(zf, dest)
    except (OSError, zipfile.BadZipFile) as e:
        sys.exit('failed: %s' % e)
    print('done: %d files. Start the map with ./lmap.sh' % count)


if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        sys.exit('\nstopped; run it again to finish')
