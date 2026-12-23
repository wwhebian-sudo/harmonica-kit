#pragma once
// ============================================================
//  内置曲库: 来自 口琴.docx 的 BD 吹吸谱 (用户只会看吹吸谱)
//  记号: 数字=孔位, B=吹(blow), D=吸(draw); \n 分隔原文档的乐句行
//  由 tools_gen_songs.py 从文档自动生成, 请勿手改
// ============================================================
struct Song { const char* name; const char* tab; };

static const Song SONGS[] = {
  {"欢乐颂",
    "5B 5B 5D 6B 6B 5D 5B 4D 4B 4B 4D 5B 5B 4D 4D\n"
    "5B 5B 5D 6B 6B 5D 5B 4D 4B 4B 4D 5B 4D 4B 4B\n"
    "4D 4D 5B 4B 4D 5B 5D 5B 4B 4D 5B 5D 5B 4D 4B 4D 2D\n"
    "5B 5B 5D 6B 6B 5D 5B 4D 4B 4B 4D 5B 4D 4B 4B"
  },
  {"送别",
    "6B 5B 6B 7B 6D 7B 6D 6B 6B 4B 4D 5B 4D 4B 4D\n"
    "6B 5B 6B 7B 7D 6D 7B 6B 6B 4D 5B 5D 3D 4B\n"
    "6D 7B 7B 7D 6D 7D 7B 6D 7D 7B 6D 6D 6B 5B 4B 4D\n"
    "6B 5B 6B 7B 7D 6D 7B 6B 6B 4D 5B 5D 3D 4B"
  },
  {"燃情岁月",
    "2D 4B 5B 4B 6B 5B 4B 3B 3D 4B 2D\n"
    "2D 4B 5B 4B 6B 7B 7D 6D 6B\n"
    "7B 7D 6D 6B 5B 6B 5B 6B 5D 5B 4B 4D 5B\n"
    "2D 4B 5B 4B 6B 5B 4D"
  },
  {"小星星",
    "4B 4B 6B 6B 6D 6D 6B\n"
    "5D 5D 5B 5B 4D 4D 4B\n"
    "6B 6B 5D 5D 5B 5B 4D\n"
    "6B 6B 5D 5D 5B 5B 4D\n"
    "4B 4B 6B 6B 6D 6D 6B\n"
    "5D 5D 5B 5B 4D 4D 4B"
  },
  {"友谊地久天长",
    "2D 4B 4B 4B 5B 4D 4B 4D 5B 4D 4B 4B 5B 6B 6D\n"
    "6D 6B 5B 5B 4B 4D 4B 4D 5B 4D 4B 3B 3B 2D 4B\n"
    "6D 6B 5B 5B 4B 4D 4B 4D 6D 6B 5B 5B 6B 6D\n"
    "7B 6B 5B 5B 4B 4D 4B 4D 5B 4D 4B 3B 3B 2D 4B"
  },
  {"雪绒花",
    "5B 6B 8D 7B 6B 5D\n"
    "5B 5B 5B 5D 6B 6D 6B\n"
    "5B 6B 8D 7B 6B 5D\n"
    "5B 6B 6B 6D 7D 7B 7B\n"
    "8D 6B 7D 6D 6B 5B 6B 7B\n"
    "6D 7B 8D 7B 7D 6B\n"
    "5B 6B 8D 7B 6B 5D\n"
    "5B 6B 6B 6D 7D 7B 7B"
  },
  {"虫儿飞",
    "5B 5B 5B 5D 6B 5B 4D\n"
    "4B 4B 4B 4D 5B 5B 3D\n"
    "3B 5B 4D 3B 5B 4D 3B 5B 4D 4B 4B\n"
    "5B 5B 5B 5D 6B 5B 4D\n"
    "4B 4B 4B 4D 5B 5B 3D\n"
    "3B 5B 4D 3B 5B 4D 3B 5B 4D 4B 4B\n"
    "5B 4D 6B 5D 5B 4D 6B 5D 5B 5D 6B 5B 4D\n"
    "4B 3B 5B 4D 4B 2D 4D 4B\n"
    "5D 5B 5D 5B 4B 5D 5B 5D 5B 4B 4D 4B"
  },
  {"月亮代表我的心",
    "2D 4B 5B 6B 4B 3D 5B 6B\n"
    "6B 6D 7D 7B 6D 6B\n"
    "5B 4D 4B 4B 4B 5B 4D 4B 4B 4B\n"
    "4D 5B 4D 4B 3B 4B 5B 4D\n"
    "2D 4B 5B 6B 4B 3D 5B 6B\n"
    "6B 6D 7D 7B 6D 6B\n"
    "5B 4D 4B 4B 4B 5B 4D 4B 4B 4B\n"
    "4D 5B 4D 3B 3D 4B 4D 4B\n"
    "5B 6B 5B 4D 4B 6B 3D\n"
    "3B 3D 3B 3D 3B 2D 5B\n"
    "6B 5B 4D 4B 6B 3D\n"
    "3B 3D 4B 4B 4B 3D 5B 4D\n"
    "2D 4B 5B 6B 4B 3D 5B 6B\n"
    "6B 6D 7D 7B 6D 6B\n"
    "5B 4D 4B 4B 4B 5B 4D 4B 4B 4B\n"
    "4D 5B 4D 3B 3D 4B 4D 4B\n"
    "5B 4D 4B 4B 4B 5B 4D 4B 4B 4B\n"
    "4D 5B 4D 3B 3D 4B 4D 4B"
  },
  {"爱尔兰画眉",
    "4B 4D 5B 4D 4B 4D 5B 6B 6D 6B\n"
    "7B 6B 6D 6B 5B 4D 4B 4D 5B\n"
    "4B 4D 5B 4D 4B 4D 5B 6B 6D 7D 6D 6B\n"
    "7B 6B 6D 6B 5B 4D 4B 4B\n"
    "6B 7B 7D 6B 6D 7B 6D 7D 6D 6B\n"
    "5B 6B 6D 6B 5B 6B 6D 7B 8D 8B\n"
    "6B 7B 7D 6B 6D 7B 6D 7D 6D 6B\n"
    "5B 6B 6D 6B 5B 6B 6D 7B 8D 7B"
  },
  {"贝加尔湖畔",
    "3B 3D 4B 6B 5D 2D 3B 3D 5D 5B\n"
    "5B 5B 6D 6B 5D 4D 4B 3D 4B 4D 5D 5B\n"
    "3B 3D 4B 6B 5D 2D 3B 3D 5D 5B\n"
    "5B 5B 6D 6B 5D 4D 4B 3D 5B 4D 4B 3B\n"
    "3B 3B 3B 6D 6D 3B 6D 6B 6D 6B 5B\n"
    "5B 5B 6D 6B 5D 4D 4B 3D 4B 4D 5D 5B\n"
    "3B 3B 3B 6D 6D 7D 7B 8D 7B 5B\n"
    "5B 5B 6D 6B 5D 4D 6B 6D 7D 7D 8B 8D 7B 7D"
  },
  {"斯卡布罗集市",
    "4D 4D 6D 6D 5B 5D 5B 4D\n"
    "6D 7B 8D 7B 6D 7D 6B 6D\n"
    "8D 8D 8D 7B 6D 6D 6B 5D 5B 4B\n"
    "4D 6D 6B 5D 5B 4D 4B 4D"
  },
  {"我的祖国",
    "4B 4D 3B 2D 6B 6D 5B 6B 7B 7D 6D 6B\n"
    "6B 6D 6B 5B 4D 5B 6B 5B 3B 4B 4D\n"
    "4D 6B 5B 4B 3B 2D 3B 4D 6D 6B 6D 5B\n"
    "4D 4B 4D 4D 5B 6B 6D 7B 7D 6D 6B\n"
    "6B 3B 4B 4D 5D 6D 6D 6B 6D 5B 4D 4B\n"
    "6B 6B 7B 8D 7B 6D 7B 6B 7D 6D\n"
    "6B 5B 7B 6D 6D 6B 3B 4B 4D 5B\n"
    "5B 5B 6B 6D 6D 7B 8D 8B 7B 8D\n"
    "7B 8D 5B 6B 6D 7D 8D 8D 6D 7D 6B"
  },
  {"你离开南京",
    "2D 5B 4D 5B 4D 4B 4B 3B 2D\n"
    "2D 6B 5B 6D 6B 4D 5B 4D 4B 3B 4D\n"
    "6D 6D 6B 5B 4D 5B 4B 3B 2D\n"
    "2D 6B 5B 6D 6B 4D 5B 4D 4B 3B 4B\n"
    "6D 6D 6B 5B 4D 5B 4B 3B 2D\n"
    "2D 6B 5B 6D 6B 4D 5B 4D 4B 3B 4B"
  },
  {"万水千山总是情",
    "5B 5D 6B 6B 6D 6B 5B 4D 4B 5B 4D 4B 3B\n"
    "3B 2D 4B 4D 5B 6B 6D 5B 4D\n"
    "5B 5D 6B 6B 6D 6B 5B 4D 4B 5B 4D 4B 3B\n"
    "3B 2D 4B 5B 4D 4B 3B 4B 4B\n"
    "5B 6B 6D 7B 6D 5B 6B 6D 6B 5B 6B\n"
    "5B 6B 6D 7B 7B 6D 6B 5B 4D\n"
    "5B 5D 6B 6B 6D 6B 5B\n"
    "4D 4B 5B 4D 4B 3B\n"
    "3B 2D 4B 5B 4D 4B 3B 4B 4B"
  },
  {"500miles",
    "4B 4B 5B 5B 4D 4B 5B 4D 4B 4D 5B 4D 4B 3B\n"
    "3B 4B 4D 5B 4D 4B 3B 2D 2D 3B 4B 4D\n"
    "4B 4B 5B 5B 4D 4B 5B 5B 4D 4B 4D 5B 4D 4B 3B\n"
    "3B 4B 4D 5B 4D 4B 2D 2D 3B 4B 4B"
  },
  {"梅花三弄",
    "5B 6B 6D 5B 4D 4B 4D 5B 3B 2D\n"
    "3B 3B 4B 4D 4B 6B 6D 5B\n"
    "6B 6D 7B 6D 5B 6B 5B 6B 6D 4B\n"
    "3B 4B 4D 6B 5B 4D 4B\n"
    "6B 6B 5B 6B 6D 7B 7D 6D\n"
    "6B 6D 5B 6B 4B 3B 4B 6B 4D\n"
    "4D 4D 4B 4D 5B 6B 5B 4D\n"
    "4D 6B 5B 4D 3B 2D 4D 5B 4B\n"
    "6B 6B 5B 6B 6D 7B 7D 6D\n"
    "6B 6D 5B 6B 4B 3B 4B 6B 4D\n"
    "4D 4D 4B 4D 5B 6B 5B 4D\n"
    "4D 6B 5B 4D 3B 2D 4D 5B 4B"
  },
  {"好想好想",
    "6B 5D 5B 6B 7B 7B 8B 8B 9D\n"
    "8D 7B 8D 8D 6B 8D 8D 9D 8B\n"
    "7B 7B 7B 7B 7B 8B 8D\n"
    "6B 5D 5B 6B 7B 7B 8B 8B 9D\n"
    "8D 7B 8D 8D 6B 8D 8D 9D 8B\n"
    "7B 8D 8B 9D 8B 8D 10D 9B\n"
    "8B 8B 9B 6D 8D 8D 9D 8B\n"
    "7B 7B 7B 7B 10D 8B 8D 7B 8D\n"
    "8B 8D 7B 7B 6D 6B\n"
    "8B 8D 7B 7B 10D 9B\n"
    "7B 8D 8B 7B 7B 10D 9B 7B 7B 7B 5B 5D 7B 7B 6B 8B 8D 7B 8D 7B"
  },
};
static const int SONG_N = sizeof(SONGS) / sizeof(SONGS[0]);
