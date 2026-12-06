#!/usr/bin/env python3
"""Writes docs/theme-details.md from the Theme.get()/Theme.duration() calls in ui/*.qml.
Run from the repository root after changing the layout: python3 docs/gen-theme-details.py"""
import re,glob,collections
rows=collections.OrderedDict()
for p in sorted(glob.glob('ui/*.qml')):
    for n,line in enumerate(open(p),1):
        for m in re.finditer(r'Theme\.(get|duration)\("([^"]+)", (-?[0-9.]+)\)',line):
            k,v=m.group(2),m.group(3)
            ctx=re.sub(r'Theme\.(get|duration)\("[^"]+", (-?[0-9.]+)\)',r'\2',line.strip())
            ctx=re.sub(r'\s*//.*','',ctx)[:70].replace('|','\\|')
            rows.setdefault(k,{'v':v,'ms':m.group(1)=='duration','where':[]})['where'].append((p,n,ctx))
groups=collections.OrderedDict()
for k in sorted(rows, key=lambda k:(k.split('.')[0] not in ('Header','TrackPage','Popup','Menu','List','Grid','Field','OptionRow','Library'), k.split('.')[0], k)):
    groups.setdefault(k.split('.')[0],[]).append((k,rows[k]))
out=['# Theme details {#theme_details}','',
'Every number of the layout that a theme can override in its `details`',
'section (see [Themes](themes.md)), with its default and where it is used.',
'Generated from the QML, where each is a `Theme.get("key", default)` (or',
'`Theme.duration`: milliseconds, scaled by `animationSpeed`). Shared keys',
'(`Header`, `TrackPage`, `Popup`, `Menu`, `List`, `Grid`, `Field`,',
'`OptionRow`, `Library`) come first and change every place that uses them.',
'Keys named after a type (`Rectangle.height`) belong to an object without',
'an id; the "Where" column shows which.','',
f'{len(rows)} keys.','']
for g,items in groups.items():
    out+= [f'## {g}','','| Key | Default | Where |','|---|---|---|']
    for k,r in items:
        w='<br>'.join(f'`{p[3:]}:{n}` `{c}`' for p,n,c in r['where'][:3])+(' …' if len(r['where'])>3 else '')
        out.append(f"| `{k}` | {r['v']}{' ms' if r['ms'] else ''} | {w} |")
    out.append('')
open('docs/theme-details.md','w').write('\n'.join(out))
print(len(rows),'keys,',len(groups),'groups')
