// ============================================================
//  模式 3: 口琴曲谱 (BD 吹吸谱) —— 纯翻阅, 不发声
//  曲库来自 口琴.docx: 17 首, 记号 "4B"=4孔吹 "5D"=5孔吸 "10D"=10孔吸
//  用法: 对着屏幕上的吹吸谱自己吹, 谱面静态不自动滚动、不播放、不发声。
//  方向键: 左/右 翻页(一次 4 行, 循环), 上/下 换曲(17 首循环); a/d/w/s 兼容
// ============================================================
#include "common.h"
#include "modes.h"
#include "song_data.h"
#include <vector>

namespace {
// 明确的 16 位 RGB565: 避免 24 位字面量被 uint16_t 截断成怪色 (历史坑)
constexpr uint16_t C_BLOW = 0xFD87;   // 吹 B: 琥珀橙 (255,176,60)
constexpr uint16_t C_DRAW = 0x3EBA;   // 吸 D: 青     (60,214,214)

struct Tok { int8_t hole; bool draw; int8_t bend; bool rest; };

std::vector<Tok> toks;
std::vector<int> lineStarts;          // 每个"显示行"的起始 token 索引

int songIdx = 0;
int topLine = 0;                      // 当前页的首个显示行索引 (步进 VISIBLE)

const int COLS    = 10;               // 每行最多记号数
const int VISIBLE = 4;                // 每页可见行数
const int SLOT_W  = 23;
const int X0      = 6;
const int ROW_Y0  = 44;
const int ROW_H   = 14;
}  // namespace

static int pageCount() {
  return ((int)lineStarts.size() + VISIBLE - 1) / VISIBLE;
}

// 解析一首曲子: 支持两位数孔位 (10D), 保留 \n 乐句边界, 再按 COLS 折成显示行
static void parseSong(int idx) {
  toks.clear();
  lineStarts.clear();
  const char* s = SONGS[idx].tab;

  std::vector<int> phrase;            // 原文档每个乐句的起点
  phrase.push_back(0);

  int hole = 0, bends = 0;
  bool draw = false, inTok = false, rest = false;
  auto flush = [&]() {
    if (!inTok) return;
    if (rest || hole < 1 || hole > 10)
      toks.push_back({0, false, 0, true});
    else
      toks.push_back({(int8_t)hole, draw, (int8_t)bends, false});
    hole = 0; bends = 0; inTok = false; rest = false;
  };

  for (const char* p = s; ; p++) {
    char c = *p;
    if (c == ' ' || c == '\n' || c == '\0') {
      flush();
      if (c == '\n') phrase.push_back((int)toks.size());
      if (c == '\0') break;
    } else if (c == '-')                  { rest = true; inTok = true; }
    else if (c >= '0' && c <= '9')        { hole = hole * 10 + (c - '0'); inTok = true; }
    else if (c == 'B' || c == 'b')        { draw = false; inTok = true; }
    else if (c == 'D' || c == 'd')        { draw = true;  inTok = true; }
    else if (c == '\'')                   { bends++; inTok = true; }
  }

  // 折行: 不跨原乐句, 每行最多 COLS 个记号
  for (size_t pi = 0; pi < phrase.size(); ++pi) {
    int a = phrase[pi];
    int b = (pi + 1 < phrase.size()) ? phrase[pi + 1] : (int)toks.size();
    for (int k = a; k < b; k += COLS) lineStarts.push_back(k);
  }
  if (lineStarts.empty()) lineStarts.push_back(0);
  if (toks.empty())       toks.push_back({0, false, 0, true});
  Serial.printf("[tab] song=%d %s, %d notes, %d lines, %d pages\n",
                idx, SONGS[idx].name, (int)toks.size(),
                (int)lineStarts.size(), pageCount());
}

static void changeSong(int delta) {
  int d = ((delta % SONG_N) + SONG_N) % SONG_N;
  songIdx = (songIdx + d) % SONG_N;
  topLine = 0;
  parseSong(songIdx);
}

