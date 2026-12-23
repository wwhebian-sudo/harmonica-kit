#pragma once
// 四个模式: setup 在进入时调用一次, frame 每帧调用一次
// (由 main.cpp 的 runMode 统一驱动, DEL 键统一返回菜单)

void tunerSetup();  void tunerFrame();   // 调音器 / 压音训练
void earSetup();    void earFrame();     // 练耳游戏
void tabSetup();    void tabFrame();     // 口琴曲谱 (纯翻阅, 不发声)
void metroSetup();  void metroFrame();   // 节拍器
