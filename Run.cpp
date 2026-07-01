#include "DxLib.h"

// ギミック（障害物など）の種類を定義
enum GimmickType {
	TYPE_BOX,   // 普通の障害物（四角）
	TYPE_HOLE,  // 落とし穴
	TYPE_NEEDLE // 針山（三角）
};

// ギミックの情報をまとめる構造体
struct Gimmick {
	int x;          // X座標
	int y;          // Y座標
	int width;      // 幅
	int height;     // 高さ
	GimmickType type; // 種類
	bool active;    // 画面に存在しているかフラグ
};

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	const int WIDTH = 960, HEIGHT = 640;
	const int WHITE = GetColor(255, 255, 255);
	const int RED = GetColor(255, 0, 0);     // 針山用の赤色
	const int BLACK = GetColor(0, 0, 0);     // 落とし穴で地面を消すための黒色

	SetWindowText("Runゲーム - ギミック追加");
	SetGraphMode(WIDTH, HEIGHT, 32);
	ChangeWindowMode(TRUE);
	if (DxLib_Init() == -1) return -1;
	SetBackgroundColor(0, 0, 0);
	SetDrawScreen(DX_SCREEN_BACK);

	// --- プレイヤーの設定 ---
	int playerX = 150;
	int playerY = 500;
	int playerSize = 40;
	int jumpSpeed = 0;
	const int GRAVITY = 1;
	const int JUMP_POWER = -20;
	const int GROUND_Y = 500;
	bool isJumping = false;
	bool isGameOver = false; // ゲームオーバーフラグ

	// --- 【追加】ギミックの設定 ---
	const int MAX_GIMMICKS = 3;
	Gimmick gimmicks[MAX_GIMMICKS] = {
		{ 600, 500, 40, 40, TYPE_BOX,    true }, // 1つ目：普通の障害物
		{ 900, 540, 80, 20, TYPE_HOLE,   true }, // 2つ目：落とし穴（地面を削る）
		{ 1300, 510, 40, 30, TYPE_NEEDLE, true }  // 3つ目：針山
	};
	int scrollSpeed = 5; // 画面が左に流れる速度

	// メインループ
	while (ProcessMessage() == 0 && ClearDrawScreen() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		if (!isGameOver) // ゲームオーバーじゃなければ更新
		{
			// --- 【プレイヤーの更新】 ---
			if (CheckHitKey(KEY_INPUT_SPACE) == 1 && !isJumping)
			{
				jumpSpeed = JUMP_POWER;
				isJumping = true;
			}

			if (isJumping)
			{
				playerY += jumpSpeed;
				jumpSpeed += GRAVITY;

				// 着地判定
				if (playerY >= GROUND_Y)
				{
					playerY = GROUND_Y;
					jumpSpeed = 0;
					isJumping = false;
				}
			}

			// --- 【ギミックの更新と当たり判定】 ---
			for (int i = 0; i < MAX_GIMMICKS; i++)
			{
				if (!gimmicks[i].active) continue;

				// 左へ移動させる
				gimmicks[i].x -= scrollSpeed;

				// 画面の左外に出たら右端に戻す（無限ループ）
				if (gimmicks[i].x < -gimmicks[i].width)
				{
					gimmicks[i].x = WIDTH + 200 + (i * 100); // 被らないようにずらして再配置
				}

				// --- 当たり判定（プレイヤーとギミックが重なったか） ---
				// プレイヤーの四隅とギミックの四隅の重なりをチェック
				if (playerX < gimmicks[i].x + gimmicks[i].width &&
					playerX + playerSize > gimmicks[i].x &&
					playerY < gimmicks[i].y + gimmicks[i].height &&
					playerY + playerSize > gimmicks[i].y)
				{
					// 落とし穴（TYPE_HOLE）の場合だけ、ジャンプ中はセーフにする
					if (gimmicks[i].type == TYPE_HOLE)
					{
						if (!isJumping) // 地面にいる（穴に落ちた）ならゲームオーバー
						{
							isGameOver = true;
						}
					}
					else
					{
						// 普通の障害物や針山は、当たったら即ゲームオーバー
						isGameOver = true;
					}
				}
			}
		}

		// --- 【描画処理】 ---

		// 1. 地面を描く（後から落とし穴で消せるように先に描く）
		DrawLine(0, 540, WIDTH, 540, WHITE);

		// 2. ギミックを描く
		for (int i = 0; i < MAX_GIMMICKS; i++)
		{
			if (!gimmicks[i].active) continue;

			if (gimmicks[i].type == TYPE_BOX)
			{
				// 普通の障害物：白い四角
				DrawBox(gimmicks[i].x, gimmicks[i].y, gimmicks[i].x + gimmicks[i].width, gimmicks[i].y + gimmicks[i].height, WHITE, TRUE);
			}
			else if (gimmicks[i].type == TYPE_HOLE)
			{
				// 落とし穴：地面の線を黒い四角で上書きして「消えている」ように見せる
				DrawBox(gimmicks[i].x, gimmicks[i].y, gimmicks[i].x + gimmicks[i].width, gimmicks[i].y + gimmicks[i].height, BLACK, TRUE);
			}
			else if (gimmicks[i].type == TYPE_NEEDLE)
			{
				// 針山：赤い三角形を描く
				// 引数：(頂点1のX,Y, 頂点2のX,Y, 頂点3のX,Y, 色, 塗りつぶし)
				DrawTriangle(
					gimmicks[i].x + gimmicks[i].width / 2, gimmicks[i].y, // 頂点（上）
					gimmicks[i].x, gimmicks[i].y + gimmicks[i].height,     // 左下
					gimmicks[i].x + gimmicks[i].width, gimmicks[i].y + gimmicks[i].height, // 右下
					RED, TRUE
				);
			}
		}

		// 3. プレイヤーを描く
		// ※落とし穴に落ちた演出として、ゲームオーバー時は描画しないか、下に沈ませるとリアルになります
		if (!isGameOver || (isGameOver && playerY > GROUND_Y))
		{
			DrawBox(playerX, playerY, playerX + playerSize, playerY + playerSize, WHITE, TRUE);
		}

		// 4. ゲームオーバー画面の表示
		if (isGameOver)
		{
			DrawString(WIDTH / 2 - 50, HEIGHT / 2, "GAME OVER", WHITE);
		}

		ScreenFlip();
	}

	DxLib_End();
	return 0;
}