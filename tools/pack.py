#!/usr/bin/env python3
"""Packs what is in build/ as the download: build/LinesPower-<version>.zip. Run it from the top folder, after ./build.sh."""
import os, tomllib, zipfile
out = 'build/LinesPower-%s.zip' % tomllib.load(open('mod/mod.toml', 'rb'))['version']
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for part in ('build/lines_power', 'build/lines_power_items'):
        for d, _, files in sorted(os.walk(part)):
            for f in sorted(files): z.write(os.path.join(d, f), os.path.relpath(os.path.join(d, f), 'build'))
    for f in ('LICENSE', 'THIRD_PARTY.md'): z.write(f, 'lines_power/lines_power_licenses/' + f)
print('packed', out)
