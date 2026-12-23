// ============================================================
//  HARMONICA KIT for M5Stack Cardputer / Cardputer ADV
//  口琴百宝箱: 调音器 / 练耳游戏 / 口琴谱 / 节拍器
//
//  菜单: 右下方向键 上/下 选择, OK(回车) 进入; 各模式内 DEL 返回
//        方向键物理映射: ';'上 ','左 '.'下 '/'右 (Shift 版 ':' '<' '>' '?')
//  调试: 串口可注入按键 ( '~'=DEL, 回车=Enter, '<x'/'>x'=按住/松开 x )
//        注入 ';' ',' '.' '/' 即等价方向键; 'T' 跑四模式自检
// ============================================================
#include "common.h"
#include "modes.h"
#include "audio.h"
#include "harp_map.h"
#include <math.h>
#include <esp_system.h>

// ---------------- 双缓冲画布 ----------------
M5Canvas g_cv;            // 默认不绑父设备, 推屏时显式指定
bool     g_cvOk = false;
uint32_t g_flushUs = 0;   // 推屏累计耗时
uint32_t g_flushN  = 0;
static esp_reset_reason_t g_resetReason = ESP_RST_UNKNOWN;  // 开机时记录, 菜单上显示

void uiBegin() {
  g_cv.setPsram(false);           // 本机无 PSRAM, 用内部 RAM
  g_cv.setColorDepth(16);
  g_cvOk = (g_cv.createSprite(M5Cardputer.Display.width(),
                              M5Cardputer.Display.height()) != nullptr);
  Serial.printf("[ui] canvas %s, %u x %u, %u KB\n",
                g_cvOk ? "ok" : "FAILED",
                (unsigned)M5Cardputer.Display.width(),
                (unsigned)M5Cardputer.Display.height(),
                (unsigned)(g_cv.bufferLength() / 1024));
  if (g_cvOk) g_cv.fillScreen(TFT_BLACK);
}

void uiFlush() {
  if (!g_cvOk) return;
  uint32_t a = micros();
  g_cv.pushSprite(&M5Cardputer.Display, 0, 0);
  g_flushUs += micros() - a;
  g_flushN++;
}

// ---------------- 键盘 ----------------
KeyEvt g_evt;
static bool s_hold[128];          // 串口注入的"按住"状态
uint16_t g_hintAccent = th::AMBER;  // 当前提示条强调色

static void serialHold(char c, bool on) {
  if ((uint8_t)c < 128) s_hold[(uint8_t)c] = on;
}

KeyEvt pollKeys() {
  KeyEvt e;
  // 兜底: 抓图 (G) 会临时把 TxTimeout 调大, 若中途被打断/串口断开就会残留,
  // 之后每次 Serial.print 都可能阻塞数秒 -> 整机"假死"。每帧强制恢复非阻塞。
  Serial.setTxTimeoutMs(0);
  M5Cardputer.update();
  auto& kb = M5Cardputer.Keyboard;
  if (kb.isChange() && kb.isPressed()) {
    Keyboard_Class::KeysState st = kb.keysState();
    for (auto c : st.word) {
      if (c != ' ' && c != '\0') e.chars.push_back((char)c);
    }
    if (st.space) e.chars.push_back(' ');   // 空格单独上报
    e.del   = st.del;
    e.enter = st.enter;
  }

  // 串口注入: 让我能在没有手按键盘的情况下驱动 UI
  static int s_holdCmd = 0;          // 1 = 接下来那个字符按下, 2 = 松开
  static uint32_t s_holdCmdT = 0;
  // 半条 '<x' / '>x' 命令若 200ms 内没等到后续字符就丢弃,
  // 否则 s_holdCmd 会永久卡住并吞掉之后所有注入按键 (表现为"按键全失灵")。
  if (s_holdCmd && (uint32_t)(millis() - s_holdCmdT) > 200) s_holdCmd = 0;
  while (Serial.available() > 0 || s_holdCmd) {
    if (s_holdCmd) {                 // 上一帧只收到了 '<' / '>', 这帧补字符
      int n = Serial.read();
      if (n < 0) break;
      serialHold((char)n, s_holdCmd == 1);
      s_holdCmd = 0;
      continue;
    }
    int ci = Serial.read();
    if (ci < 0) break;
    char c = (char)ci;
    if (c == '\r')        e.enter = true;
    else if (c == '\n')   { /* 忽略换行, 避免 Enter 触发两次 */ }
    else if (c == '~')    e.del = true;
    else if (c == '<')  { s_holdCmd = 1; s_holdCmdT = millis(); }
    else if (c == '>')  { s_holdCmd = 2; s_holdCmdT = millis(); }
    else                  e.chars.push_back(c);
  }

  // 方向键归一化: ADV 右下橙标 ';'上 ','左 '.'下 '/'右 (Shift 版 ':' '<' '>' '?')
  // 物理键盘与串口注入统一转成计数, 并从普通字符流剔除, 避免各模式误当功能键
  std::vector<char> plain;
  for (char c : e.chars) {
    switch (c) {
      case ';': case ':': if (e.up    < 255) e.up++;    break;
      case '.': case '>': if (e.down  < 255) e.down++;  break;
      case ',': case '<': if (e.left  < 255) e.left++;  break;
      case '/': case '?': if (e.right < 255) e.right++; break;
      default: plain.push_back(c); break;
    }
  }
  e.chars.swap(plain);
  return e;
}

