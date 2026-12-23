#pragma once
// ============================================================
//  音频引擎: 麦克风采样 + YIN 音高检测 + 扬声器发声
//  采样率固定 16 kHz, 每帧 1024 样本 (~64 ms)
// ============================================================
#include <stdint.h>
#include <stddef.h>

void audioMicBegin();
void audioMicEnd();
void audioForSpeaker();   // 回放前把 ES8311 从麦克风模式切回扬声器模式

// 阻塞式抓取下一帧; 返回帧缓冲指针 (1024 样本, 16 kHz 单声道)
int16_t* audioFrame(size_t* len = nullptr);

float audioSilenceLevel();            // 静音门限 (RMS), 低于它视为无声
void  audioSetSilenceLevel(float v);

// YIN 音高检测: 返回基频 Hz; 无声或置信度不足返回 0
float detectPitch(const int16_t* x, int n, int sr,
                  float minFreq = 65.0f, float maxFreq = 1200.0f);

// 扬声器发声 (异步, 不阻塞)
void playTone(float freq, uint32_t ms);
