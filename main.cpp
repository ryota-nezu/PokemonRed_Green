#include "DxLib.h"
#include "config.h"

// プログラムは WinMain から始まります
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {

    ChangeWindowMode(TRUE);             // 1. ウィンドウモードで起動（FALSEでフルスクリーンに変更）
    SetGraphMode(320, 240, 32); // 画面の解像度を 640x480に設定
    SetWindowSizeChangeEnableFlag(TRUE, TRUE); // ウィンドウサイズ変更を可能にする
    SetWindowSize(1280, 960); // 見た目のサイズを2倍に設定
    SetWaitVSyncFlag(TRUE); // 垂直同期を待つ
    SetFullScreenResolutionMode(DX_FSRESOLUTIONMODE_DESKTOP);

    if (DxLib_Init() == -1) return -1;  // 2. DXLibの初期化

    SetDrawMode(DX_DRAWMODE_NEAREST);// 描画モードを「ネイティブ（ドットをくっきり）」に設定
    SetDrawScreen(DX_SCREEN_BACK);      // 3. 描画先を裏画面に設定（画面のチラつき防止）

    int stepCount = 0; // 何歩目に進むかをカウントする

    // プレイヤーの画像を読み込む
    int playerImages[12]; 
    if (LoadDivGraph("trainer.png", 12, 3, 4, 24, 32, playerImages) == -1) {    // 引数: ファイル名, 総コマ数, 横のコマ数, 縦のコマ数, 1コマの横幅, 1コマの縦幅, 保存先配列  
        printfDx("画像の読み込みに失敗しました。ファイル名を確認してください。");
        ScreenFlip();
        WaitKey();
        return -1; // 画像の読み込みに失敗した場合は終了
    }; 

    // 上半身用の配列を用意
    int upperPlayerImages[12]; 
    if (LoadDivGraph("over_player_02.png", 12, 3, 4, 24, 32, upperPlayerImages) == -1) {
        printfDx("upper_playerの読み込みに失敗しました。");
    }

    //マップの画像を読み込む
    SetTransColor(0, 255, 0);
    int roadBase = LoadGraph("road_01.png");
    int grassUp = DerivationGraph(192, 0, 16, 16, roadBase);
    int grassDown = DerivationGraph(192, 16, 16, 16, roadBase);
	if (roadBase == -1) { // 画像の読み込みに失敗した場合のエラーハンドリング
        printfDx("road_01.pngが見つかりません！");
    }

    // 足元隠し用の画像を読み込む
    int overPlayerBase = LoadGraph("over_player_01.png");
    int grassCover = DerivationGraph(192, 0, 16, 16, overPlayerBase);

    // プレイヤーの座標（ピクセル単位）
    int playerX = 160;
    int playerY = 112;
    bool isMoving = false; // 移動中フラグ
    int moveX = 0, moveY = 0; // 移動方向（1, -1, 0）
    int moveCount = 0; // 1マスのうち、あと何ピクセル動くべきか
	int direction = 2; // プレイヤーの向き（0:上, 1:右, 2:下, 3:左）
	int walkCycle = 0; // 0か2が歩行アニメのフレーム、1が立ち止まりのフレーム
    bool isEncountered = false; // 野生ポケモンフラグ

    // メインループ
    while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0) {
        ClearDrawScreen();// 画面を一度リセット

        if (isEncountered) {
            if (CheckHitKey(KEY_INPUT_Z)) {
                isEncountered = false; // 戦闘終了フラグをリセット
            }
        }

        // --- 1. 移動入力処理 ---
        if (!isMoving && !isEncountered) {
            int inputX = 0, inputY = 0;
            bool keyPushed = false;

            // キー入力に応じて「向くべき方向」と「進みたい方向」を決める
            if (CheckHitKey(KEY_INPUT_RIGHT) || CheckHitKey(KEY_INPUT_D)) {
                direction = 1; inputX = 1;  keyPushed = true;
            }
            else if (CheckHitKey(KEY_INPUT_LEFT) || CheckHitKey(KEY_INPUT_A)) {
                direction = 3; inputX = -1; keyPushed = true;
            }
            else if (CheckHitKey(KEY_INPUT_DOWN) || CheckHitKey(KEY_INPUT_S)) {
                direction = 2; inputY = 1;  keyPushed = true;
            }
            else if (CheckHitKey(KEY_INPUT_UP) || CheckHitKey(KEY_INPUT_W)) {
                direction = 0; inputY = -1; keyPushed = true;
            }

            // いずれかのキーが押されたら
            if (keyPushed) {
                // 次の座標を計算
                int nextX = playerX + inputX * TILE_SIZE;
                int nextY = playerY + inputY * TILE_SIZE;

                // 画面内（0〜640, 0〜480）に収まっているかチェック
                if (nextX >= 0 && nextX <= 320 - TILE_SIZE &&
                    nextY >= 0 && nextY <= 240 - TILE_SIZE) {

                    // 画面内なら移動を開始
                    isMoving = true;
                    moveX = inputX;
                    moveY = inputY;
                    moveCount = TILE_SIZE;
                    isEncountered = false; // 移動開始時にメッセージを消す
                }
                // 画面外の場合は移動せず、directionの更新だけが反映される
            }
        }

        if (isMoving) {
            // 移動中の処理：毎フレーム少しずつ座標を足していく
            playerX += moveX * MOVE_SPEED;
            playerY += moveY * MOVE_SPEED;
            moveCount -= MOVE_SPEED; // 動いた分だけカウントを減らす

			// 歩数カウントの更新
            // 残り距離(moveCount)が TILE_SIZE(16) の半分より多ければ「足を出す」
            if (moveCount > TILE_SIZE / 2) {
				walkCycle = (stepCount % 2 == 0) ? 0 : 2; //奇数歩なら0（右足）、偶数歩なら2（左足）をセットして交互に切り替える
            }
            // 残り距離が半分(8px)を切ったら「直立（足を揃える）」
            else {
                walkCycle = 1; // 直立
            }

            // 1マス分動ききったら
            if (moveCount <= 0) {
                playerX = (playerX / TILE_SIZE) * TILE_SIZE;
                playerY = (playerY / TILE_SIZE) * TILE_SIZE;
                isMoving = false; // 移動終了
                walkCycle = 1; // 止まったら直立
                stepCount++; // 歩数カウントを増やす

                //エンカウント判定
                int mapX = playerX / TILE_SIZE;
                int mapY = playerY / TILE_SIZE;
                // 草むらの上にいるかの判定
                if (mapData[mapY][mapX] == 1 || mapData[mapY][mapX] == 2) {
                    // 10%の確率でエンカウント
                    if (GetRand(256) < 25) {
                        isEncountered = true; // 戦闘開始フラグを立てる
                        // ここで戦闘シーンへの遷移処理を呼び出す（今回はまだ実装しない）
                    }
                }
            }
        }

        // --- 2. 描画処理 ---
		ClearDrawScreen(); // 画面を一度リセット

		// マップ画像の描画
        for (int y = 0; y < MAP_HEIGHT; y++) {
            for (int x = 0; x < MAP_WIDTH; x++) {
                int x1 = x * TILE_SIZE;
                int y1 = y * TILE_SIZE;
                int x2 = x1 + TILE_SIZE; // 32px先
                int y2 = y1 + TILE_SIZE; // 32px先
				//草むら
                if (mapData[y][x] == 1) {
                    DrawExtendGraph(x1, y1, x2, y2, grassUp, TRUE);
                }
                else if (mapData[y][x] == 2) {
                    DrawExtendGraph(x1, y1, x2, y2, grassDown, TRUE);
                }
                //グリッド線
                DrawBox(x1, y1, x2, y2, GetColor(40, 40, 40), FALSE);
            }
        }

        // プレイヤー画像の描画
        int pWidth = 24;
        int pHeight = 32;
        // --- 足元をタイルの真ん中に据える計算 ---
        int drawX = playerX + (TILE_SIZE / 2) - (pWidth / 2); // 中央寄せ
        int drawY = playerY + (TILE_SIZE / 2) - pHeight;   // 足元合わせ
        DrawGraph(drawX, drawY, playerImages[direction * 3 + walkCycle], TRUE);

		// プレイヤーの足元隠し（草むらの上にいるときだけ描画）
		int curMapX = playerX / TILE_SIZE;
		int curMapY = playerY / TILE_SIZE;

		if (mapData[curMapY][curMapX] == 1 || mapData[curMapY][curMapX] == 2) {
			int overX = curMapX * TILE_SIZE;
			int overY = curMapY * TILE_SIZE;

            // プレイヤーの「上」に透明背景の草を描くことで足が隠れる
            DrawGraph(overX + 0.5, overY + 0.5, grassCover, TRUE);
			// プレイヤーの「上半身」だけを描画する（下半身は草で隠れるので描かない）
            DrawGraph(drawX, drawY, upperPlayerImages[direction * 3 + walkCycle], TRUE);
		}

        // UI表示---------------------------------------------------------------------------------------------------------------------------------------------------
        if (isEncountered) {
            DrawString(70, 20, "！あッ！野生のポケモンが！", GetColor(255, 0, 0));
            DrawString(100, 40, "Zキー：にげる", GetColor(255, 255, 255));
        }
        else {
            DrawString(80, 80, "WASDで移動 / Escで終了", GetColor(220, 220, 220));
        }
        // ---------------------------------------------------------------------------------------------------------------------------------------------------------

        ScreenFlip();
        WaitTimer(16);
    }

    // 4. DXLibの終了処理
    DxLib_End();
    return 0;
}