bool keyHeld(char c) {
  if ((uint8_t)c < 128 && s_hold[(uint8_t)c]) return true;
  return M5Cardputer.Keyboard.isKeyPressed(c);
}

// ---------------- 通用 UI 组件 ----------------
void drawBattery(int x, int y, uint16_t color) {
  auto& d = ui();
  int lvl = M5Cardputer.Power.getBatteryLevel();
  // 外壳
  d.drawRoundRect(x, y, 30, 13, 2, color);
  d.fillRect(x + 30, y + 4, 2, 5, color);          // 正极
  d.fillRect(x + 2, y + 11, 2, 2, color);          // 小脚
  if (lvl < 0) {                                    // 未知电量: 画问号
    txt("?", x + 10, y + 1, 1, color, th::BG);
    return;
  }
  int w = (lvl * 24) / 100;
  uint16_t c = (lvl <= 20) ? th::RED : (lvl <= 50 ? th::AMBER : th::GREEN);
  if (w > 0) d.fillRect(x + 3, y + 3, w, 7, c);
}

void drawAppHeader(const char* title, uint16_t accent, int idx) {
  auto& d = ui();
  g_hintAccent = accent;
  d.fillRect(0, 0, d.width(), 22, th::PANEL);
  d.fillRect(0, 21, d.width(), 1, accent);          // 底部强调线
  d.fillRect(0, 0, 3, 21, accent);                  // 左侧强调条
  // 序号徽章
  d.fillRoundRect(9, 4, 14, 14, 3, accent);
  char b[4]; snprintf(b, sizeof(b), "%d", idx);
  txtC(b, 16, 5, 1, th::BG, accent);
  // 标题
  txt(title, 30, 5, 2, th::TEXT, th::PANEL);
  // 电池
  drawBattery(d.width() - 40, 5);
}

// 底部操作提示条: 深色底 + 强调色顶线 + 四向键图标 + 大号白字, 解决小字看不清
void drawAppFooter(const char* hint) {
  auto& d = ui();
  const int H = 14;
  int y0 = d.height() - H;
  d.fillRect(0, y0, d.width(), H, th::HINT_BG);
  d.fillRect(0, y0, d.width(), 1, g_hintAccent);      // 顶部强调线

  // 左侧四向方向键图标 (纯图形, 不依赖字体符号)
  int cx = 11, cy = y0 + H / 2;
  d.fillTriangle(cx, cy - 5, cx - 3, cy - 1, cx + 3, cy - 1, g_hintAccent);
  d.fillTriangle(cx, cy + 5, cx - 3, cy + 1, cx + 3, cy + 1, g_hintAccent);
  d.fillTriangle(cx - 5, cy, cx - 1, cy - 3, cx - 1, cy + 3, g_hintAccent);
  d.fillTriangle(cx + 5, cy, cx + 1, cy - 3, cx + 1, cy + 3, g_hintAccent);

  // 优先 12px 大字; 极长文案自动降 10px, 但始终是白字深底
  uint8_t sz = 2;
  if (textW(hint, 2) > d.width() - 26) sz = 1;
  int fh = (sz == 2) ? 12 : 10;
  txt(hint, 22, y0 + (H - fh) / 2, sz, th::TEXT, th::HINT_BG);
}

