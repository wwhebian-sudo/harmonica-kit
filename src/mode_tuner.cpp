// ============================================================
//  模式 1: 调音器 / 压音训练
//  音名大字 + 音分读数 + 口琴音位(含压音) + 音分刻度盘 + 输入电平
//  方向键 上/下 调静音门限, DEL 返回 (a/z 保留兼容)
// ============================================================
#include "common.h"
#include "modes.h"
#include "harp_map.h"
#include "audio.h"
#include <math.h>

void tunerSetup() {
  audioMicBegin();
  drawAppHeader("调音器 / 压音", th::AMBER, 1);
  drawAppFooter("上下 灵敏度   DEL 返回");
  uiFlush();
}

void tunerFrame() {
  auto& d = ui();

  for (char c : g_evt.chars) {
    if (c == 'a') audioSetSilenceLevel(audioSilenceLevel() - 25);
    if (c == 'z') audioSetSilenceLevel(audioSilenceLevel() + 25);
  }
  // 方向键: 上 = 更灵敏(门限-), 下 = 更迟钝(门限+)
  if (g_evt.up)   audioSetSilenceLevel(audioSilenceLevel() - 25);
  if (g_evt.down) audioSetSilenceLevel(audioSilenceLevel() + 25);
  if (audioSilenceLevel() < 20) audioSetSilenceLevel(20);

  size_t len = 0;
  int16_t* f = audioFrame(&len);

  // 输入电平 (去直流 RMS)
  double mean = 0;
  for (size_t i = 0; i < len; i++) mean += f[i];
  mean /= len;
  double s = 0;
  for (size_t i = 0; i < len; i++) {
    float v = (float)f[i] - (float)mean;
    s += v * v;
  }
  float rms = sqrtf((float)(s / len));
  float p = detectPitch(f, (int)len, 16000);

  static uint32_t tc = 0;
  if ((++tc % 20) == 1)
    Serial.printf("[tuner] pitch=%.1f rms=%.0f gate=%.0f\n",
                  (double)p, (double)rms, (double)audioSilenceLevel());

  static float smoothCents = 0;

  clearScreen(th::BG);
  drawAppHeader("调音器 / 压音", th::AMBER, 1);
  drawAppFooter("上下 灵敏度   DEL 返回");

  if (p <= 0) {
    smoothCents = 0;
    // 静音态: 大面板 + 提示
    panel(10, 30, d.width() - 20, 62, th::PANEL, th::LINE, 5);
    txtC("--", d.width() / 2, 38, 3, th::FAINT, th::PANEL);
    txtC("吹一个音", d.width() / 2, 72, 2, th::SUB, th::PANEL);
  } else {
    int midi   = (int)lroundf(69.0f + 12.0f * log2f(p / 440.0f));
    float ref  = midiToFreq((uint8_t)midi);
    float cents = 1200.0f * log2f(p / ref);
    smoothCents = 0.6f * smoothCents + 0.4f * cents;
    const HarpNote* hn = nearestHarpNote(p);
    bool inTune = fabsf(smoothCents) < 10.0f;

    // 左侧: 音名大字
    panel(10, 30, 132, 58, th::PANEL, th::LINE, 5);
    bigTxt(midiName((uint8_t)midi), 20, 34, FNT_HUGE, th::TEXT, th::PANEL);
    // 口琴音位标签
    char b2[24];
    snprintf(b2, sizeof(b2), "%s = %s", harpLabel(*hn), midiName(hn->midi));
    txt(b2, 20, 66, 2, th::AMBER, th::PANEL);
    if (hn->bend > 0) txt("压音", 116, 66, 2, th::RED, th::PANEL);

    // 右侧: 音分读数
    panel(148, 30, d.width() - 158, 58, th::PANEL, th::LINE, 5);
    char b3[16];
    snprintf(b3, sizeof(b3), "%+.0f", (double)smoothCents);
    int cx = 148 + (d.width() - 158) / 2;
    txtC(b3, cx, 40, 3, inTune ? th::GREEN : th::GOLD, th::PANEL);
    txtC("音分", cx, 68, 1, th::SUB, th::PANEL);

    // 音分刻度盘 (中心准星 + 绿色准区)
    int barY = 96;
    d.drawFastHLine(14, barY, d.width() - 28, th::LINE);
    // 绿色准区 (±10 音分)
    int zoneW = 16;
    d.fillRect(d.width() / 2 - zoneW, barY - 3, zoneW * 2, 7, th::PANEL_HI);
    d.drawFastVLine(d.width() / 2, barY - 5, 11, th::SUB);   // 中心
    // 指针
    int x = d.width() / 2 + (int)(smoothCents * 1.7f);
    if (x < 14) x = 14;
    if (x > d.width() - 14) x = d.width() - 14;
    d.fillRect(x - 2, barY - 5, 4, 11, inTune ? th::GREEN : th::AMBER);
    // 刻度标记
    for (int k = -2; k <= 2; k++)
      d.drawFastVLine(d.width() / 2 + k * 34, barY - 2, 5, th::FAINT);
  }

  // 底部电平条 (满量程 = 门限×3)
  float full = audioSilenceLevel() * 3.0f;
  int lw = (int)(rms * (d.width() - 4) / full);
  if (lw > d.width() - 4) lw = d.width() - 4;
  int gw = (int)(audioSilenceLevel() * (d.width() - 4) / full);
  d.fillRect(2, d.height() - 18, lw, 3, th::GREEN);          // 电平
  d.fillRect(gw, d.height() - 19, 2, 5, th::RED);           // 门限刻度

  uiFlush();
}
