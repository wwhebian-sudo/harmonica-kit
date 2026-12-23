#include "audio.h"
#include "M5Cardputer.h"
#include <math.h>

namespace {
constexpr int    FRAME_LEN  = 1024;
constexpr int    MIC_RATE   = 16000;
constexpr int    TAU_MAX_LIM = 380;     // 对应最低 ~42 Hz
int16_t frameBuf[FRAME_LEN];
float   dBuf[TAU_MAX_LIM + 1];         // YIN 差分函数 / CMND
float   silenceLevel = 45.0f;   // 默认门限: 底噪约 15, 3 倍余量即可捕捉正常吹奏
}  // namespace

namespace {
// ES8311 当前模式: 0=未知, 1=麦克风, 2=扬声器。避免重复 end/begin。
int  codecMode = 0;
}

void audioMicBegin() {
  if (codecMode == 1 && M5Cardputer.Mic.isRunning()) return;  // 已是麦克风模式
  // Cardputer ADV 的 Mic 与 Speaker 共用 ES8311 编解码器。
  // begin() 会把 ES8311 重配成麦克风模式 (ADC/PGA 使能, DAC 输出关闭)。
  // 只对"确实在运行"的 Speaker 调 end(): 对未启动端口调 end 会报
  // "i2s_driver_uninstall: I2S port has not installed"。
  if (codecMode == 2 && M5Cardputer.Speaker.isRunning())
    M5Cardputer.Speaker.end();
  codecMode = 0;
  auto cfg = M5Cardputer.Mic.config();   // 提高硬件增益, 增强口琴弱信号
  cfg.magnification = 24;                // 默认 16 -> 24
  M5Cardputer.Mic.config(cfg);
  M5Cardputer.Mic.begin();
  codecMode = 1;
}
void audioMicEnd() {
  M5Cardputer.Mic.end();
  if (codecMode == 1) codecMode = 0;
}

// 回放前调用: 释放麦克风, 把 ES8311 重新配置成扬声器模式 (DAC 输出使能)。
// 否则 Mic.begin() 后 ES8311 停在麦克风模式, playRaw 有任务但 DAC 无输出 = 没声音。
void audioForSpeaker() {
  // 严格幂等: 只有真的从麦克风模式切过来时才动硬件。
  // 旧版无条件调用 Speaker.end(), 在 Speaker 从未 begin 过时会报
  // "i2s_driver_uninstall: I2S port 1 has not installed" (自检可稳定复现),
  // 反复进出模式会反复踩这个错误路径。
  if (codecMode == 2 && M5Cardputer.Speaker.isRunning()) return;  // 已就绪
  // 同样只对确实在运行的 Mic 调 end(), 避免重复卸载 I2S 驱动。
  if (codecMode == 1 && M5Cardputer.Mic.isRunning())
    M5Cardputer.Mic.end();
  codecMode = 0;
  M5Cardputer.Speaker.setVolume(200);
  M5Cardputer.Speaker.begin();
  codecMode = 2;
}

// Mic.record() 是异步的: 请求入队后由后台 task 填充 buffer。
// 必须等填充完成再读, 否则读到的是旧数据/全零 (这正是"麦克风听不到"的根因)。
int16_t* audioFrame(size_t* len) {
  // 哨兵: 开头 4 个采样填入极不可能出现的值
  const int16_t SENTINEL = 32000;
  frameBuf[0] = frameBuf[1] = frameBuf[2] = frameBuf[3] = SENTINEL;

  if (!M5Cardputer.Mic.record(frameBuf, FRAME_LEN, MIC_RATE)) {
    // 入队失败 (端口忙/速率不符): 短暂等待重试一次
    delay(4);
    frameBuf[0] = frameBuf[1] = frameBuf[2] = frameBuf[3] = SENTINEL;
    M5Cardputer.Mic.record(frameBuf, FRAME_LEN, MIC_RATE);
  }

  // 轮询等待填充 (1024 采样 @16k = 64ms, 留余量, 最多 ~90ms)
  uint32_t t0 = micros();
  while (frameBuf[0] == SENTINEL && frameBuf[1] == SENTINEL &&
         (micros() - t0) < 90000) {
    delay(1);
  }
  if (frameBuf[0] == SENTINEL && frameBuf[1] == SENTINEL) {
    // 超时: 麦克风根本没供数 (codec 模式不对 / I2S 被抢占)。
    // 必须清成静音帧, 否则 4 个 32000 哨兵会被当成真实采样送进 YIN,
    // 既浪费算力又可能让电平条/音名出现荒谬值。
    for (int i = 0; i < FRAME_LEN; i++) frameBuf[i] = 0;
  }
  if (len) *len = FRAME_LEN;
  return frameBuf;
}

