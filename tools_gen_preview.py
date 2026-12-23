# -*- coding: utf-8 -*-
"""离线高保真预览: 用与固件一致的 RGB565 颜色/坐标/字号, 模拟 240x135 屏幕。
设备不在手边时用它替代实机截图, 检查文字是否裁切/重叠。
用法: python tools_gen_preview.py  ->  preview/tab_preview.html
"""
import re, html, os

def rgb(v):
    r = (v >> 11) & 31; g = (v >> 5) & 63; b = v & 31
    return "#%02X%02X%02X" % (r * 255 // 31, g * 255 // 63, b * 255 // 31)

BG, PANEL, PANEL_HI, LINE = rgb(0x0D1826), rgb(0x1B3048), rgb(0x2A4A6E), rgb(0x3C6288)
TEXT, SUB, FAINT, HINT_BG = rgb(0xF6FC), rgb(0xBE7B), rgb(0x6C54), rgb(0x0884)
CYAN, GREEN = rgb(0xD4D0), rgb(0xDC84)   # th:: 实际截断值, 与实机一致
C_BLOW, C_DRAW = rgb(0xFD87), rgb(0x3EBA)  # 吹琥珀 / 吸青 (明确 16 位)

BASE = os.path.dirname(os.path.abspath(__file__))
txt = open(os.path.join(BASE, "src/song_data.h"), encoding="utf-8").read()
songs = []
for name, body in re.findall(r'\{"([^"]+)",\s*\n(.*?)\n  \},', txt, re.S):
    lines = [m.group(1).replace(r"\n", "")
             for m in re.finditer(r'"((?:[^"\\]|\\.)*)"', body)]
    toks, phrase = [], [0]
    for ln in lines:
        toks += ln.split()
        phrase.append(len(toks))
    ls = []
    for pi in range(len(phrase) - 1):
        for k in range(phrase[pi], phrase[pi + 1], 10):
            ls.append(k)
    songs.append((name, toks, ls))
N = len(songs)
COLS, VISIBLE, SLOT_W, X0, ROW_Y0, ROW_H = 10, 4, 23, 6, 44, 14

def esc(s):
    return html.escape(s, quote=True)

def screen(idx, page):
    """静态翻阅界面: page 从 0 开始, 每页 VISIBLE 行。"""
    name, toks, ls = songs[idx]
    n, lc = len(toks), len(ls)
    pageN = (lc + VISIBLE - 1) // VISIBLE
    page = page % pageN
    top = page * VISIBLE
    o = []
    A = o.append
    A('<svg viewBox="0 0 240 135" width="720" height="405" '
      'xmlns="http://www.w3.org/2000/svg" style="background:%s;image-rendering:pixelated">' % BG)
    # 顶部标题栏
    A('<rect x="0" y="0" width="240" height="22" fill="%s"/>' % PANEL)
    A('<rect x="0" y="21" width="240" height="1" fill="%s"/>' % CYAN)
    A('<rect x="0" y="0" width="3" height="21" fill="%s"/>' % CYAN)
    A('<rect x="9" y="4" width="14" height="14" rx="3" fill="%s"/>' % CYAN)
    A('<text x="16" y="15" font-size="10" fill="%s" text-anchor="middle">3</text>' % BG)
    A('<text x="30" y="16" font-size="12" fill="%s" font-family="sans-serif">口琴曲谱</text>' % TEXT)
    # 电池
    A('<rect x="200" y="5" width="30" height="13" rx="2" fill="none" stroke="%s"/>' % SUB)
    A('<rect x="230" y="9" width="2" height="5" fill="%s"/>' % SUB)
    A('<rect x="203" y="8" width="20" height="7" fill="%s"/>' % GREEN)
    # 曲目信息卡
    A('<rect x="8" y="23" width="224" height="19" rx="4" fill="%s" stroke="%s"/>' % (PANEL, LINE))
    A('<text x="14" y="37" font-size="12" fill="%s" font-family="sans-serif">%s</text>' % (TEXT, esc(name)))
    A('<text x="226" y="36" font-size="10" fill="%s" text-anchor="end">%02d/%02d  %d音</text>'
      % (SUB, idx + 1, N, n))
    # 谱面 4 行, 静态无高亮
    for r in range(VISIBLE):
        li = top + r
        if li >= lc:
            break
        a = ls[li]
        b = ls[li + 1] if li + 1 < lc else n
        y = ROW_Y0 + r * ROW_H
        for i in range(a, min(b, a + COLS)):
            x = X0 + (i - a) * SLOT_W
            t = toks[i]
            fg = FAINT if t == "-" else (C_DRAW if t.endswith("D") else C_BLOW)
            A('<text x="%d" y="%d" font-size="11" font-weight="bold" fill="%s" '
              'text-anchor="middle" font-family="monospace">%s</text>'
              % (x + (SLOT_W - 2) // 2, y + 10, fg, esc(t)))
    # 进度条: 当前页在全曲的位置
    prog = (page + 1) * 224 // pageN
    A('<rect x="8" y="103" width="224" height="3" fill="%s"/>' % LINE)
    A('<rect x="8" y="103" width="%d" height="3" fill="%s"/>' % (prog, CYAN))
    # 状态行: 页码 / 吹吸颜色图例 / 共几音
    A('<text x="8" y="117" font-size="10" fill="%s" font-family="sans-serif">第 %d/%d 页</text>'
      % (SUB, page + 1, pageN))
    A('<text x="100" y="117" font-size="10" fill="%s" font-family="sans-serif">B吹</text>' % C_BLOW)
    A('<text x="138" y="117" font-size="10" fill="%s" font-family="sans-serif">D吸</text>' % C_DRAW)
    A('<text x="232" y="117" font-size="10" fill="%s" text-anchor="end" font-family="sans-serif">共 %d 音</text>'
      % (SUB, n))
    # 底部提示条
    A('<rect x="0" y="121" width="240" height="14" fill="%s"/>' % HINT_BG)
    A('<rect x="0" y="121" width="240" height="1" fill="%s"/>' % CYAN)
    cx, cy = 11, 128
    for pts in ("%d,%d %d,%d %d,%d" % (cx, cy - 5, cx - 3, cy - 1, cx + 3, cy - 1),
                "%d,%d %d,%d %d,%d" % (cx, cy + 5, cx - 3, cy + 1, cx + 3, cy + 1),
                "%d,%d %d,%d %d,%d" % (cx - 5, cy, cx - 1, cy - 3, cx - 1, cy + 3),
                "%d,%d %d,%d %d,%d" % (cx + 5, cy, cx + 1, cy - 3, cx + 1, cy + 3)):
        A('<polygon points="%s" fill="%s"/>' % (pts, CYAN))
    A('<text x="22" y="131" font-size="12" fill="%s" font-family="sans-serif">'
      '左右翻页 上下换曲 DEL返回</text>' % TEXT)
    A("</svg>")
    return "\n".join(o)

cards = [
    (0, 0, "《欢乐颂》第 1 页 · 静态谱面，无高亮、无播放"),
    (0, 1, "《欢乐颂》第 2 页 · 左右翻页，页码与进度条同步"),
    (16, 0, "《好想好想》含 10D / 10B 两位数孔位"),
]
parts = []
for idx, page, cap in cards:
    parts.append('<div class="card"><div class="cap">%s</div>%s</div>' % (esc(cap), screen(idx, page)))

doc = """<!DOCTYPE html>
<html lang="zh-CN"><head><meta charset="utf-8"><title>口琴曲谱模式 · 离线预览</title>
<style>
body{background:#0b1018;color:#e6edf5;font-family:-apple-system,"Microsoft YaHei",sans-serif;margin:0;padding:28px}
h1{font-size:20px;margin:0 0 6px} .sub{color:#8fa6bd;font-size:13px;margin-bottom:22px;line-height:1.7}
.wrap{display:flex;flex-wrap:wrap;gap:26px}
.card{background:#141c28;border:1px solid #2b3a4d;border-radius:10px;padding:14px}
.cap{font-size:13px;color:%s;margin-bottom:10px}
svg{border:2px solid #3a4b60;border-radius:4px;display:block}
.legend{margin-top:24px;background:#141c28;border:1px solid #2b3a4d;border-radius:10px;padding:16px;font-size:13px;line-height:2}
.k{color:%s;font-weight:bold} .d{color:%s;font-weight:bold}
code{background:#1e2a3a;padding:2px 6px;border-radius:4px;color:#ffd8a8}
</style></head><body>
<h1>口琴曲谱模式 — 离线预览（纯翻阅版 v1.2.0）</h1>
<div class="sub">按固件的真实 RGB565 颜色、240×135 坐标与字号高保真模拟（放大 3 倍）。<br>
曲库来自 <code>口琴.docx</code>，共 %d 首、1244 个 BD 吹吸谱记号，保留原文档乐句分行。</div>
<div class="wrap">%s</div>
<div class="legend">
<b>怎么看</b>：<span class="k">琥珀橙 = B 吹</span>，<span class="d">青色 = D 吸</span>；状态行给出页码、颜色图例与全曲记号数。<br>
<b>按键</b>：<code>左/右</code> 翻页（一次 4 行、循环），<code>上/下</code> 循环换曲（%d 首），<code>DEL</code> 返回菜单。<br>
谱面静态不滚动、不播放、不发声 —— 对着屏幕上的吹吸谱自己吹；每页 4 行 × 每行最多 10 个记号，长乐句自动折行但不跨句。
</div></body></html>""" % (C_DRAW, C_BLOW, C_DRAW, N, "".join(parts), N)

out = os.path.join(BASE, "preview/tab_preview.html")
os.makedirs(os.path.dirname(out), exist_ok=True)
open(out, "w", encoding="utf-8").write(doc)
print("生成 %s, %d 字节; 曲目数 %d" % (out, len(doc), N))