// ---------------- 模式表 ----------------
typedef void (*ModeFn)();

struct ModeDef {
  const char* name;
  uint16_t    color;
  ModeFn      setup;
  ModeFn      frame;
};

static const ModeDef MODES[] = {
  {"调音器 / 压音", TFT_ORANGE,      tunerSetup,  tunerFrame},
  {"练耳游戏",     TFT_GREENYELLOW, earSetup,    earFrame},
  {"口琴曲谱",     TFT_CYAN,        tabSetup,    tabFrame},
  {"节拍器",       TFT_SKYBLUE,     metroSetup,  metroFrame},
};
static const int MODE_COUNT = sizeof(MODES) / sizeof(MODES[0]);

static int  sel       = 0;
static bool menuDirty = true;

static void dumpScreen();   // 前置声明: 模式内也能用 V 转储画面调试
static void grabFrame();    // 前置声明: G 把 RGB565 帧缓冲经串口回传 (电脑端重建 PNG)

static const char* resetReasonStr(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:  return "power-on";
    case ESP_RST_EXT:      return "external pin";
    case ESP_RST_SW:       return "software";
    case ESP_RST_PANIC:    return "PANIC (crash!)";
    case ESP_RST_INT_WDT:  return "INT watchdog";
    case ESP_RST_TASK_WDT: return "TASK watchdog";
    case ESP_RST_WDT:      return "other watchdog";
    case ESP_RST_DEEPSLEEP:return "deep sleep wake";
    case ESP_RST_BROWNOUT: return "BROWNOUT (power!)";
    default:               return "unknown";
  }
}

// 异常复位时给菜单用的短标签 (正常上电返回 nullptr, 不占界面)
static const char* resetShortNote(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_PANIC:     return "!上次崩溃 PANIC";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return "!上次看门狗复位";
    case ESP_RST_BROWNOUT:  return "!上次掉电复位";
    case ESP_RST_SW:        return "!上次软件复位";
    default:                return nullptr;   // 正常上电/外部复位: 不显示
  }
}

// 进入一个模式: setup 一次, 之后每帧调用 frame, DEL 返回菜单
static void runMode(int idx) {
  Serial.printf("[mode] enter: %s (heap %u)\n", MODES[idx].name,
                (unsigned)ESP.getFreeHeap());
  MODES[idx].setup();
  Serial.printf("[mode] setup done (heap %u)\n", (unsigned)ESP.getFreeHeap());

  // 防御: 进入后 350ms 静默期, 丢弃"点选数字键松开瞬间"的键扫描抖动。
  // 期间即使读到 DEL 也忽略——那几乎肯定是同一个按键松开的残留, 不是真的退出意图。
  // 长按进入时按键数量稳定, 不受影响; 静默期后单次 DEL 即可正常退出。
  uint32_t enterT = millis();

  while (true) {
    g_evt = pollKeys();
    uint32_t el = millis() - enterT;
    if (g_evt.del) {
      Serial.printf("[mode] del at +%ums\n", (unsigned)el);
      if (el >= 350) {                   // 静默期过后才认 DEL
        // 退出前等麦克风异步帧排空: 若下一模式立刻切 codec (Mic.end /
        // Speaker.begin), 会与尚未完成的 record 争用 I2S, 是切换死机的温床。
        uint32_t wt = millis();
        while (M5Cardputer.Mic.isRecording() && (millis() - wt) < 80) delay(1);
        M5Cardputer.Speaker.stop();
        break;
      }
    }
    for (char c : g_evt.chars) {
      if (c == 'V') dumpScreen();   // 调试: 模式内字符画转储
      if (c == 'G') grabFrame();    // 调试: 模式内抓图 (RGB565 -> PNG)
    }
    uint32_t ft = micros();
    MODES[idx].frame();
    ft = micros() - ft;
    // 慢帧监控: 正常音频帧约 64ms, 超过 250ms 说明有阻塞 (I2S/串口/死锁),
    // 打到串口便于定位"卡住"而不是无声无息地假死。
    if (ft > 250000) Serial.printf("[warn] slow frame %u us in mode %d\n",
                                   (unsigned)ft, idx + 1);
    delay(5);
  }
  Serial.printf("[mode] exit: %s\n", MODES[idx].name);
  menuDirty = true;
}

