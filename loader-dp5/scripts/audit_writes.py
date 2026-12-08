#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""dp5ld の書込み監査。ビルド成果物(逆アセンブル)から、書く先が表に無いものが 0 件であることを機械的に確かめる。
usage: python3 -I -X utf8 scripts/audit_writes.py [build_dir]
  build_dir(既定 build/)の dp5ld.dis・dp5ld.nm・stub.dis・stub.bin・dp5ld.elf・dp5ld.d01 を読む。
出力: build_dir/audit_writes.txt に全文、標準出力に要約。許可外が 1 件でもあれば終了コード 1。

検査(add-in 本体 dp5ld.elf。OS が動いている間のコード):
  A. 書込み命令の全数(mov.b/.w/.l の送り先が @..、movca、tas、stc.l/sts.l、ocbi/ocbp/ocbwb)を関数ごとに数え、スタック(r15 基準)とそれ以外に分ける。
     スタック以外の書込みを持つ関数は WRITERS に載っているものだけ。ocbp は _arch_ocbp_range だけ。
  B. アドレス定数(PC 相対リテラル)の全数。自分の窓(0x70000000〜0x7401FFFF)以外のアドレスらしい値(0x04000000 以上)を、許可表(書く先・読む先・値としてだけ使うもの)と照合する。表に無い値は許可外。
  C. 「読むだけ」の定数(ROM・ID レジスタ・OS の呼び出し口のポインタ)を読み込んだレジスタが、メモリ書込みの送り先(基準)や関数の引数に使われていないこと。
  D. 制御レジスタ書込み・例外・停止命令(ldc、lds(pr 以外)、ldtlb、trapa、sleep、rte)。許可は SR を書く _arch_mask_irq・_arch_set_sr だけ。
  E. stub(位置独立。stub.S): 書込み・制御・キャッシュ命令を全部列挙し、番地の定数を表と突き合わせる。
限界: C の追跡は関数内の局所的で、分岐の合流は区別しない(保守側に倒れる)。A のスタック以外の書込みの送り先は、ここでは解決しない
  (VRAM の座標の範囲は dp5_screen.h のホスト試験の番兵で確かめる)。静的な検査と読解だけで、実行時の書込みの記録は取っていない。
