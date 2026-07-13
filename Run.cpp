#include "DxLib.h"

// 画面のサイズ定義
#define SCREEN_WIDTH  640
#define SCREEN_HEIGHT 480

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // 画面モードの設定
    ChangeWindowMode(TRUE);
    SetGraphMode(SCREEN_WIDTH, SCREEN_HEIGHT, 32);

    // Dxライブラリの初期化
    if (DxLib_Init() == -1) return -1;
    SetDrawScreen(DX_SCREEN_BACK);

    // 画像ハンドルの宣言
    int imgRan1, imgRan2, imgJump;
    int imgFrog;
    int imgFrogJump;
    int imgFrogChange;
    int imgOtosiana;   // 落とし穴用の画像ハンドル
    int imgBackground; // 背景用の画像ハンドル
    int imgHari;       // 針（トゲ）用の画像ハンドル

    // BGM・SE用のサウンドハンドル宣言
    int bgmHandle;
    int jumpSeHandle;  // ★追加：ジャンプ音用のハンドル

    // 画像の読み込み
    imgRan1 = LoadGraph("Ran1.png");
    imgRan2 = LoadGraph("Run2.png");
    imgJump = LoadGraph("jump.png");
    imgFrog = LoadGraph("Frog.png");
    imgFrogJump = LoadGraph("FrogJump.png");
    imgFrogChange = LoadGraph("Frog change.png");
    imgOtosiana = LoadGraph("Otosiana.png"); // 落とし穴画像の読み込み
    imgBackground = LoadGraph("Haikei.jpg");  // 背景画像の読み込み
    imgHari = LoadGraph("Hari.png");        // 針（トゲ）画像の読み込み

    // サウンドの読み込み
    bgmHandle = LoadSoundMem("AS_115657_森の中で遊ぶ (Loop対応).mp3");
    jumpSeHandle = LoadSoundMem("AS_108737_ピリッ(ピコピコ感溢れるジャンプ音).mp3"); // ★追加

    // BGMの再生（DX_PLAYTYPE_LOOP でループ再生）
    if (bgmHandle != -1) {
        PlaySoundMem(bgmHandle, DX_PLAYTYPE_LOOP, TRUE);
    }

    // ---- プレイヤーの変数 ----
    int playerX = 100;
    int playerY = 250;
    int baseLineY = 250;
    int jumpVelocity = 0;
    int isJumping = FALSE;
    const int GRAVITY = 1;

    int playerWidth = 80;
    int playerHeight = 80;

    // 地面のY座標（プレイヤーの足元）
    int groundY = baseLineY + playerHeight; // 250 + 80 = 330

    // カエル変身用の変数
    int isFrog = FALSE;
    int frogTimer = 0;
    const int FROG_DURATION = 180; // 変身時間（3秒）

    // ---- 針（トゲ）の変数 ----
    int hariWidth = 60;
    int hariHeight = 60;
    int hariX = SCREEN_WIDTH;
    int hariY = groundY - hariHeight;
    int hariSpeed = 7;

    // ---- Frogアイテムの変数 ----
    int frogItemX = SCREEN_WIDTH;
    int frogItemY = 200;
    int frogItemSpeed = 5;
    int frogItemWidth = 50;
    int frogItemHeight = 50;
    int isFrogItemActive = TRUE;

    // ---- 落とし穴の変数 ----
    int holeWidth = 60;                   // 落とし穴の横幅
    int holeHeight = 30;                  // 落とし穴の縦幅
    int holeX = SCREEN_WIDTH + 300;       // 障害物と被らないように少し後ろから出現
    int holeY = groundY;
    int holeSpeed = 6;                    // 落とし穴の移動速度

    // ---- 背景スクロール用の変数 ----
    int bgX = 0;          // 背景の描画開始X座標
    int bgSpeed = 3;      // 背景の流れる速度

    // ---- ゲームの状態管理 ----
    int frameCount = 0;
    int isGameOver = FALSE;

    // メインループ
    while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0) {
        ClearDrawScreen();

        if (!isGameOver) {
            // ==========================================
            // 1. プレイ中の処理
            // ==========================================

            // ---- 背景のスクロール処理 ----
            bgX -= bgSpeed;
            if (bgX <= -SCREEN_WIDTH) {
                bgX = 0; // 画像1枚分進んだら位置をリセット
            }

            // ---- ジャンプ入力 ----
            if (CheckHitKey(KEY_INPUT_SPACE) == 1 && !isJumping) {
                if (isFrog) {
                    jumpVelocity = -22; // 高く跳ぶ
                }
                else {
                    jumpVelocity = -16; // 通常時
                }
                isJumping = TRUE;

                // ★追加：ジャンプ音を再生（効果音なので DX_PLAYTYPE_BACK を指定）
                if (jumpSeHandle != -1) {
                    PlaySoundMem(jumpSeHandle, DX_PLAYTYPE_BACK, TRUE);
                }
            }

            // ---- ジャンプの物理演算 ----
            if (isJumping) {
                playerY += jumpVelocity;
                jumpVelocity += GRAVITY;

                if (playerY >= baseLineY) {
                    playerY = baseLineY;
                    isJumping = FALSE;
                    jumpVelocity = 0;
                }
            }

            // ---- 針（トゲ）の移動 ----
            hariX -= hariSpeed;
            if (hariX < -hariWidth) {
                hariX = SCREEN_WIDTH + (GetRand(200));
                hariSpeed += 0.5;
            }

            // ---- Frogアイテムの移動と再出現ロジック ----
            if (isFrogItemActive) {
                frogItemX -= frogItemSpeed;

                if (frogItemX < -frogItemWidth) {
                    frogItemX = SCREEN_WIDTH + GetRand(300);
                    frogItemY = 150 + GetRand(100);
                }
            }

            // ---- 落とし穴の移動と再出現ロジック ----
            holeX -= holeSpeed;

            if (holeX < -holeWidth) {
                holeX = SCREEN_WIDTH + GetRand(400);
            }

            // カエルタイマーのカウントダウン
            if (isFrog) {
                frogTimer--;
                if (frogTimer <= 0) {
                    isFrog = FALSE;
                }
            }

            // ---- 当たり判定（針） ----
            int marginX = 8; // 左右の判定をそれぞれ8ピクセル狭くする
            int marginY = 5; // 上下の判定をそれぞれ5ピクセル狭くする

            if ((playerX < (hariX + hariWidth) - marginX) &&
                playerX + playerWidth > hariX + marginX &&
                (playerY < (hariY + hariHeight) - marginY) &&
                playerY + playerHeight > hariY + marginY) {
                isGameOver = TRUE;
                StopSoundMem(bgmHandle); // BGMをストップ
            }

            // ---- 当たり判定（Frogアイテム） ----
            if (isFrogItemActive &&
                (playerX < frogItemX + frogItemWidth) &&
                (playerX + playerWidth > frogItemX) &&
                (playerY < frogItemY + frogItemHeight) &&
                (playerY + playerHeight > frogItemY)) {

                isFrog = TRUE;
                frogTimer = FROG_DURATION;

                frogItemX = SCREEN_WIDTH + 400;
                frogItemY = 150 + GetRand(100);
            }

            // ---- 当たり判定（落とし穴） ----
            int playerCenterX = playerX + (playerWidth / 2);
            if (!isJumping && (playerCenterX > holeX) && (playerCenterX < holeX + holeWidth)) {
                isGameOver = TRUE;
                StopSoundMem(bgmHandle); // BGMをストップ
            }

            // ---- アニメーションの切り替え ----
            int currentImg;
            if (isFrog && isJumping) {
                currentImg = imgFrogJump;
            }
            else if (isFrog) {
                currentImg = imgFrog;
            }
            else if (isJumping) {
                currentImg = imgJump;
            }
            else {
                if ((frameCount % 40) < 20) {
                    currentImg = imgRan1;
                }
                else {
                    currentImg = imgRan2;
                }
            }

            // ------------------------------------------
            // 描画処理
            // ------------------------------------------

            // 背景の描画（2枚並べてループ）
            DrawExtendGraph(bgX, 0, bgX + SCREEN_WIDTH, SCREEN_HEIGHT, imgBackground, FALSE);
            DrawExtendGraph(bgX + SCREEN_WIDTH, 0, bgX + SCREEN_WIDTH * 2, SCREEN_HEIGHT, imgBackground, FALSE);

            // 地面の線（落とし穴の部分だけ隙間を空けて描画）
            if (holeX > 0 && holeX < SCREEN_WIDTH) {
                DrawLine(0, groundY, holeX, groundY, GetColor(255, 255, 255));
                DrawLine(holeX + holeWidth, groundY, SCREEN_WIDTH, groundY, GetColor(255, 255, 255));
            }
            else {
                DrawLine(0, groundY, SCREEN_WIDTH, groundY, GetColor(255, 255, 255));
            }

            // 落とし穴の描画
            DrawExtendGraph(holeX, holeY, holeX + holeWidth, holeY + holeHeight, imgOtosiana, TRUE);

            // 針（トゲ）の描画
            DrawExtendGraph(hariX, hariY, hariX + hariWidth, hariY + hariHeight, imgHari, TRUE);

            // Frogアイテムの描画
            if (isFrogItemActive) {
                DrawExtendGraph(frogItemX, frogItemY, frogItemX + frogItemWidth, frogItemY + frogItemHeight, imgFrogChange, TRUE);
            }

            // プレイヤー画像の描画
            DrawExtendGraph(playerX, playerY, playerX + playerWidth, playerY + playerHeight, currentImg, TRUE);

            // スコア表示
            DrawFormatString(20, 20, GetColor(255, 255, 255), "SCORE: %d", frameCount);

            if (isFrog) {
                DrawFormatString(20, 40, GetColor(0, 255, 0), "FROG TIME: %d", frogTimer);
            }

            frameCount++;
        }
        else {
            // ==========================================
            // 2. ゲームオーバー時の処理
            // ==========================================
            DrawExtendGraph(bgX, 0, bgX + SCREEN_WIDTH, SCREEN_HEIGHT, imgBackground, FALSE);
            DrawExtendGraph(bgX + SCREEN_WIDTH, 0, bgX + SCREEN_WIDTH * 2, SCREEN_HEIGHT, imgBackground, FALSE);

            DrawFormatString(240, 200, GetColor(255, 0, 0), "GAME OVER");
            DrawFormatString(220, 240, GetColor(255, 255, 255), "FINAL SCORE: %d", frameCount);
            DrawFormatString(180, 300, GetColor(255, 255, 255), "PRESS 'R' TO RESTART");

            if (CheckHitKey(KEY_INPUT_R) == 1) {
                // 変数の中身をリセットして再スタート
                playerY = baseLineY;
                isJumping = FALSE;
                jumpVelocity = 0;
                isFrog = FALSE;
                frogTimer = 0;
                frogItemX = SCREEN_WIDTH;
                isFrogItemActive = TRUE;
                hariX = SCREEN_WIDTH;
                hariSpeed = 7;
                holeX = SCREEN_WIDTH + 300;
                bgX = 0;
                frameCount = 0;
                isGameOver = FALSE;

                // リスタート時にBGMを最初から再生
                if (bgmHandle != -1) {
                    PlaySoundMem(bgmHandle, DX_PLAYTYPE_LOOP, TRUE);
                }
            }
        }

        ScreenFlip();
    }

    DxLib_End();
    return 0;
}