static void drawAll() {
  auto& d = ui();
  clearScreen(th::BG);
  drawAppHeader("口琴曲谱", th::CYAN, 3);
  drawAppFooter("左右翻页 上下换曲 DEL返回");

  // ---- 曲目信息卡: 曲名 + 序号/总数 + 记号总数 ----
  panel(8, 23, d.width() - 16, 19, th::PANEL, th::LINE, 4);
  txt(SONGS[songIdx].name, 14, 26, 2, th::TEXT, th::PANEL);
  char hd[24];
  snprintf(hd, sizeof(hd), "%02d/%02d  %d音", songIdx + 1, SONG_N, (int)toks.size());
  txt(hd, d.width() - 14 - textW(hd, 1), 27, 1, th::SUB, th::PANEL);

  // ---- 谱面: 静态多行 BD 吹吸谱, 吹=琥珀 / 吸=青, 无高亮无自动滚动 ----
  d.setFont(&fonts::FreeMonoBold9pt7b);
  d.setTextSize(1);
  int n  = (int)toks.size();
  int lc = (int)lineStarts.size();

  for (int r = 0; r < VISIBLE; r++) {
    int li = topLine + r;
    if (li >= lc) break;
    int a = lineStarts[li];
    int b = (li + 1 < lc) ? lineStarts[li + 1] : n;
    int y = ROW_Y0 + r * ROW_H;

    for (int i = a; i < b && (i - a) < COLS; i++) {
      int x = X0 + (i - a) * SLOT_W;
      const Tok& t = toks[i];
      char lb[10];
      if (t.rest) {
        snprintf(lb, sizeof(lb), "-");
      } else {
        char ap[4] = "";
        for (int k = 0; k < t.bend && k < 3; k++) ap[k] = '\'';
        ap[t.bend > 3 ? 3 : t.bend] = '\0';
        snprintf(lb, sizeof(lb), "%d%c%s", t.hole, t.draw ? 'D' : 'B', ap);
      }
      uint16_t fg = t.rest ? th::FAINT : (t.draw ? C_DRAW : C_BLOW);
      int tw = d.textWidth(lb);
      d.setTextColor(fg, th::BG);
      d.setCursor(x + (SLOT_W - 2 - tw) / 2 - 1, y + 1);
      d.print(lb);
    }
  }

  // ---- 进度条: 当前页在全曲的位置 ----
  int pageN = pageCount();
  int page  = topLine / VISIBLE;
  int prog  = pageN > 0 ? (page + 1) * (d.width() - 16) / pageN : 0;
  d.fillRect(8, 103, d.width() - 16, 3, th::LINE);
  d.fillRect(8, 103, prog, 3, th::CYAN);

  // ---- 状态行: 页码 / 吹吸颜色图例 / 共几音 ----
  char pg[16];
  snprintf(pg, sizeof(pg), "第 %d/%d 页", page + 1, pageN);
  txt(pg, 8, 108, 1, th::SUB, th::BG);
  txt("B吹", 100, 108, 1, C_BLOW, th::BG);
  txt("D吸", 138, 108, 1, C_DRAW, th::BG);
  char st[20];
  snprintf(st, sizeof(st), "共 %d 音", n);
  txt(st, d.width() - 8 - textW(st, 1), 108, 1, th::SUB, th::BG);

  uiFlush();
}

void tabSetup() {
  // 纯翻阅模式不碰音频: 不启动 Speaker, 也不切 ES8311。
  // 少了 codec 切换, 也避开与麦克风模式争用 I2S 的风险。
  parseSong(songIdx);
  topLine = 0;
  drawAll();
}

void tabFrame() {
  bool dirty = false;
  int page = (int)g_evt.right - (int)g_evt.left;   // 左/右 翻页
  int song = (int)g_evt.down  - (int)g_evt.up;     // 上/下 换曲

  for (char c : g_evt.chars) {
    if (c == 'a' || c == 'w') page--;
    if (c == 'd' || c == 's') page++;
    if (c == 'n') song++;
  }

  if (song != 0) { changeSong(song); dirty = true; }
  if (page != 0) {
    int pageN = pageCount();
    int pg = ((topLine / VISIBLE + page) % pageN + pageN) % pageN;
    topLine = pg * VISIBLE;
    Serial.printf("[tab] page=%d/%d topline=%d\n", pg + 1, pageN, topLine);
    dirty = true;
  }

  if (dirty) drawAll();
}
