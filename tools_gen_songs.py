# -*- coding: utf-8 -*-
r"""从 口琴.docx 提取 BD 吹吸谱, 生成 src/song_data.h。
用法: python tools_gen_songs.py [docx路径]
默认读当前目录的 口琴.docx (也可命令行传入)。

清洗规则:
- 每个非空段落若含 \d{1,2}[BD] 记号则视为谱行, 否则视为曲名(标题)
- 用正则 \d{1,2}[BbDd] 提取记号, 自动丢弃中英文逗号/括号/多余空格/段内换行
- 保留原文档的乐句分行, 行间用 \n 分隔
- 校验每个记号在 harp_map.h 的自然音位表中存在
"""
import re, io, sys, os

BASE = os.path.dirname(os.path.abspath(__file__))
DOCX = sys.argv[1] if len(sys.argv) > 1 else "口琴.docx"
TOKEN = re.compile(r"\d{1,2}[BbDd]")

def paragraphs(path):
    """纯标准库读 docx 段落文本 (WordprocessingML)"""
    import zipfile, xml.etree.ElementTree as ET
    W = "{http://schemas.openxmlformats.org/wordprocessingml/2006/main}"
    with zipfile.ZipFile(path) as z:
        root = ET.fromstring(z.read("word/document.xml"))
    for p in root.iter(W + "p"):
        parts = []
        for node in p.iter():
            if node.tag == W + "t":
                parts.append(node.text or "")
            elif node.tag == W + "br":
                parts.append("\n")
        yield "".join(parts)

def main():
    songs, cur_name, cur_lines = [], None, []
    for raw in paragraphs(DOCX):
        toks = [t.upper() for t in TOKEN.findall(raw)]
        if toks:
            if cur_name is not None:
                cur_lines.append(" ".join(toks))
        else:
            s = raw.strip()
            if not s:
                continue
            if cur_name is not None and cur_lines:
                songs.append((cur_name, cur_lines))
            cur_name, cur_lines = s, []
    if cur_name is not None and cur_lines:
        songs.append((cur_name, cur_lines))

    # 音位表核对 (自然音 bend=0)
    have = set()
    for line in open(os.path.join(BASE, "src/harp_map.h"), encoding="utf-8"):
        m = re.search(r"\{\s*\d+\s*,\s*(\d+)\s*,\s*(true|false)\s*,\s*(\d+)\s*\}", line)
        if m and int(m.group(3)) == 0:
            have.add("%s%s" % (int(m.group(1)), "D" if m.group(2) == "true" else "B"))
    used = set()
    for _, lines in songs:
        for l in lines:
            used.update(l.split())
    missing = sorted(used - have, key=lambda x: (int(re.match(r"\d+", x).group()), x))
    if missing:
        print("!! 警告: 以下记号在音位表中缺失, 播放会静音:", missing)
    else:
        print("音位核对通过: %d 种记号全部有对应音位" % len(used))

    out = io.StringIO()
    out.write("#pragma once\n")
    out.write("// ============================================================\n")
    out.write("//  内置曲库: 来自 口琴.docx 的 BD 吹吸谱 (用户只会看吹吸谱)\n")
    out.write("//  记号: 数字=孔位, B=吹(blow), D=吸(draw); \\n 分隔原文档的乐句行\n")
    out.write("//  由 tools_gen_songs.py 从文档自动生成, 请勿手改\n")
    out.write("// ============================================================\n")
    out.write("struct Song { const char* name; const char* tab; };\n\n")
    out.write("static const Song SONGS[] = {\n")
    for name, lines in songs:
        out.write('  {"%s",\n' % name)
        for i, l in enumerate(lines):
            out.write('    "%s%s"\n' % (l, r"\n" if i < len(lines) - 1 else ""))
        out.write("  },\n")
    out.write("};\n")
    out.write("static const int SONG_N = sizeof(SONGS) / sizeof(SONGS[0]);\n")
    path = os.path.join(BASE, "src/song_data.h")
    open(path, "w", encoding="utf-8").write(out.getvalue())
    total = sum(len(l.split()) for _, lines in songs for l in lines)
    print("生成 %s: %d 首, %d 个记号, %d 字节"
          % (path, len(songs), total, len(out.getvalue())))
    for name, lines in songs:
        print("  %-14s %2d 句  %3d 记号" % (name, len(lines), sum(len(l.split()) for l in lines)))

if __name__ == "__main__":
    main()