float audioSilenceLevel()          { return silenceLevel; }
void  audioSetSilenceLevel(float v) {
  // 门限必须有上下限: 长按方向键连续累加曾把它推到 120+ 且无封顶,
  // 虽不致死机但会让调音器彻底"听不见"; 上限同时防止 float 无意义增长。
  if (v < 20.0f)  v = 20.0f;
  if (v > 600.0f) v = 600.0f;
  silenceLevel = v;
}

void playTone(float freq, uint32_t ms) {
  M5Cardputer.Speaker.tone((uint32_t)(freq + 0.5f), (int)ms);
}

// ------------------------------------------------------------
// YIN 音高检测 (de Cheveigne & Kawahara 2002 简化版)
// 1) 差分函数 d(tau)  2) 累积均值归一化 CMND  3) 首个深谷 + 抛物线插值
// ------------------------------------------------------------
float detectPitch(const int16_t* x, int n, int sr,
                  float minFreq, float maxFreq) {
  // --- 静音门限 (去直流后求 RMS) ---
  double mean = 0;
  for (int i = 0; i < n; i++) mean += x[i];
  mean /= n;
  double sum = 0;
  for (int i = 0; i < n; i++) {
    float v = (float)x[i] - (float)mean;
    sum += v * v;
  }
  float rms = sqrtf((float)(sum / n));
  if (rms < silenceLevel) return 0.0f;

  int tauMin = (int)(sr / maxFreq);
  if (tauMin < 2) tauMin = 2;
  int tauMax = (int)(sr / minFreq);
  if (tauMax > TAU_MAX_LIM) tauMax = TAU_MAX_LIM;
  if (tauMax >= n) tauMax = n - 1;
  int W = n - tauMax;              // 保证 x[j+tau] 不越界

  // --- 1) 差分函数 ---
  dBuf[0] = 0.0f;
  for (int tau = 1; tau <= tauMax; tau++) {
    float d = 0.0f;
    for (int j = 0; j < W; j++) {
      float diff = (float)x[j] - (float)x[j + tau];
      d += diff * diff;
    }
    dBuf[tau] = d;
  }

  // --- 2) CMND ---
  float run = 0.0f;
  for (int tau = 1; tau <= tauMax; tau++) {
    run += dBuf[tau];
    dBuf[tau] = (run > 0.0f) ? dBuf[tau] * tau / run : 1.0f;
  }

  // --- 3) 找基音周期 ---
  int   tauEst  = -1;
  float bestVal = 1.0f;
  // 首个深谷 (阈值 0.18)
  for (int tau = tauMin; tau <= tauMax; tau++) {
    if (dBuf[tau] < 0.18f) {
      tauEst = tau;
      while (tau + 1 <= tauMax && dBuf[tau + 1] < dBuf[tau]) tau++;
      tauEst = tau;
      break;
    }
  }
  // 兜底: 全局最小值 (置信度太差则判为无声)
  if (tauEst < 0) {
    for (int tau = tauMin; tau <= tauMax; tau++)
      if (dBuf[tau] < bestVal) { bestVal = dBuf[tau]; tauEst = tau; }
    if (tauEst < 0 || bestVal > 0.45f) return 0.0f;
  }

  // --- 抛物线插值提高精度 ---
  float tauF = (float)tauEst;
  if (tauEst > tauMin && tauEst < tauMax) {
    float a = dBuf[tauEst - 1], b = dBuf[tauEst], c = dBuf[tauEst + 1];
    float denom = a + c - 2.0f * b;
    if (denom != 0.0f) {
      float off = 0.5f * (a - c) / denom;
      if (fabsf(off) < 1.0f) tauF += off;
    }
  }
  return sr / tauF;
}
