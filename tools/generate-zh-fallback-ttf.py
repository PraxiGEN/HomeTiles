#!/usr/bin/env python3
"""Builds the runtime Chinese fallback TTF for the panel's tiny_ttf chain.

The static Chinese bitmaps in src/fonts/ui_font_cjk_<size>.c carry only the
glyphs the Chinese UI strings use.  Dynamic text (Chinese HA entity names,
titles typed on the panel) needs more: this script trims DroidSansFallbackFull
to GB2312 (6,763 hanzi plus its symbols) and every code point in kStringsZh /
kLocaleZh, and writes the result to be copied to LittleFS as
/fonts/zh_fallback.ttf (one file shared by all 12 font sizes).

Requires fontTools (pip install fonttools).

Usage:
  python3 tools/generate-zh-fallback-ttf.py \
      --font /usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf \
      --output build/ha-xs01/zh_fallback.ttf
"""
import argparse
import pathlib
import re

from fontTools import subset


def gb2312_codepoints():
    points = set()
    for hi in range(0xA1, 0xF8):
        for lo in range(0xA1, 0xFF):
            try:
                text = bytes([hi, lo]).decode('gb2312')
            except UnicodeDecodeError:
                continue
            if len(text) == 1:
                points.add(ord(text))
    return points


def ui_codepoints(repo_root):
    source = (repo_root / 'src/core/i18n/i18n.cpp').read_text(encoding='utf-8')
    points = set()
    for name in ('kStringsZh', 'kLocaleZh'):
        match = re.search(r'static const (?:Strings|LocaleProfile) ' + name +
                          r' = \{([\s\S]*?)\n\};', source)
        if not match:
            raise SystemExit(f'{name} not found in src/core/i18n/i18n.cpp')
        for ch in match.group(1):
            if ord(ch) >= 0x20:
                points.add(ord(ch))
    return points


def main():
    repo_root = pathlib.Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser()
    parser.add_argument('--font', required=True, help='source TTF, e.g. DroidSansFallbackFull.ttf')
    parser.add_argument('--output', required=True, help='output TTF path')
    args = parser.parse_args()

    points = gb2312_codepoints() | ui_codepoints(repo_root)
    # Keep the basic Latin range so passwords/entity ids stay readable too.
    points |= set(range(0x20, 0x7F))
    options = subset.Options()
    options.name_IDs = ['*']
    options.notdef_outline = True
    options.recommended_glyphs = True
    font = subset.load_font(args.font, options)
    subsetter = subset.Subsetter(options=options)
    subsetter.populate(unicodes=sorted(points))
    subsetter.subset(font)
    subset.save_font(font, args.output, options)
    pathlib.Path(args.output).parent.mkdir(parents=True, exist_ok=True)
    print(f'wrote {args.output}: {len(points)} code points requested')


if __name__ == '__main__':
    main()
