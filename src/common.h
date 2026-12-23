#pragma once
#include <vector>
#include "M5Cardputer.h"

// ---- 键盘事件 (每帧边缘触发) ----
struct KeyEvt {
  std::vector<char> chars;  // 本帧新按下的普通字符键
  bool enter = false;
  bool del = false;
  // 右下角方向键 (ADV 橙标): ';' 上  ',' 左  '.' 下  '/' 右
  // Shift 组合 ':' '<' '>' '?' 等价; 物理键与串口注入通用
  // 用计数而非 bool: 同一帧快速连按多次也能全部生效, 不丢步
  uint8_t up    = 0;
  uint8_t down  = 0;
  uint8_t left  = 0;
  uint8_t right = 0;
};

extern KeyEvt g_evt;          // 由 runMode 每帧填充, 各模式直接读
KeyEvt  pollKeys();           // 更新键盘状态并返回本帧事件
bool    keyHeld(char c);      // 某字符键当前是否按住

// 方向键"按住"状态 (节拍器连调用); 只用主字符, 避免与串口注入控制符 '<' '>' 冲突
inline bool upHeld()    { return keyHeld(';') || keyHeld(':'); }
inline bool downHeld()  { return keyHeld('.') || keyHeld('>'); }
inline bool leftHeld()  { return keyHeld(',') || keyHeld('<'); }
inline bool rightHeld() { return keyHeld('/') || keyHeld('?'); }

// 底部提示条强调色 (由 drawAppHeader / 菜单设置, 让各模式提示条有各自的色)
extern uint16_t g_hintAccent;

// ---- 内置中文点阵字体 (M5GFX 自带 efontCN, 无需外挂字库) ----
#define FNT_SMALL  (&fonts::efontCN_10)
#define FNT_NORMAL (&fonts::efontCN_12)
#define FNT_LARGE  (&fonts::efontCN_16)
#define FNT_HUGE   (&fonts::efontCN_24)

// ---- 双缓冲画布 ----
extern M5Canvas g_cv;
extern bool     g_cvOk;

inline lgfx::v1::LovyanGFX& ui() {
  return g_cvOk ? static_cast<lgfx::v1::LovyanGFX&>(g_cv)
                : static_cast<lgfx::v1::LovyanGFX&>(M5Cardputer.Display);
}

void uiBegin();
void uiFlush();

// ============================================================
//  视觉主题 (深色 + 暖色强调, 统一四模式)
//  RGB565 颜色
// ============================================================
namespace th {
  constexpr uint16_t BG      = 0x0D1826;   // 深蓝黑背景
  constexpr uint16_t PANEL   = 0x1B3048;   // 卡片底 (与背景拉开对比)
  constexpr uint16_t PANEL_HI= 0x2A4A6E;   // 高亮卡片底
  constexpr uint16_t LINE    = 0x3C6288;   // 描边/分隔线
  constexpr uint16_t TEXT    = 0xF0F6FC;   // 主文字
  // 注意: 本文件其余颜色是"24 位字面量被 uint16_t 截断"历史写法(实为 RGB565)。
  // 下面三个提亮值直接给明确的 RGB565, 避免截断成黄绿/亮蓝等突兀色。
  constexpr uint16_t SUB     = 0xBE7B;   // 次要文字: 浅蓝白 (189,208,219), 原紫色 0xC0D9 太暗
  constexpr uint16_t FAINT   = 0x6C54;   // 装饰: 中蓝灰 (107,138,165)
  constexpr uint16_t HINT_BG = 0x0884;   // 底部提示条: 极深蓝黑 (8,16,30), 衬白字
  constexpr uint16_t AMBER   = 0xFEA62B;   // 调音器 琥珀
  constexpr uint16_t GREEN   = 0x3DDC84;   // 练耳 绿
  constexpr uint16_t CYAN    = 0x2DD4D0;   // 曲谱 青
  constexpr uint16_t BLUE    = 0x5AA9F5;   // 节拍器 蓝
  constexpr uint16_t RED     = 0xFF5B6E;   // 警示/低电量
  constexpr uint16_t GOLD    = 0xFFD166;   // 高分/正确
}

inline void clearScreen(uint16_t c = th::BG) { ui().fillScreen(c); }

// 中文文本: size 1=10号 2=12号 3=16号
inline void txt(const char* s, int x, int y, uint8_t size,
                uint16_t fg, uint16_t bg) {
  auto& d = ui();
  d.setFont(size <= 1 ? FNT_SMALL : (size == 2 ? FNT_NORMAL : FNT_LARGE));
  d.setTextSize(1);
  d.setTextColor(fg, bg);
  d.setCursor(x, y);
  d.print(s);
}

inline void bigTxt(const char* s, int x, int y,
                   const lgfx::v1::IFont* f, uint16_t fg, uint16_t bg) {
  auto& d = ui();
  d.setFont(f);
  d.setTextSize(1);
  d.setTextColor(fg, bg);
  d.setCursor(x, y);
  d.print(s);
}

// 测量当前字体下文本宽度(size 同 txt)
inline int textW(const char* s, uint8_t size) {
  auto& d = ui();
  d.setFont(size <= 1 ? FNT_SMALL : (size == 2 ? FNT_NORMAL : FNT_LARGE));
  return d.textWidth(s);
}

// 居中文本 (cx 为中心 x)
inline void txtC(const char* s, int cx, int y, uint8_t size,
                 uint16_t fg, uint16_t bg) {
  txt(s, cx - textW(s, size) / 2, y, size, fg, bg);
}

// ---- 通用绘制组件 ----

// 圆角面板 (填充 + 描边)
inline void panel(int x, int y, int w, int h, uint16_t fill,
                  uint16_t border = th::LINE, int r = 4) {
  auto& d = ui();
  d.fillRoundRect(x, y, w, h, r, fill);
  if (border != fill) d.drawRoundRect(x, y, w, h, r, border);
}

// 顶部标题栏: 左侧模式序号徽章 + 标题 + 右侧电池
// idx: 1..4; accent: 模式强调色
void drawAppHeader(const char* title, uint16_t accent, int idx);

// 底部提示条
void drawAppFooter(const char* hint);

// 电池图标 (右上角)
void drawBattery(int x, int y, uint16_t color = th::SUB);
