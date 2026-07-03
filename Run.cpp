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

    // 画像の読み込み
    imgRan1 = LoadGraph("Ran1.png");
    imgRan2 = LoadGraph("Run2.png");
    imgJump = LoadGraph("jump.png");

    // ---- プレイヤーの変数 ----
    int playerX = 100;
    int playerY = 250;
    int baseLineY = 250;     // 地面の高さ
    int jumpVelocity = 0;    // ジャンプの速度
    int isJumping = FALSE;   // ジャンプ中フラグ
    const int GRAVITY = 1;   // 重力

    // キャラクターの表示サイズ（画像の大きさに合わせて調整してください）
    int playerWidth = 80;
    int playerHeight = 80;

    // ---- 障害物（敵）の変数 ----
    int obstacleX = SCREEN_WIDTH;
    int obstacleY = 290;
    int obstacleSpeed = 7;
    int obstacleWidth = 40;
    int obstacleHeight = 40;

    // ---- ゲームの状態管理 ----
    int frameCount = 0;
    int isGameOver = FALSE;

    // メメインループ
    while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0) {
        ClearDrawScreen(); // 画面を消去

        if (!isGameOver) {
            // ==========================================
            // 1. プレイ中の処理
            // ==========================================

            // ---- ジャンプ入力 ----
            if (CheckHitKey(KEY_INPUT_SPACE) == 1 && !isJumping) {
                jumpVelocity = -16;
                isJumping = TRUE;
            }

            // ---- ジャンプの物理演算 ----
            if (isJumping) {
                playerY += jumpVelocity;
                jumpVelocity += GRAVITY;

                // 着地判定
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

            // ---- 当たり判定 ----
            if ((playerX < obstacleX + obstacleWidth) &&
                (playerX + playerWidth > obstacleX) &&
                (playerY < obstacleY + obstacleHeight) &&
                (playerY + playerHeight > obstacleY)) {
                isGameOver = TRUE;
            }

            // ---- アニメーションの切り替え（★速度を少し遅く調整しました） ----
            int currentImg;
            if (isJumping) {
                currentImg = imgJump;
            }
            else {
                // 40フレーム周期にし、20フレームごとに切り替える（数字を小さくするとパタパタ速くなります）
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

            // ?? 緑の四角（DrawBox）を削除しました！

            // プレイヤー画像の描画
            DrawExtendGraph(playerX, playerY, playerX + playerWidth, playerY + playerHeight, currentImg, TRUE);

            // スコア表示
            DrawFormatString(20, 20, GetColor(255, 255, 255), "SCORE: %d", frameCount);

            frameCount++;

        }
        else {
            // ==========================================
            // 2. ゲームオーバー時の処理
            // ==========================================
            DrawFormatString(240, 200, GetColor(255, 0, 0), "GAME OVER");
            DrawFormatString(220, 240, GetColor(255, 255, 255), "FINAL SCORE: %d", frameCount);
            DrawFormatString(180, 300, GetColor(255, 255, 255), "PRESS 'R' TO RESTART");

            if (CheckHitKey(KEY_INPUT_R) == 1) {
                playerY = baseLineY;
                isJumping = FALSE;
                jumpVelocity = 0;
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