// ---------------- 自检: 依次跑四个模式, 报帧耗时与内存 ----------------
static void selfTest() {
  Serial.println("[test] ===== start =====");
  for (int i = 0; i < MODE_COUNT; i++) {
    Serial.printf("[test] --- %d %s ---\n", i + 1, MODES[i].name);
    uint32_t t0 = millis();
    MODES[i].setup();
    Serial.printf("[test] setup %u ms heap=%u\n",
                  (unsigned)(millis() - t0), (unsigned)ESP.getFreeHeap());

    uint32_t mx = 0, tot = 0;
    const int N = 30;
    g_flushUs = 0; g_flushN = 0;
    for (int f = 0; f < N; f++) {
      g_evt.chars.clear();
      g_evt.del = false;
      g_evt.enter = false;
      g_evt.up = g_evt.down = g_evt.left = g_evt.right = 0;
      uint32_t a = micros();
      MODES[i].frame();
      uint32_t dt = micros() - a;
      tot += dt;
      if (dt > mx) mx = dt;
    }
    Serial.printf("[test] %d frames ok  avg=%u us  max=%u us  heap=%u\n",
                  N, (unsigned)(tot / N), (unsigned)mx,
                  (unsigned)ESP.getFreeHeap());
    Serial.printf("[test] flush %u x, avg %u us (full screen push)\n",
                  (unsigned)g_flushN,
                  (unsigned)(g_flushN ? g_flushUs / g_flushN : 0));
  }
  M5Cardputer.Speaker.stop();
  Serial.println("[test] ===== done =====");
  menuDirty = true;
}

// ---------------- 音频链路探针: 播 440Hz, 再从麦克风反测 ----------------
static void pitchProbe() {
  Serial.println("[probe] tone 440Hz x 400ms");
  M5Cardputer.Speaker.tone(440, 400);
  delay(430);
  M5Cardputer.Speaker.stop();
  delay(80);
  for (int i = 0; i < 8; i++) {
    size_t len = 0;
    int16_t* f = audioFrame(&len);
    if (!f) { Serial.println("[probe] no frame"); continue; }
    float p = detectPitch(f, (int)len, 16000);
    double s = 0;
    for (size_t k = 0; k < len; k++) s += (double)f[k] * f[k];
    Serial.printf("[probe] frame %d -> %.1f Hz  rms=%.0f (gate %.0f)\n",
                  i + 1, (double)p, sqrt(s / len), (double)audioSilenceLevel());
  }
  Serial.println("[probe] done");
}

// ---------------- DSP 探针: 合成已知音高, 验证 YIN + 音位映射 ----------------
static void dspProbe() {
  static int16_t buf[1024];
  const float freqs[] = {261.63f, 293.66f, 329.63f, 392.00f, 440.00f, 523.25f};
  for (float f0 : freqs) {
    for (int i = 0; i < 1024; i++) {
      float t = i / 16000.0f;
      float v = 9000.0f * sinf(2.0f * PI * f0 * t)
              + 2500.0f * sinf(2.0f * PI * f0 * 2 * t)
              + 1200.0f * sinf(2.0f * PI * f0 * 3 * t);
      buf[i] = (int16_t)v;
    }
    float p   = detectPitch(buf, 1024, 16000);
    int   mid = (int)lroundf(69.0f + 12.0f * log2f(p / 440.0f));
    Serial.printf("[dsp] target %7.2f Hz -> %7.2f Hz  midi %d  %s  %s\n",
                  (double)f0, (double)p, mid,
                  midiName((uint8_t)mid), harpLabelByMidi((uint8_t)mid));
  }
  Serial.println("[dsp] done");
}

// ---------------- 字体点阵转储: 把中文渲染结果打成 ASCII 图, 验证字形 ----------------
static void fontDump() {
  auto& d = ui();
  d.fillScreen(TFT_BLACK);
  d.setFont(FNT_LARGE);
  d.setTextSize(1);
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  d.setCursor(2, 0);
  d.print("口琴");
  uiFlush();
  Serial.println("[fontdump] 口琴 (16号):");
  for (int y = 0; y < 18; y++) {
    char row[41];
    for (int x = 0; x < 40; x++)
      row[x] = (d.readPixel(x, y) != 0) ? '#' : '.';
    row[40] = 0;
    Serial.println(row);
  }
  Serial.println("[fontdump] done");
}

