#pragma once
#define TILE_SIZE 16// 1マスのサイズ（初代ポケモン風なら16 or 32）
// 画面内に表示するマスの数
#define MAP_WIDTH (320 / TILE_SIZE)  // 20マス
#define MAP_HEIGHT (240 / TILE_SIZE) // 15マス
#define MOVE_SPEED 1 // キャラクターの移動速度

int mapData[MAP_HEIGHT][MAP_WIDTH] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 0, 0}, // 草むらの「頭」部分
    {0, 2, 2, 2, 2, 2, 2, 2, 0, 0}, // 草むらの「足元」部分
    {0, 1, 1, 1, 1, 1, 1, 1, 0, 0}, // 繰り返せば広い草むらになる
    {0, 2, 2, 2, 2, 2, 2, 2, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    // ... 必要に応じてMAP_HEIGHT分まで増やす ...
};

// エンカウント用の変数
bool isEncountered = false; // 戦闘開始フラグ
int encounterCount = 0;    // 歩数カウンタ（今回は使っていない）

