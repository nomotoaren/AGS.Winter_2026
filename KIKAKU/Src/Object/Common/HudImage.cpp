#include <cmath>
#include <algorithm>
#include <DxLib.h>
#include "HudDraw.h"
#include "HudImage.h"

namespace
{
	constexpr int HP_LAYERS = 5;

	// 枠の画像は、バーの外側に、この大きさだけはみ出して描く(基準解像度での値)
	constexpr float FRAME_PAD_X = 22.0f;
	constexpr float FRAME_PAD_Y = 8.0f;

	int hBack = -1;
	int hFill = -1;
	int hGloss = -1;
	int hFrame = -1;
	int hRingEnemy = -1;
	int hRingPlayer = -1;
	int hWingEnemy = -1;
	int hWingPlayer = -1;

	// 読み込み(読み込み済みなら、そのまま返す。消えていたら、読み直す)
	//   handle が -2 のものは「読めなかった」印。もう試さない(毎フレーム読みにいくと、ログが出続けて重くなる)
	int Load(int& handle, const char* path)
	{
		int w = 0;
		int h = 0;

		if (handle == -2)
		{
			return -1;
		}

		if (handle == -1 || GetGraphSize(handle, &w, &h) == -1)
		{
			handle = LoadGraph(path);

			if (handle == -1)
			{
				handle = -2;
				return -1;
			}
		}

		return handle;
	}

	int HpLayerOf(float v, float layerHp)
	{
		if (v <= 0.0f) { return 0; }

		int layer = (int)std::ceil(v / layerHp) - 1;
		if (layer < 0) { layer = 0; }
		if (layer > HP_LAYERS - 1) { layer = HP_LAYERS - 1; }
		return layer;
	}

	float HpLayerFrac(float v, int layer, float layerHp)
	{
		return std::clamp((v - layer * layerHp) / layerHp, 0.0f, 1.0f);
	}

	// 右端をそろえて、frac(0~1)の幅だけ描く。color で色を付ける
	void DrawRight(int handle, float x, float y, float w, float h, float frac, unsigned int color)
	{
		if (frac <= 0.0f)
		{
			return;
		}

		int iw = 0;
		int ih = 0;
		GetGraphSize(handle, &iw, &ih);

		const int sw = (int)(iw * frac);
		if (sw <= 0)
		{
			return;
		}

		int r = 255;
		int g = 255;
		int b = 255;
		GetColor2(color, &r, &g, &b);

		SetDrawBright(r, g, b);
		DrawRectExtendGraphF(x + w * (1.0f - frac), y, x + w, y + h,
			iw - sw, 0, sw, ih, handle, TRUE);
		SetDrawBright(255, 255, 255);
	}
}

int HudImage::DrawLayeredHp(float x, float y, float w, float h, float s,
	float hp, float delayedHp, float maxHp, bool flash)
{
	const int back = Load(hBack, "Data/Image/UI/hud_hp_back.png");
	const int fill = Load(hFill, "Data/Image/UI/hud_hp_fill.png");
	const int gloss = Load(hGloss, "Data/Image/UI/hud_hp_gloss.png");
	const int frame = Load(hFrame, "Data/Image/UI/hud_hp_frame.png");

	// 画像が足りないときは、今までの描き方にする
	if (back == -1 || fill == -1 || gloss == -1 || frame == -1)
	{
		return HudDraw::DrawLayeredHp(x, y, w, h, s, hp, delayedHp, maxHp,
			GetColor(165, 135, 70), 2.0f * s);
	}

	const float layerHp = maxHp / (float)HP_LAYERS;
	const int curL = HpLayerOf(hp, layerHp);
	const float frac = (hp <= 0.0f) ? 0.0f : HpLayerFrac(hp, curL, layerHp);

	// 1. 空の部分
	DrawExtendGraphF(x, y, x + w, y + h, back, TRUE);

	// 2. すぐ下の層(全幅で見えている)
	if (curL > 0)
	{
		DrawRight(fill, x, y, w, h, 1.0f, HudDraw::HpLayerColor(curL - 1));
	}

	// 3. ダメージで減った分(明るい赤が、遅れて縮む)
	if (delayedHp > hp)
	{
		const int dL = HpLayerOf(delayedHp, layerHp);
		const float dFrac = (dL == curL) ? HpLayerFrac(delayedHp, dL, layerHp) : 1.0f;

		if (dFrac > frac)
		{
			DrawRight(fill, x, y, w, h, dFrac, GetColor(255, 85, 70));
		}
	}

	// 4. 今の層と、光沢
	if (frac > 0.0f)
	{
		DrawRight(fill, x, y, w, h, frac, HudDraw::HpLayerColor(curL));
		DrawRight(gloss, x, y, w, h, frac, GetColor(255, 255, 255));
	}

	// 5. 枠(バーより少し大きく描く)
	const float padX = FRAME_PAD_X * s;
	const float padY = FRAME_PAD_Y * s;
	DrawExtendGraphF(x - padX, y - padY, x + w + padX, y + h + padY, frame, TRUE);

	// 被弾: 枠を一瞬光らせる
	if (flash)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, 150);
		DrawExtendGraphF(x - padX, y - padY, x + w + padX, y + h + padY, frame, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	return (hp <= 0.0f) ? 0 : curL + 1;
}

void HudImage::DrawRing(bool isEnemy, float cx, float cy, float r)
{
	const int ring = isEnemy
		? Load(hRingEnemy, "Data/Image/UI/hud_ring_enemy.png")
		: Load(hRingPlayer, "Data/Image/UI/hud_ring_player.png");

	if (ring == -1)
	{
		return;
	}

	// 画像の輪が、半径 r の位置に来るように、少し大きく描く
	const float d = r * 1.08f;
	DrawExtendGraphF(cx - d, cy - d, cx + d, cy + d, ring, TRUE);
}

bool HudImage::DrawWingFrame(bool isEnemy, float cx, float cy, float r, bool flash)
{
	const int wing = isEnemy
		? Load(hWingEnemy, "Data/Image/UI/hud_frame_enemy.png")
		: Load(hWingPlayer, "Data/Image/UI/hud_frame_player.png");

	if (wing == -1)
	{
		return false;
	}

	// 画像(480x480)は、輪の外側が中心から 160px の位置にある。それが半径 r に来るように大きさを決める
	const float half = r * (240.0f / 160.0f);

	DrawExtendGraphF(cx - half, cy - half, cx + half, cy + half, wing, TRUE);

	if (flash)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, 150);
		DrawExtendGraphF(cx - half, cy - half, cx + half, cy + half, wing, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	return true;
}