// ---------------- 音频链路诊断: 确认 Mic 是否启动、record 返回值、异步填充时序 ----------------
static void audioDiag() {
  auto& mic = M5Cardputer.Mic;
  auto probe = [](const char* tag) {
    size_t len = 0;
    int16_t* f = audioFrame(&len);
    int mn = 32767, mx = -32768;
    for (size_t i = 0; i < len; i++) {
      if (f[i] < mn) mn = f[i];
      if (f[i] > mx) mx = f[i];
    }
    Serial.printf("[aud] %-14s min=%6d max=%6d f0..3=%d,%d,%d,%d\n",
                  tag, mn, mx, f[0], f[1], f[2], f[3]);
  };
  Serial.printf("[aud] start running=%d recording=%u\n",
                (int)mic.isRunning(), (unsigned)mic.isRecording());
  probe("A-now");
  M5Cardputer.Speaker.stop();
  delay(30);
  probe("B-afterStop");
  mic.end(); delay(10); mic.begin(); delay(200);
  Serial.printf("[aud] after-reboot running=%d\n", (int)mic.isRunning());
  probe("C-afterReboot");
  Serial.println("[aud] done");
}

// ---------------- 屏幕转储: 把画布降采样成字符画读出, 客观看界面 ----------------
static void dumpScreen() {
  auto& d = ui();
  Serial.println("[screen] === begin ===");
  // 每个字符格对应 3x3 像素, 取块内最大亮度, 细笔画也能显现
  for (int cy = 0; cy < 45; cy++) {
    char row[81];
    for (int cx = 0; cx < 80; cx++) {
      int best = 0;
      for (int dy = 0; dy < 3; dy++) {
        for (int dx = 0; dx < 3; dx++) {
          uint16_t c = d.readPixel(cx * 3 + dx, cy * 3 + dy);
          int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
          int lum = (r * 8 + g * 4 + b * 2) / 14;
          if (lum > best) best = lum;
        }
      }
      row[cx] = best > 150 ? '#' : (best > 40 ? '+' : (best > 10 ? '.' : ' '));
    }
    row[80] = 0;
    Serial.println(row);
  }
  Serial.println("[screen] === end ===");
}

// ---------------- 抓图: 把画布 RGB565 帧缓冲按 16bit 数值回传, 电脑端重建 PNG ----------------
static void grabFrame() {
  if (!g_cvOk) { Serial.println("SNAP:ERR:no canvas"); return; }
  Serial.setTxTimeoutMs(5000);   // 抓图期间等待串口发送完成, 防止高速输出丢字节
  const uint16_t* px = (const uint16_t*)g_cv.getBuffer();
  const int W = g_cv.width(), H = g_cv.height();
  Serial.printf("SNAP:%dx%d\n", W, H);
  // 每行 80 像素 * 4 hex = 320 字符, 降低 println 次数
  char line[80 * 4 + 2];
  int col = 0;
  line[0] = 0;
  for (int i = 0; i < W * H; i++) {
    char t[5];
    snprintf(t, sizeof(t), "%04X", px[i]);
    strcat(line, t);
    if (++col == 80) { Serial.println(line); line[0] = 0; col = 0; }
  }
  if (col) Serial.println(line);
  Serial.println("SNAPEND");
  Serial.setTxTimeoutMs(0);      // 恢复: 没人读串口时不阻塞主循环
}

// ---------------- 菜单 ----------------
static const uint16_t MODE_ACCENT[] = {
  th::AMBER, th::GREEN, th::CYAN, th::BLUE
};

