#pragma once
// ============================================================
//  C 调十孔口琴 (Richter 布局) 完整音位表: 吹 / 吸 / 压音
//  数据核对自标准音位图 (harptabs / playsoloist 等)
//
//  吹音: C4 E4 G4 C5 E5 G5 C6 E6 G6 C7
//  吸音: D4 G4 B4 D5 F5 A5 B5 D6 F6 A6
//  吸压音 (孔 1-6): 每个撇号 = 压低半音, 如 3D''' = Ab4
//  吹压音 (孔 8-10): 如 10' = B6
//  (压音极限: 吸压音只能压到该孔吹音之上, 数据按标准压音表收录)
// ============================================================
#include <stdint.h>
#include <stdio.h>
#include <math.h>

struct HarpNote {
  uint8_t midi;   // MIDI 音高 (C4 = 60)
  int8_t  hole;   // 孔位 1..10
  bool    draw;   // true = 吸 (draw), false = 吹 (blow)
  int8_t  bend;   // 0 = 自然音, 1..3 = 压音级数 (撇号个数)
};

static const HarpNote HARP_NOTES[] = {
  {60,  1, false, 0},  // 1B    C4
  {61,  1, true,  1},  // 1D'   C#4
  {62,  1, true,  0},  // 1D    D4
  {64,  2, false, 0},  // 2B    E4
  {65,  2, true,  2},  // 2D''  F4
  {66,  2, true,  1},  // 2D'   F#4
  {67,  2, true,  0},  // 2D    G4
  {67,  3, false, 0},  // 3B    G4  (与 2D 同音, Richter 布局; 曲谱里大量用到, 缺它 3B 会静音)
  {69,  3, true,  2},  // 3D''  A4
  {70,  3, true,  1},  // 3D'   A#4
  {71,  3, true,  0},  // 3D    B4
  {72,  4, false, 0},  // 4B    C5
  {73,  4, true,  1},  // 4D'   C#5
  {74,  4, true,  0},  // 4D    D5
  {76,  5, false, 0},  // 5B    E5
  {77,  5, true,  0},  // 5D    F5
  {79,  6, false, 0},  // 6B    G5
  {80,  6, true,  1},  // 6D'   G#5
  {81,  6, true,  0},  // 6D    A5
  {83,  7, true,  0},  // 7D    B5
  {84,  7, false, 0},  // 7B    C6
  {85,  8, true,  2},  // 8D''  C6
  {86,  8, true,  0},  // 8D    D6
  {87,  8, false, 1},  // 8B'   D#6  (吹压)
  {88,  8, false, 0},  // 8B    E6
  {89,  9, true,  0},  // 9D    F6
  {90,  9, false, 1},  // 9B'   F#6  (吹压)
  {91,  9, false, 0},  // 9B    G6
  {93, 10, true,  0},  // 10D   A6
  {94, 10, false, 2},  // 10B'' Bb6  (吹压)
  {95, 10, false, 1},  // 10B'  B6   (吹压)
  {96, 10, false, 0},  // 10B   C7
};
static const int HARP_NOTE_COUNT = sizeof(HARP_NOTES) / sizeof(HARP_NOTES[0]);

inline float midiToFreq(uint8_t m) {
  return 440.0f * powf(2.0f, (m - 69) / 12.0f);
}

// 返回如 "C5" / "A#4"  (注意: 返回静态缓冲, 同一表达式内不要调用两次)
inline const char* midiName(uint8_t m) {
  static const char* NAMES[12] = {"C","C#","D","D#","E","F",
                                  "F#","G","G#","A","A#","B"};
  static char buf[8];
  snprintf(buf, sizeof(buf), "%s%d", NAMES[m % 12], m / 12 - 1);
  return buf;
}

// 返回如 "4B" / "3D'" / "10B''"  (同一表达式内不要调用两次)
inline const char* harpLabel(const HarpNote& n) {
  static char buf[10];
  snprintf(buf, sizeof(buf), "%d%c", n.hole, n.draw ? 'D' : 'B');
  for (int i = 0; i < n.bend; i++) strcat(buf, "'");
  return buf;
}

// 频率 -> 最近音位 (含压音), 线性扫描, 表很小无需二分
inline const HarpNote* nearestHarpNote(float freq) {
  const HarpNote* best = &HARP_NOTES[0];
  float bestd = 1e9f;
  for (int i = 0; i < HARP_NOTE_COUNT; i++) {
    float d = fabsf(freq - midiToFreq(HARP_NOTES[i].midi));
    if (d < bestd) { bestd = d; best = &HARP_NOTES[i]; }
  }
  return best;
}

inline const HarpNote* harpNoteByMidi(uint8_t midi) {
  for (int i = 0; i < HARP_NOTE_COUNT; i++)
    if (HARP_NOTES[i].midi == midi) return &HARP_NOTES[i];
  return nullptr;
}

// 取音位标签, 找不到音位时给 "?" 而不是解引用空指针
inline const char* harpLabelByMidi(uint8_t midi) {
  const HarpNote* n = harpNoteByMidi(midi);
  return n ? harpLabel(*n) : "?";
}
