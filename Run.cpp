#include "DxLib.h"

// ギミックやアイテムの種類を定義
enum GimmickType {
	TYPE_BOX,    // 普通の障害物（四角）
	TYPE_HOLE,   // 落とし穴
	TYPE_NEEDLE, // 針山（三角）
	TYPE_ITEM    // 【追加】二段ジャンプアイテム（円）
};

// ギミック・アイテムの情報をまとめる構造体
struct Gimmick {
	int x;          // X座標
	int y;          // Y座標
	int width;      // 幅（アイテムの場合は直径の目安）
	int height;     // 高さ（アイテムの場合は直径の目安）
	GimmickType type; // 種類
	bool active;    // 画面に存在しているかフラグ
};

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	const int WIDTH = 960, HEIGHT = 640;
	const int WHITE = GetColor(255, 255, 255);
	const int BLACK = GetColor(0, 0, 0);     // 落とし穴用

	SetWindowText("Runゲーム - 二段ジャンプアイテム追加");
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

	// 【追加】プレイヤーのジャンプ能力に関する変数
	bool canDoubleJump = false; // 二段ジャンプができる状態か
	bool hasDoubleJumped = false; // すでに二段ジャンプをしたか
	bool lastSpaceState = false; // 前のフレームのスペースキーの押下状態（押しっぱなし防止）

	// --- ギミック・アイテムの設定 ---
	// 最大数を3から4に増やし、4つ目にアイテムを登録
	const int MAX_GIMMICKS = 4;
	Gimmick gimmicks[MAX_GIMMICKS] = {
		{ 600, 500, 40, 40, TYPE_BOX,    true }, // 1つ目：普通の障害物
		{ 900, 540, 80, 20, TYPE_HOLE,   true }, // 2つ目：落とし穴
		{ 1300, 510, 40, 30, TYPE_NEEDLE, true }, // 3つ目：針山
		{ 1050, 400, 30, 30, TYPE_ITEM,   true }  // 4つ目：【追加】二段ジャンプアイテム（少し高い位置）
	};
	int scrollSpeed = 5; // 画面が左に流れる速度

	// メインループ
	while (ProcessMessage() == 0 && ClearDrawScreen() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		// 現在のスペースキーの状態を取得
		bool currentSpaceState = (CheckHitKey(KEY_INPUT_SPACE) == 1);

		if (!isGameOver) // ゲームオーバーじゃなければ更新
		{
			// --- 【プレイヤーの更新（ジャンプ処理）】 ---
			// スペースキーが「今押された瞬間」であるかを判定
			if (currentSpaceState && !lastSpaceState)
			{
				if (!isJumping)
				{
					// 通常ジャンプ
					jumpSpeed = JUMP_POWER;
					isJumping = true;
				}
				else if (canDoubleJump && !hasDoubleJumped)
				{
					// 二段ジャンプ発動！
					jumpSpeed = JUMP_POWER;
					hasDoubleJumped = true;
				}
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
					// 地面に着いたら二段ジャンプの権利をリセット
					canDoubleJump = false;
					hasDoubleJumped = false;
				}
			}

			// --- 【ギミック・アイテムの更新と当たり判定】 ---
			for (int i = 0; i < MAX_GIMMICKS; i++)
			{
				// 左へ移動させる（非アクティブのアイテムも裏で移動させておき、画面外に出たら復活させる）
				gimmicks[i].x -= scrollSpeed;

				// 画面の左外に出たら右端に戻す（無限ループ）
				if (gimmicks[i].x < -gimmicks[i].width)
				{
					gimmicks[i].x = WIDTH + 200 + (i * 120); // 被りにくくするため間隔を少し調整
					gimmicks[i].active = true;               // アイテムだった場合、ここで復活
				}

				// そもそもアクティブじゃない（取得済みのアイテムなど）なら当たり判定はスキップ
				if (!gimmicks[i].active) continue;

				// --- 当たり判定（プレイヤーと重なったか） ---
				if (playerX < gimmicks[i].x + gimmicks[i].width &&
					playerX + playerSize > gimmicks[i].x &&
					playerY < gimmicks[i].y + gimmicks[i].height &&
					playerY + playerSize > gimmicks[i].y)
				{
					if (gimmicks[i].type == TYPE_ITEM)
					{
						// アイテムに当たった場合
						canDoubleJump = true;       // 二段ジャンプ可能にする
						gimmicks[i].active = false; // アイテムを消す
					}
					else if (gimmicks[i].type == TYPE_HOLE)
					{
						// 落とし穴の場合
						if (!isJumping) // 地面にいるならゲームオーバー
						{
							isGameOver = true;
						}
					}
					else
					{
						// 普通の障害物や針山は即ゲームオーバー
						isGameOver = true;
					}
				}
			}
		}

		// キーの状態を記憶
		lastSpaceState = currentSpaceState;

		// --- 【描画処理】 ---

		// 1. 地面を描く
		DrawLine(0, 540, WIDTH, 540, WHITE);

		// 2. ギミック・アイテムを描く
		for (int i = 0; i < MAX_GIMMICKS; i++)
		{
			if (!gimmicks[i].active) continue;

			if (gimmicks[i].type == TYPE_BOX)
			{
				DrawBox(gimmicks[i].x, gimmicks[i].y, gimmicks[i].x + gimmicks[i].width, gimmicks[i].y + gimmicks[i].height, WHITE, TRUE);
			}
			else if (gimmicks[i].type == TYPE_HOLE)
			{
				DrawBox(gimmicks[i].x, gimmicks[i].y, gimmicks[i].x + gimmicks[i].width, gimmicks[i].y + gimmicks[i].height, BLACK, TRUE);
			}
			else if (gimmicks[i].type == TYPE_NEEDLE)
			{
				DrawTriangle(
					gimmicks[i].x + gimmicks[i].width / 2, gimmicks[i].y,
					gimmicks[i].x, gimmicks[i].y + gimmicks[i].height,
					gimmicks[i].x + gimmicks[i].width, gimmicks[i].y + gimmicks[i].height,
					WHITE, TRUE
				);
			}
			else if (gimmicks[i].type == TYPE_ITEM)
			{
				// 【追加】アイテム：白い円を描く
				int radius = gimmicks[i].width / 2;
				DrawCircle(gimmicks[i].x + radius, gimmicks[i].y + radius, radius, WHITE, TRUE);
			}
		}

		// 3. プレイヤーを描く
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