static void drawMenu() {
  auto& d = ui();
  clearScreen(th::BG);

  // 顶部装饰带
  d.fillRect(0, 0, d.width(), 3, th::AMBER);
  // 标题
  bigTxt("口琴百宝箱", 10, 8, FNT_LARGE, th::TEXT, th::BG);
  // 若上次是异常复位 (崩溃/看门狗/掉电), 在副标题位用红字标出来,
  // 这样再出现死机、重启后无需连串口也能一眼看到根因。
  const char* note = resetShortNote(g_resetReason);
  txt(note ? note : "HARMONICA KIT", 11, 27, 1,
      note ? th::RED : th::SUB, th::BG);
  drawBattery(d.width() - 42, 9);
  d.drawFastHLine(10, 41, d.width() - 20, th::LINE);

  // 模式卡片 (4 项)
  const int CARD_H = 17;
  const int CARD_Y0 = 46;
  for (int i = 0; i < MODE_COUNT; i++) {
    int y = CARD_Y0 + i * (CARD_H + 2);
    bool on = (i == sel);
    uint16_t accent = MODE_ACCENT[i % 4];
    // 卡片底
    d.fillRoundRect(8, y, d.width() - 16, CARD_H, 3,
                    on ? th::PANEL_HI : th::PANEL);
    if (on) d.drawRoundRect(8, y, d.width() - 16, CARD_H, 3, accent);
    // 序号徽章
    d.fillRoundRect(12, y + 3, 11, 11, 2, on ? accent : th::LINE);
    char b[4]; snprintf(b, sizeof(b), "%d", i + 1);
    txtC(b, 17, y + 3, 1, on ? th::BG : th::SUB, on ? accent : th::LINE);
    // 模式名
    txt(MODES[i].name, 30, y + 3, 2,
        on ? th::TEXT : th::SUB, on ? th::PANEL_HI : th::PANEL);
    // 选中右侧箭头
    if (on) txt(">", d.width() - 24, y + 3, 2, accent, th::PANEL_HI);
  }

  // 底部操作提示 (与模式内统一风格: 深底 + 强调线 + 方向键图标 + 白字)
  g_hintAccent = MODE_ACCENT[sel % 4];
  drawAppFooter("方向键 选择   OK 进入");
  uiFlush();
}

// ---------------- 主流程 ----------------
void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);               // 没人读串口时不要阻塞主循环
  delay(100);
  esp_reset_reason_t rr = esp_reset_reason();
  g_resetReason = rr;

  auto cfg = M5.config();                 // 板型由 M5GFX 运行时自动识别
  M5Cardputer.begin(cfg, true);          // true = 启用键盘
  // 注意: Cardputer ADV 的面板在此 M5GFX 版本里 rot0/rot2 才是横向 240x135
  M5Cardputer.Display.setRotation(0);
  M5Cardputer.Speaker.setVolume(200);
  randomSeed(esp_random());
  uiBegin();
  audioMicBegin();
  menuDirty = true;

  Serial.println();
  Serial.println("=== HARMONICA KIT ===");
  Serial.printf("reset : %d %s\n", (int)rr, resetReasonStr(rr));
  Serial.printf("board : %d (%s)\n", (int)M5.getBoard(),
                M5.getBoard() == 24 ? "Cardputer ADV" :
                M5.getBoard() == 14 ? "Cardputer" : "other");
  Serial.printf("chip  : %s\n", ESP.getChipModel());
  Serial.printf("flash : %u KB\n", (unsigned)(ESP.getFlashChipSize() / 1024));
  Serial.printf("psram : %s\n", psramFound() ? "yes" : "no");
  Serial.printf("heap  : %u KB free\n", (unsigned)(ESP.getFreeHeap() / 1024));
  Serial.printf("disp  : %dx%d\n", M5Cardputer.Display.width(), M5Cardputer.Display.height());
  Serial.println("menu ready");
}

void loop() {
  KeyEvt e = pollKeys();

  for (char c : e.chars) {
    Serial.printf("[key] %c\n", c);          // 串口回显, 方便无屏幕调试
    if (c == 'T') { selfTest(); return; }
    if (c == 'P') { pitchProbe(); return; }
    if (c == 'Q') { dspProbe(); return; }
    if (c == 'Z') { fontDump(); return; }
    if (c == 'V') { dumpScreen(); return; }
    if (c == 'G') { grabFrame(); return; }
    if (c == 'A') { audioDiag(); return; }
    if (c >= '1' && c <= '4') { runMode(c - '1'); return; }  // 数字键直选保留
    if (c == 'w') { sel = (sel + MODE_COUNT - 1) % MODE_COUNT; menuDirty = true; }
    if (c == 's') { sel = (sel + 1) % MODE_COUNT; menuDirty = true; }
  }
  // 右下方向键: 上/左 = 上一项, 下/右 = 下一项 (按计数连移, 不丢步)
  int mv = (int)e.down + (int)e.right - (int)e.up - (int)e.left;
  if (mv) {
    sel = ((sel + mv) % MODE_COUNT + MODE_COUNT) % MODE_COUNT;
    menuDirty = true;
  }
  if (e.enter) { runMode(sel); return; }   // OK 键 / 回车进入

  if (menuDirty) {
    drawMenu();
    menuDirty = false;
  }
}
