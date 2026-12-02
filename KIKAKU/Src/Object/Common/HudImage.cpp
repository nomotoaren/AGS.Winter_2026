#include <cmath>
#include <algorithm>
#include <map>
#include <string>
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
	int hRowNormal = -1;
	int hRowActive = -1;
	int hRowDisabled = -1;
	int hCmdHeader = -1;

	// 読み込み(読み込み済みなら、そのまま返す。消えていたら、読み直す)
	int Load(int& handle, const char* path)
	{
		int w = 0;
		int h = 0;

		if (handle == -1 || GetGraphSize(handle, &w, &h) == -1)
		{
			handle = LoadGraph(path);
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

void HudImage::DrawCommandRow(RowKind kind, float x, float y, float w, float h)
{
	int handle = -1;

	switch (kind)
	{
	case RowKind::ACTIVE:
		handle = Load(hRowActive, "Data/Image/UI/hud_cmd_row_active.png");
		break;
	case RowKind::DISABLED:
		handle = Load(hRowDisabled, "Data/Image/UI/hud_cmd_row_disabled.png");
		break;
	default:
		handle = Load(hRowNormal, "Data/Image/UI/hud_cmd_row_normal.png");
		break;
	}

	// 画像が無いときは、四角い帯にする
	if (handle == -1)
	{
		unsigned int color = GetColor(34, 40, 90);

		if (kind == RowKind::ACTIVE)
		{
			color = GetColor(250, 200, 60);
		}
		else if (kind == RowKind::DISABLED)
		{
			color = GetColor(70, 72, 84);
		}

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 200);
		DrawBoxAA(x, y, x + w, y + h, color, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		return;
	}

	// 画像(300x36)は、上下左右に6pxずつ余白(光る部分)がある。見えている帯が w x h になるよう広げて描く
	const float padX = w * (6.0f / 288.0f);
	const float padY = h * (6.0f / 24.0f);
	DrawExtendGraphF(x - padX, y - padY, x + w + padX, y + h + padY, handle, TRUE);
}

void HudImage::DrawCommandHeader(float x, float y, float w, float h)
{
	const int handle = Load(hCmdHeader, "Data/Image/UI/hud_cmd_header.png");

	if (handle == -1)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 190);
		DrawBoxAA(x, y, x + w, y + h, GetColor(12, 16, 30), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		return;
	}

	DrawExtendGraphF(x, y, x + w, y + h, handle, TRUE);
}

namespace
{
	// ボタンの絵の置き場(名前 -> ハンドル。見つからなければ -1)
	int LoadIcon(const char* name)
	{
		static std::map<std::string, int> cache;

		auto it = cache.find(name);
		if (it != cache.end())
		{
			return it->second;
		}

		const std::string path = std::string("Data/Image/UI/icon_") + name + ".png";
		const int handle = LoadGraph(path.c_str());
		cache[name] = handle;
		return handle;
	}
}

float HudImage::IconWidth(const char* name, float h)
{
	const int handle = LoadIcon(name);
	if (handle == -1)
	{
		return 0.0f;
	}

	int gw = 0;
	int gh = 0;
	GetGraphSize(handle, &gw, &gh);
	return h * (float)gw / (float)gh;
}

float HudImage::DrawIcon(const char* name, float x, float cy, float h)
{
	const int handle = LoadIcon(name);
	if (handle == -1)
	{
		return 0.0f;
	}

	const float w = IconWidth(name, h);
	DrawExtendGraphF(x, cy - h * 0.5f, x + w, cy + h * 0.5f, handle, TRUE);
	return w;
}
