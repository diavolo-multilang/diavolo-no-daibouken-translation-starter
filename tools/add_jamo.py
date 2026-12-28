"""한글 글꼴에 낱자모 51자(ㄱ..ㅣ)를 더한다. 글꼴 원본(OTF)이 없어도, 같은 글꼴의 가변 TTF에서 굵기 400의 모양을 옮긴다.
   python tools/add_jamo.py <NotoSansKR-VF.ttf>  →  assets/hangul.otf"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import devenv

JAMO = range(0x3131, 0x3164)
SAME = '가나다힝뷰쾅'                       # 두 글꼴이 같은 것인지 폭과 테두리로 견주는 글자


def box(glyphs, name):
    from fontTools.pens.boundsPen import BoundsPen
    pen = BoundsPen(glyphs); glyphs[name].draw(pen); return pen.bounds


def main(source):
    from fontTools.pens.qu2cuPen import Qu2CuPen
    from fontTools.pens.t2CharStringPen import T2CharStringPen
    from fontTools.ttLib import TTFont
    from fontTools.varLib.instancer import instantiateVariableFont
    path = devenv.ROOT / 'assets' / 'hangul.otf'
    font, new = TTFont(path), instantiateVariableFont(TTFont(source), {'wght': 400})
    cmap, from_cmap = font.getBestCmap(), new.getBestCmap()
    ours, theirs = font.getGlyphSet(), new.getGlyphSet()
    for ch in SAME:
        a, b = cmap[ord(ch)], from_cmap[ord(ch)]
        far = max(abs(x - y) for x, y in zip(box(ours, a), box(theirs, b)))
        if font['hmtx'][a][0] != new['hmtx'][b][0] or far > 3:
            raise SystemExit(f'다른 글꼴이다: {ch} 폭 {font["hmtx"][a][0]}/{new["hmtx"][b][0]}, 테두리 차이 {far}')
    top = font['CFF '].cff.topDictIndex[0]; strings, order = top.CharStrings, font.getGlyphOrder()
    template = strings[cmap[ord('가')]]; which = top.FDSelect[order.index(cmap[ord('가')])]
    private = top.FDArray[which].Private
    # 새 글자의 이름은 글꼴에 없는 cid 번호
    free = max(int(n[3:]) for n in order if n.startswith('cid')) + 1
    for code in JAMO:
        if code in cmap:
            continue
        name = f'cid{free:05d}'; free += 1; width = new['hmtx'][from_cmap[code]][0]
        pen = T2CharStringPen(width - private.nominalWidthX if width != private.defaultWidthX else None, theirs)
        theirs[from_cmap[code]].draw(Qu2CuPen(pen, max_err=0.5, all_cubic=True, reverse_direction=True))
        glyph = pen.getCharString(private, template.globalSubrs); glyph.fdSelectIndex = which
        strings.charStringsIndex.append(glyph); strings.charStrings[name] = len(strings.charStringsIndex) - 1
        top.charset.append(name) if top.charset is not order else None
        top.FDSelect.append(which); order.append(name)
        font['hmtx'][name] = (width, round(box(theirs, from_cmap[code])[0]))
        for table in font['cmap'].tables:
            if table.isUnicode():
                table.cmap[code] = name
    font.setGlyphOrder(order); top.numGlyphs = font['maxp'].numGlyphs = len(order)
    if hasattr(top, 'CIDCount'):
        top.CIDCount = max(top.CIDCount, free)
    font.save(path)
    print(path.name, len(order), '자', path.stat().st_size, '바이트')


if __name__ == '__main__':
    devenv.use_venv()
    main(sys.argv[1])