"""
import re
import sys
from collections import defaultdict
from pathlib import Path

CODE_END_SYMS = ('_p10', '_cands', '_font5x7', '_stub_blob_start')
WRITERS = {'_start': 'crt0(loader/stage1/loader_start.S): .bss をゼロにする・.data を写す(自分の窓)', '_s_d': '行バッファ sb・sn(自分の .bss)',
           '_s_emit': 'VRAM の行の描画(sc_line → sc_rect・sc_char。VRAM 0xAC200000 の中)と、LCD 転送(lcd_flush)、行カウンタ sl・sn',
           '_main': '本体: 行バッファ、VRAM、LCD 転送(PORTR・LCD ポート・DMAC0 ch3)、stub の P2 への複写(0xAC39F000)、スタック',
           '_lcd_flush': 'LCD 転送(v4: 窓 0x2A・0x2B と 0x2C を LCD ポートへ、PORTR の bit4、DMAC0 ch3 と DMAOR。SDK lcdc.c の lcdc_set_window・lcdc_copy_vram と同じ番地)',
           '_hold': '保持の各区間の前の描き直し(v4: 行の控え st_txt・st_col の読みと、VRAM の描画、LCD 転送)',
           '_redraw_all': '全行の描き直し(v4: VRAM の描画と LCD 転送)'}
OCBP_FUNCS = {'_arch_ocbp_range'}
CTRL_ALLOWED = {'_arch_mask_irq': {'ldc'}, '_arch_set_sr': {'ldc'}}
# 自分の窓
WIN_LO, WIN_HI = 0x70000000, 0x74020000
# 書く先(定数として持ってよい番地)。値は理由
WRITE_ADDR = {
    0xAC200000: 'VRAM(P2。画面の描画)', 0xAC254000: 'zImage の置き場(P2。OS のファイル API の read の送り先として渡す。自分では書かない)', 0xAC39F000: 'stub の置き場(P2)',
    0x8C000000: 'RAM の P1 先頭(ocbp 書戻しの範囲)', 0x8C200000: 'VRAM の P1(v4: ocbp 書戻しの範囲。描画は P2 へ)', 0x8C254000: 'zImage・stub の P1(ocbp の範囲)',
    0xA405013C: 'PORTR(LCD の RS。bit4 の読み・書き。SDK lcdc.c 49・53 行 lcdc_write_cmd)', 0xB4000000: 'LCD ポート(コマンド 0x2C。SDK lcdc.c 51・82 行)',
    0xFE008050: 'DMAC0 SAR3(+4 DAR3、+8 TCR3、+0xC CHCR3。SDK lcdc.c 83〜85・87 行 lcdc_copy_vram)', 0xFE008060: 'DMAC0 DMAOR(SDK lcdc.c 86・88 行)',
}
# 値としてだけ使うもの(アドレスとして書かない)。DMAC に渡す値、期待値(ROM の語)など
VALUE_ONLY = {0x0C200000: 'DMAC SAR3 の値(VRAM の物理)', 0x14000000: 'DMAC DAR3 の値(LCD ポートの物理)', 0x40101401: 'DMAC CHCR3 の値',
              0x802F9BB0: '照合の期待値 D', 0x8033CFE4: '照合の期待値 T', 0x802F6E1A: '照合の期待値(T の語)', 0x802F6E56: '同', 0x802F6CC8: '同', 0x802F6DE0: '同',
              0xD2024008: '照合の期待値(D の命令列)', 0x002E402B: '同', 0x00090000: '同',
              0x10300B00: '照合の期待値 PVR', 0x43440110: '照合の期待値 CVR', 0x00002C00: '照合の期待値 PRR',
              0x43415349: '照合の期待値("CASI")', 0x4F444943: '同("ODIC")', 0x53303441: '同("S04A")', 0x43313230: '同("C120")',
              0x20100730: '照合の期待値(日時)', 0x09540800: '同', 0x02010201: '同(版)', 0x80260080: '同',
              0x7FFFFFFF: '定数', 0x3B9ACA00: '10 進変換の表(10^9)'}
# 読むだけ(書込みの送り先にならない)。ROM 帯・ID レジスタ・OS の呼び出し口のポインタ
READ_ONLY = {0x74000000: 'OS の呼び出し口のポインタ(DATA 窓の先頭)と OS サービスの入口(読むだけ)', 0x80260000: 'A ヘッダ(ROM。読み)', 0x80260030: 'A の版語(ROM。読み)',
             0xFF000030: 'PVR(読み)', 0xFF000040: 'CVR(読み)', 0xFF000044: 'PRR(読み)',
             0x80000000: 'ROM 帯の下端(照合の範囲検査の定数)', 0x81FFFFF0: 'ROM 帯の上端 - 16(範囲検査)', 0x82000000: 'ROM 帯の終わり(範囲検査)'}
# コンパイラが VRAM や DMAC のレジスタへのオフセットを定数に畳んだもの(ループの終端・行頭など)。範囲で許可する
WRITE_RANGES = [(0xAC1FF000, 0xAC253000, 'VRAM(P2)とそのループ終端(オフセットを畳んだ定数。範囲は VRAM ± 4 KiB)'), (0xFE008050, 0xFE008064, 'DMAC0 ch3 の SAR・DAR・TCR・CHCR・DMAOR')]
READ_RANGES = [(0x80260000, 0x80260040, 'A ヘッダ(ROM。読み)'), (0x802F9BB0, 0x802F9BC0, '呼び出し口 D の先頭 16 バイト(ROM。読み)'), (0x8033CFE4, 0x8033CFF4, '表 T の先頭 16 バイト(ROM。読み)'),
               (0xFF000030, 0xFF000048, 'PVR・CVR・PRR(読み)')]
STORE_MN = ('mov.b', 'mov.w', 'mov.l', 'movca.l', 'movco.l', 'fmov', 'fmov.s')
LINE = re.compile(r'^\s*([0-9a-f]+):\t([0-9a-f ]+?)\s*\t(\S+)\s*(.*)$')
FUNC = re.compile(r'^([0-9a-f]+) <([^>]+)>:$')


def ro(v):
    if v in READ_ONLY:
        return READ_ONLY[v]
    for lo, hi, why in READ_RANGES:
        if lo <= v < hi:
            return why
    return None


def wr(v):
    for lo, hi, why in WRITE_RANGES:
        if lo <= v < hi:
            return why
    return None


def split_ops(s):
    s = s.split('!')[0].strip()
    out, depth, cur = [], 0, ''
    for ch in s:
        depth += (ch == '(') - (ch == ')')
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    out.append(cur.strip())
    return out


def parse(dis_path):
    funcs, cur = [], None
    for ln in Path(dis_path).read_text().splitlines():
        m = FUNC.match(ln)
        if m:
            cur = (m.group(2), [])
            funcs.append(cur)
            continue
        m = LINE.match(ln)
        if m and cur is not None:
            rest = m.group(4)
            cm = re.search(r'!\s*([0-9a-f]+)', rest)
            cur[1].append({'addr': int(m.group(1), 16), 'raw': m.group(2).replace(' ', ''), 'mn': m.group(3), 'ops': split_ops(rest), 'cmt': int(cm.group(1), 16) if cm else None})
    return funcs


def pool_set(funcs):
    pool = set()
    for _, insns in funcs:
        for i in insns:
            if i['mn'] in ('mov.l', 'mova', 'mov.w') and i['ops'] and re.match(r'^[0-9a-f]+\b', i['ops'][0]):
                t = int(i['ops'][0].split()[0], 16)
                for k in range(2 if i['mn'] == 'mov.w' else 4):
                    pool.add(t + k)
    return pool


def is_store(i):
    mn, ops = i['mn'], i['ops']
    if mn in STORE_MN and len(ops) == 2 and ops[1].startswith('@'):
        return True
    if mn in ('stc.l', 'sts.l') and len(ops) == 2 and ops[1].startswith('@'):
        return True
    return mn in ('tas.b', 'ocbi', 'ocbp', 'ocbwb')


def dest_base(i):
    d = i['ops'][-1] if i['mn'] not in ('tas.b', 'ocbi', 'ocbp', 'ocbwb') else i['ops'][0]
    m = re.match(r'^@-?(r\d+)\+?$|^@\(-?\d+,(r\d+|gbr)\)$|^@\(r0,(r\d+)\)$', d)
    return (m.group(1) or m.group(2) or m.group(3)) if m else None


def reg_uses(insns, start, reg):
    """insns[start] が reg に定数を読み込んだ。以降の reg(とそこから写した先)の使われ方を返す: 書込みの基準・メモリへ書いた値・関数の引数。"""
    problems, live = [], {reg}
    for j in range(start + 1, len(insns)):
        i = insns[j]
        mn, ops = i['mn'], i['ops']
        if is_store(i):
            b = dest_base(i)
            if b in live:
                problems.append((i, 'used as store base'))
            if mn in STORE_MN + ('stc.l', 'sts.l') and ops[0] in live:
                problems.append((i, 'address value stored to memory'))
        if not is_store(i) and len(ops) == 2 and ops[1].startswith('r') and not ops[0].startswith('@') and not mn.startswith('mov.') and mn not in ('jsr', 'jmp', 'bsr') and not mn.startswith('cmp') and mn != 'tst' and ops[0] in live:
            live.add(ops[1])
        if mn == 'mov' and len(ops) == 2 and ops[0] not in live and ops[1] in live:
            live.discard(ops[1])
        if mn in ('mov.b', 'mov.w', 'mov.l') and len(ops) == 2 and ops[1] in live and not ops[1].startswith('@'):
            live.discard(ops[1])
        if mn in ('jsr', 'bsr'):
            for a in ('r4', 'r5', 'r6', 'r7'):
                if a in live:
                    problems.append((i, 'address passed to function in %s' % a))
            for a in ('r0', 'r1', 'r2', 'r3', 'r4', 'r5', 'r6', 'r7'):
                live.discard(a)
        if not live:
            break
    return problems


def main():
    args = sys.argv[1:]
    bd = Path(args[0]) if args else Path(__file__).resolve().parent.parent / 'build'
    out, bad = ['# dp5ld 書込み監査(自動生成。scripts/audit_writes.py)', ''], []

    # ---- add-in 本体 ----
    nm = []
    for ln in (bd / 'dp5ld.nm').read_text().splitlines():
        p = ln.split()
        if len(p) >= 3:
            nm.append((int(p[0], 16), p[-1]))
    code_end = min(a for a, n in nm if any(n.startswith(s) for s in CODE_END_SYMS))
    funcs = parse(bd / 'dp5ld.dis')
    pool = pool_set(funcs)
    code = [(n, [i for i in ins if i['addr'] not in pool and i['addr'] < code_end]) for n, ins in funcs if n not in [x for x in ()]]
    code = [(n, ins) for n, ins in code if ins]
    out.append('コードの範囲: 0x70000080〜0x%08X(これより上は .rodata: 表・文字列・フォント・stub の像)' % code_end)
    out += ['', '## A. 書込み命令の全数(関数別。add-in 本体)', '%-18s %6s %9s  %s' % ('function', 'stack', 'non-stack', '許可された理由')]
    tot_s = tot_o = 0
    for name, insns in code:
        st = sum(1 for i in insns if is_store(i) and dest_base(i) == 'r15')
        ot = [i for i in insns if is_store(i) and dest_base(i) != 'r15' and i['mn'] not in ('ocbp', 'ocbi', 'ocbwb')]
        if st or ot:
            why = WRITERS.get(name)
            out.append('%-18s %6d %9d  %s' % (name, st, len(ot), why or '*** 許可外'))
            if ot and why is None:
                bad.append('A: non-stack store in %s' % name)
        tot_s += st
        tot_o += len(ot)
    out.append('%-18s %6d %9d' % ('TOTAL', tot_s, tot_o))
    ocb = [(n, i) for n, ins in code for i in ins if i['mn'] in ('ocbi', 'ocbp', 'ocbwb')]
    out.append('キャッシュ書戻し(ocbp 等): %d 件(%s)' % (len(ocb), ', '.join(sorted({n for n, _ in ocb}))))
    for n, i in ocb:
        if n not in OCBP_FUNCS or i['mn'] != 'ocbp':
            bad.append('A: %s in %s' % (i['mn'], n))
    other = [(n, i) for n, ins in code for i in ins if i['mn'] in ('tas.b', 'movca.l', 'movco.l')]
    out.append('tas・movca・movco: %d 件' % len(other))
    for n, i in other:
        bad.append('A: %s in %s' % (i['mn'], n))

    out += ['', '## B. アドレス定数(PC 相対リテラル。自分の窓 0x7xxxxxxx と小さい値を除く)の全数']
    lits = defaultdict(set)
    for name, insns in code:
        for i in insns:
            if i['mn'] == 'mov.l' and i['cmt'] is not None and len(i['ops']) == 2 and re.match(r'^[0-9a-f]+\b', i['ops'][0]):
                lits[i['cmt']].add(name)
    for v in sorted(lits):
        names = ','.join(sorted(lits[v]))
        if WIN_LO <= v < WIN_HI:
            continue
        if v < 0x04000000:
            tag = 'small constant'
        elif v in WRITE_ADDR:
            tag = 'WRITE-OK(%s)' % WRITE_ADDR[v]
        elif ro(v):
            tag = 'READ-ONLY(%s)' % ro(v)
        elif wr(v):
            tag = 'WRITE-OK(%s)' % wr(v)
        elif v in VALUE_ONLY:
            tag = 'VALUE-ONLY(%s)' % VALUE_ONLY[v]
        else:
            tag = '*** NOT IN ALLOW LIST'
            bad.append('B: literal %08X in %s' % (v, names))
        out.append('0x%08X %-70s %s' % (v, tag, names))
    out.append('(自分の窓の定数は %d 種。変数・表・文字列の番地)' % sum(1 for v in lits if WIN_LO <= v < WIN_HI))

    out += ['', '## C. 読むだけの定数の使われ方']
    checked = 0
    for name, insns in code:
        for k, i in enumerate(insns):
            if i['mn'] == 'mov.l' and i['cmt'] is not None and ro(i['cmt']) and len(i['ops']) == 2 and re.match(r'^[0-9a-f]+\b', i['ops'][0]):
                checked += 1
                pr = reg_uses(insns, k, i['ops'][1])
                out.append('%08x %-12s 0x%08X %-50s %s' % (i['addr'], name, i['cmt'], ro(i['cmt'])[:48], 'OK' if not pr else 'PROBLEM'))
                for pi, why in pr:
                    out.append('    %08x %s %s : %s' % (pi['addr'], pi['mn'], ','.join(pi['ops']), why))
                    bad.append('C: %08x %s: %s' % (pi['addr'], name, why))
    out.append('検査した定数の読み込み: %d 件' % checked)

    out += ['', '## D. 制御レジスタ書込み・例外・停止命令(add-in 本体)']
    ctrl = [(n, i) for n, ins in code for i in ins
            if i['mn'] in ('ldc', 'ldc.l', 'trapa', 'sleep', 'rte', 'ldtlb') or (i['mn'] in ('lds', 'lds.l') and i['ops'][-1] not in ('pr', 'macl', 'mach'))]
    for n, i in ctrl:
        ok = n in CTRL_ALLOWED and i['mn'] in CTRL_ALLOWED[n] and i['ops'][-1] == 'sr'
        out.append('%08x %-18s %s %s %s' % (i['addr'], n, i['mn'], ','.join(i['ops']), 'OK(SR)' if ok else '*** 許可外'))
        if not ok:
            bad.append('D: %08x %s %s' % (i['addr'], n, i['mn']))
    out.append('%d 件' % len(ctrl))

    # ---- E. stub ----
    out += ['', '## E. stub(stub.S。P2 で実行)']
    sf = parse(bd / 'stub.dis')
    stub_insns = [i for _, ins in sf for i in ins]
    spool = pool_set(sf)
    # stub のコードは _vecs(0x300)より前。プール(.long の語)は命令から除く
    sins = [i for i in stub_insns if i['addr'] not in spool and i['addr'] < 0x300]
    out.append('静的: 書込み・制御・キャッシュ命令の全数(stub のコード部。表は定数の追跡: 直前にその基準レジスタへ読み込んだ定数)')
    last_const = {}
    nstore = 0
    for i in sins:
        mn, ops = i['mn'], i['ops']
        if mn == 'mov.l' and i['cmt'] is not None and len(ops) == 2 and re.match(r'^[0-9a-f]+\b', ops[0]):
            last_const[ops[1]] = i['cmt']
        elif mn == 'mov' and len(ops) == 2 and ops[0].startswith('#') and ops[1].startswith('r'):
            last_const[ops[1]] = None
        if is_store(i) or mn in ('ldc', 'ldc.l', 'lds', 'icbi', 'synco', 'jmp', 'tas.b'):
            b = dest_base(i) if is_store(i) else None
            c = last_const.get(b) if b else None
            if is_store(i):
                nstore += 1
            out.append('  %04x %-8s %-22s base=%s const=%s' % (i['addr'], mn, ','.join(ops), b or '-', ('0x%08X' % c) if c else '-'))
    out.append('  書込み(メモリ・周辺へ)命令: %d 件' % nstore)
    for i in sins:
        if i['mn'] in ('ldtlb', 'trapa', 'sleep', 'rte', 'tas.b', 'movca.l', 'movco.l'):
            bad.append('F: %s in stub' % i['mn'])
    sdata = (bd / 'stub.bin').read_bytes()
    out.append('  stub の大きさ: %d バイト(上限 0x1000)' % len(sdata))
    if len(sdata) > 0x1000:
        bad.append('F: stub too large')

    out += ['', '## 許可外: %d 件' % len(bad)] + bad
    (bd / 'audit_writes.txt').write_text('\n'.join(out) + '\n', encoding='utf-8')
    print('A: stack=%d non-stack=%d ocbp=%d | B: constants=%d | C: checked=%d | D: ctrl=%d | E: stub stores=%d | NOT-OK=%d' % (tot_s, tot_o, len(ocb), len(lits), checked, len(ctrl), nstore, len(bad)))
    for b in bad[:40]:
        print('  NOT-OK', b)
    sys.exit(1 if bad else 0)


main()
