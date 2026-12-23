// ============================================================
//  模式 5: 节拍器
//  4/4 拍, 第 1 拍重音, 屏幕圆点显示当前拍
//  OK 启停, 方向键 上/下 ±5 左/右 ±1 (可按住连调); w/s/a/d 保留兼容
// ============================================================
#include "common.h"
#include "modes.h"
#include "audio.h"

namespace {
int      bpm   = 100;
int      beat  = -1;          // -1 = 未开始
bool     run   = false;
uint32_t nextT = 0;
}  // namespace

static void drawUI() {
  auto& d = ui();
  clearScreen(th::BG);
  drawAppHeader("节拍器", th::BLUE, 4);
  drawAppFooter("OK 启停  上下 ±5  左右 ±1  DEL 返回");

  // BPM 大卡
  panel(10, 30, 130, 62, th::PANEL, th::LINE, 5);
  char b[16];
  snprintf(b, sizeof(b), "%d", bpm);
  bigTxt(b, 20, 34, FNT_HUGE, run ? th::GREEN : th::TEXT, th::PANEL);
  txt("拍 / 分  BPM", 22, 68, 1, th::SUB, th::PANEL);

  // 运行状态卡: 文字按卡片真实中心居中, 避免越出卡片压到左侧 BPM 卡
  int rx = 146, rw = d.width() - 156, rcx = rx + rw / 2;
  panel(rx, 30, rw, 62, th::PANEL, th::LINE, 5);
  txtC(run ? "运行中" : "已停止", rcx, 42, 2,
       run ? th::GREEN : th::SUB, th::PANEL);
  txtC("4 / 4 拍", rcx, 68, 1, th::SUB, th::PANEL);

  // 四个拍点 (当前拍放大高亮)
  const int bx = 40, by = 104, gap = 52;
  for (int i = 0; i < 4; i++) {
    bool on = (run && i == beat);
    uint16_t c = on ? (i == 0 ? th::AMBER : th::GREEN) : th::LINE;
    int r = on ? 10 : 7;
    if (on) d.fillCircle(bx + i * gap, by, r + 3, th::PANEL_HI);
    d.fillCircle(bx + i * gap, by, r, c);
  }

  uiFlush();
}

void metroSetup() {
  audioForSpeaker();                 // 确保 ES8311 处于扬声器模式 (DAC 使能)
  run  = false;
  beat = -1;
  drawUI();
}

void metroFrame() {
  bool dirty = false;

  for (char c : g_evt.chars)
    if (c == ' ') { run = !run; beat = -1; nextT = millis(); dirty = true; }
  if (g_evt.enter) { run = !run; beat = -1; nextT = millis(); dirty = true; }

  // BPM 调节: 方向键(或 w/s/a/d 兼容) 首按立即生效, 按住 300ms 后每 100ms 连调
  static const int HV[4] = {5, -5, 1, -1};   // 上 下 右 左
  static uint32_t rep[4] = {0, 0, 0, 0};
  static bool     was[4] = {false, false, false, false};
  bool held[4] = {
    upHeld()    || keyHeld('w') || g_evt.up,
    downHeld()  || keyHeld('s') || g_evt.down,
    rightHeld() || keyHeld('a') || g_evt.right,
    leftHeld()  || keyHeld('d') || g_evt.left,
  };
  for (int i = 0; i < 4; i++) {
    bool h = held[i];
    if (h && !was[i]) {
      bpm += HV[i];
      rep[i] = millis() + 300;
      dirty = true;
    } else if (h && (int32_t)(millis() - rep[i]) >= 0) {
      bpm += HV[i];
      rep[i] = millis() + 100;
      dirty = true;
    }
    was[i] = h;
  }
  if (bpm > 240) bpm = 240;
  if (bpm < 40)  bpm = 40;

  // 打拍
  if (run && (int32_t)(millis() - nextT) >= 0) {
    beat = (beat + 1) & 3;
    M5Cardputer.Speaker.tone(beat == 0 ? 1500 : 1000, 45);
    nextT += 60000 / bpm;
    dirty = true;
  }

  static bool lastRun = false;
  static int  lastBpm = 0;
  if (run != lastRun || bpm != lastBpm) {
    Serial.printf("[metro] run=%d bpm=%d\n", (int)run, bpm);
    lastRun = run; lastBpm = bpm;
  }

  if (dirty) drawUI();
}
