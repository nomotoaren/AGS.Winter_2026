#include <cstdio>
#include <cstring>
#include <DxLib.h>
#include "../../Common/HudDraw.h"
#include "PlayerHud.h"

using HudDraw::DrawStringRight;
using PlayerHudImage::Load;

namespace
{
	// コンボ表示の画像
	//   hud_combo_label.png  : 「COMBO」の板(240x56。外側に光る余白あり)
	//   hud_combo_digits.png : 数字の0~9を横に並べた絵(1つ 120x160 × 10個 = 1200x160)
	constexpr int LABEL_IMG_W = 240;
	constexpr int LABEL_IMG_H = 56;
	constexpr int DIGIT_IMG_W = 120;
	constexpr int DIGIT_IMG_H = 160;

	// 画面上の大きさ(基準の幅 1500px のとき)
	constexpr float LABEL_DRAW_W = 200.0f;		// 板の幅
	constexpr float DIGIT_DRAW_H = 130.0f;		// 数字1つぶんの絵の高さ
	constexpr float DIGIT_ADVANCE = 96.0f;		// 数字1つぶんの送り幅(絵の幅 120 のうち、字が使う分)
	constexpr float LABEL_TO_DIGIT = 40.0f;		// 板の上端から、数字の絵の上端まで
	constexpr float POP_SCALE = 0.22f;			// 増えた瞬間にふくらむ割合
}

// 右中のコンボ表示(画像)
//   画像が読めなかったときは、文字で描く
void PlayerHud::DrawCombo(void) const
{
	if (shownCombo_ <= 0 || comboHold_ <= 0.0f)
	{
		return;
	}

	int sw = 0;
	int sh = 0;
	GetDrawScreenSize(&sw, &sh);
	const float s = sw / BASE_WIDTH;

	// 終わりかけは薄くする
	float alpha = 1.0f;

	if (comboHold_ < 0.4f)
	{
		alpha = comboHold_ / 0.4f;
	}

	// 増えた瞬間は少し跳ねる
	const float pop = (comboPop_ > 0.0f) ? (comboPop_ / COMBO_POP_TIME) : 0.0f;

	const int right = (int)(sw - 80.0f * s);
	const int baseY = (int)(sh * 0.46f - pop * 14.0f * s);

	char buf[16];
	std::snprintf(buf, sizeof(buf), "%d", shownCombo_);

	const int label = Load("hud_combo_label.png");
	const int digits = Load("hud_combo_digits.png");

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)(255.0f * alpha));

	// 画像が無いときは、いままでの文字
	if (label == -1 || digits == -1)
	{
		DrawStringRight(right, baseY, "COMBO", GetColor(255, 170, 40), fontSmall_);
		DrawStringRight(right, (int)(baseY + 20.0f * s), buf, GetColor(255, 255, 255), fontCombo_);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		return;
	}

	// 板(右端をそろえる)
	const float labelW = LABEL_DRAW_W * s;
	const float labelH = labelW * LABEL_IMG_H / LABEL_IMG_W;
	const float labelY = (float)baseY;

	DrawExtendGraphF((float)right - labelW, labelY, (float)right, labelY + labelH, label, TRUE);

	// 数字(右端をそろえ、下を基準にふくらむ)
	const float k = DIGIT_DRAW_H * s / DIGIT_IMG_H * (1.0f + POP_SCALE * pop);
	const float cellW = DIGIT_IMG_W * k;
	const float cellH = DIGIT_IMG_H * k;
	const float advance = DIGIT_ADVANCE * k;
	const int count = (int)std::strlen(buf);

	const float bottom = labelY + (LABEL_TO_DIGIT + DIGIT_DRAW_H) * s;
	const float top = bottom - cellH;
	const float left = (float)right - ((count - 1) * advance + cellW);

	for (int i = 0; i < count; i++)
	{
		const int d = buf[i] - '0';
		const float x = left + advance * i;

		DrawRectExtendGraphF(x, top, x + cellW, bottom,
			d * DIGIT_IMG_W, 0, DIGIT_IMG_W, DIGIT_IMG_H, digits, TRUE);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
