#pragma once

// 画像を使ったHUDの描画(画像が無いときは、今までの描き方で描く)
//   画像は Data/Image/UI/ に置く
namespace HudImage
{
	// 5層の体力ゲージ(HudDraw::DrawLayeredHp の画像版)
	//   戻り値: 残りの層の数(「x3」と表示する用)
	//   flash が true のあいだ、枠が光る(被弾の合図)
	int DrawLayeredHp(float x, float y, float w, float h, float s,
		float hp, float delayedHp, float maxHp, bool flash);

	// 丸いアイコンの飾り枠(中心 cx,cy / 半径 r)
	void DrawRing(bool isEnemy, float cx, float cy, float r);

	// 羽つきの飾り枠(hud_frame_player.png / hud_frame_enemy.png)
	//   r = 輪の外側の半径。画像が無ければ false を返す(呼ぶ側で今までの輪を描く)
	//   flash が true のあいだ光る(被弾の合図)
	bool DrawWingFrame(bool isEnemy, float cx, float cy, float r, bool flash);

	// コマンド一覧の1行の帯
	enum class RowKind
	{
		NORMAL,		// 通常
		ACTIVE,		// 実行中(光る)
		DISABLED	// 今は使えない
	};

	//// 帯を描く(x,y,w,h = 見えている帯の大きさ。画像の余白ぶんは、中でふくらませる)
	//void DrawCommandRow(RowKind kind, float x, float y, float w, float h);

	//// コマンド一覧の見出し
	//void DrawCommandHeader(float x, float y, float w, float h);

	// ボタンの絵(例: "key_f" "pad_a" "pad_plus" "hold")。Data/Image/UI/icon_○○.png を読む
	// 高さ h にそろえた横幅を返す(画像が無いときは 0)
	float IconWidth(const char* name, float h);

	// 絵を描いて、描いた横幅を返す(x = 左端、cy = 縦の中心)
	float DrawIcon(const char* name, float x, float cy, float h);
}
