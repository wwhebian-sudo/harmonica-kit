// ============================================================
//  模式 2: 练耳游戏
//  随机出题 (中音八度 8 个自然音), 吹对音位即得分
//  连续 2 帧命中目标 (±45 音分) 判对
// ============================================================
#include "common.h"
#include "modes.h"
#include "harp_map.h"
#include "audio.h"
#include <math.h>

namespace {
const uint8_t POOL[] = {72, 74, 76, 77, 79, 81, 83, 84};
const int     POOL_N = 8;

enum Phase { Q_SHOW, FEEDBACK };
Phase    ph      = Q_SHOW;
int      score   = 0;
int      asked   = 0;
uint8_t  qMidi   = 72;
int      stable  = 0;
uint32_t fbT0    = 0;
}  // namespace

static void drawAll() {
  auto& d = ui();
  clearScreen(th::BG);
  drawAppHeader("练耳游戏", th::GREEN, 2);

  // 分数徽章 (标题栏右侧电池下方独立显示, 放在标题栏内)
  char sc[16];
  snprintf(sc, sizeof(sc), "%d/%d", score, asked);
  d.fillRoundRect(d.width() - 78, 4, 34, 14, 3, th::PANEL_HI);
  txtC(sc, d.width() - 61, 5, 1, th::GOLD, th::PANEL_HI);

  drawAppFooter("OK 下一题   DEL 返回");

  char b[32];
  if (ph == Q_SHOW) {
    // 题目大卡片
    panel(10, 30, d.width() - 20, 56, th::PANEL, th::GREEN, 5);
    txtC("请吹奏这个音位", d.width() / 2, 34, 1, th::SUB, th::PANEL);
    snprintf(b, sizeof(b), "%s", harpLabelByMidi(qMidi));
    txtC(b, d.width() / 2, 48, 3, th::TEXT, th::PANEL);
    snprintf(b, sizeof(b), "(%s)", midiName(qMidi));
    txtC(b, d.width() / 2, 72, 1, th::GREEN, th::PANEL);

    // 聆听指示
    txtC("● 正在聆听...", d.width() / 2, 92, 2, th::SUB, th::BG);
  } else {
    // 答对反馈卡片
    panel(10, 30, d.width() - 20, 56, th::PANEL, th::GREEN, 5);
    txtC("答对了!", d.width() / 2, 42, 3, th::GREEN, th::PANEL);
    txtC("音准不错 :)", d.width() / 2, 68, 2, th::GOLD, th::PANEL);
  }
  uiFlush();
}

static void nextQuestion() {
  qMidi  = POOL[random(POOL_N)];
  stable = 0;
  ph     = Q_SHOW;
  asked++;
  drawAll();
}

static void onCorrect() {
  score++;
  ph     = FEEDBACK;
  fbT0   = millis();
  drawAll();
  // 不再播提示音: 练耳全程处于麦克风模式 (ES8311 只开 ADC)。
  // 此时调用 Speaker.tone() 会去拉起未初始化的 DAC 通道、与 Mic 争用 I2S,
  // 实测会把下一帧麦克风数据污染成 rms 7663 (正常底噪 ~12), 是间歇性
  // 卡死/杂音的高危路径。改为纯视觉反馈, 由 FEEDBACK 超时自动进入下一题。
}

void earSetup() {
  audioMicBegin();
  score = 0;
  asked = 0;
  qMidi = POOL[random(POOL_N)];
  asked = 1;
  stable = 0;
  ph = Q_SHOW;
  Serial.printf("[ear] question=%d\n", (int)qMidi);
  drawAll();
}

void earFrame() {
  // OK 键 / 右键 / 空格 都可跳下一题
  if (g_evt.enter || g_evt.right) { nextQuestion(); return; }
  for (char c : g_evt.chars)
    if (c == ' ') { nextQuestion(); return; }

  if (ph == FEEDBACK) {
    if (millis() - fbT0 > 1300) nextQuestion();
    return;
  }

  static uint32_t fc = 0;
  size_t len = 0;
  int16_t* f = audioFrame(&len);
  if (!f) return;
  float p = detectPitch(f, (int)len, 16000, 200.0f, 1200.0f);
  if ((++fc % 100) == 1) Serial.printf("[ear] frame %u pitch=%.1f\n", (unsigned)fc, (double)p);

  if (p > 0) {
    int midi     = (int)lroundf(69.0f + 12.0f * log2f(p / 440.0f));
    float ref    = midiToFreq((uint8_t)midi);
    float cents  = 1200.0f * log2f(p / ref);
    const HarpNote* hn = nearestHarpNote(p);

    // 实时"听到"反馈行
    char b[40];
    snprintf(b, sizeof(b), "听到: %s %s",
             harpLabel(*hn), midiName((uint8_t)midi));
    ui().fillRect(0, 60, ui().width(), 14, th::PANEL);
    txtC(b, ui().width() / 2, 60, 1, th::CYAN, th::PANEL);
    uiFlush();

    if ((uint8_t)midi == qMidi && fabsf(cents) < 45.0f) {
      if (++stable >= 2) onCorrect();
    } else {
      stable = 0;
    }
  }
}
