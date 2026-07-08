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
    int imgFrogJump;   // ★カエルジャンプ用のハンドルを追加
    int imgFrogChange;

    // 画像の読み込み
    imgRan1 = LoadGraph("Ran1.png");
    imgRan2 = LoadGraph("Run2.png");
    imgJump = LoadGraph("jump.png");
    imgFrog = LoadGraph("Frog.png");
    imgFrogJump = LoadGraph("FrogJump.png"); // ★カエルジャンプ画像の読み込み
    imgFrogChange = LoadGraph("Frog change.png");

    // ---- プレイヤーの変数 ----
    int playerX = 100;
    int playerY = 250;
    int baseLineY = 250;
    int jumpVelocity = 0;
    int isJumping = FALSE;
    const int GRAVITY = 1;

    int playerWidth = 80;
    int playerHeight = 80;

    // カエル変身用の変数
    int isFrog = FALSE;
    int frogTimer = 0;
    const int FROG_DURATION = 180; // 変身時間（3秒）

    // ---- 障害物（敵）の変数 ----
    int obstacleX = SCREEN_WIDTH;
    int obstacleY = 290;
    int obstacleSpeed = 7;
    int obstacleWidth = 40;
    int obstacleHeight = 40;

    // ---- Frogアイテムの変数 ----
    int frogItemX = SCREEN_WIDTH;
    int frogItemY = 200;
    int frogItemSpeed = 5;
    int frogItemWidth = 50;
    int frogItemHeight = 50;
    int isFrogItemActive = TRUE;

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

            // ---- ジャンプ入力 ----
            if (CheckHitKey(KEY_INPUT_SPACE) == 1 && !isJumping) {
                // ★カエル状態のときはジャンプ力をアップ！
                if (isFrog) {
                    jumpVelocity = -22; // 高く跳ぶ
                }
                else {
                    jumpVelocity = -16; // 通常時
                }
                isJumping = TRUE;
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

            // ---- 障害物の移動 ----
            obstacleX -= obstacleSpeed;
            if (obstacleX < -obstacleWidth) {
                obstacleX = SCREEN_WIDTH + (GetRand(200));
                obstacleSpeed += 0.5;
            }

            // ---- Frogアイテムの移動と再出現ロジック ----
            if (isFrogItemActive) {
                frogItemX -= frogItemSpeed;

                if (frogItemX < -frogItemWidth) {
                    frogItemX = SCREEN_WIDTH + GetRand(300);
                    frogItemY = 150 + GetRand(100);
                }
            }

            // カエルタイマーのカウントダウン
            if (isFrog) {
                frogTimer--;
                if (frogTimer <= 0) {
                    isFrog = FALSE;
                }
            }

            // ---- 当たり判定（障害物） ----
            if ((playerX < obstacleX + obstacleWidth) &&
                (playerX + playerWidth > obstacleX) &&
                (playerY < obstacleY + obstacleHeight) &&
                (playerY + playerHeight > obstacleY)) {
                isGameOver = TRUE;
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

            // ---- アニメーションの切り替え ----
            int currentImg;
            if (isFrog && isJumping) {
                currentImg = imgFrogJump; // ★カエル状態でジャンプしているとき
            }
            else if (isFrog) {
                currentImg = imgFrog;     // カエル状態で地上にいるとき
            }
            else if (isJumping) {
                currentImg = imgJump;     // 通常状態でジャンプしているとき
            }
            else {
                if ((frameCount % 40) < 20) {
                    currentImg = imgRan1;
                }
                else {
                    currentImg = imgRan2;
                }
            }

            // ---- 描画処理 ----
            // 地面の線
            DrawLine(0, baseLineY + playerHeight, SCREEN_WIDTH, baseLineY + playerHeight, GetColor(255, 255, 255));

            // 障害物の描画（赤い四角）
            DrawBox(obstacleX, obstacleY, obstacleX + obstacleWidth, obstacleY + obstacleHeight, GetColor(255, 0, 0), TRUE);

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
            // 2. ゲームオーバー時の処理
            DrawFormatString(240, 200, GetColor(255, 0, 0), "GAME OVER");
            DrawFormatString(220, 240, GetColor(255, 255, 255), "FINAL SCORE: %d", frameCount);
            DrawFormatString(180, 300, GetColor(255, 255, 255), "PRESS 'R' TO RESTART");

            if (CheckHitKey(KEY_INPUT_R) == 1) {
                playerY = baseLineY;
                isJumping = FALSE;
                jumpVelocity = 0;
                isFrog = FALSE;
                frogTimer = 0;
                frogItemX = SCREEN_WIDTH;
                isFrogItemActive = TRUE;
                obstacleX = SCREEN_WIDTH;
                obstacleSpeed = 7;
                frameCount = 0;
                isGameOver = FALSE;
            }
        }

        ScreenFlip();
    }

    DxLib_End();
    return 0;
}