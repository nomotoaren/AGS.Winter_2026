#include <cstring>
#include <string>
#include <DxLib.h>
#include "../Player.h"
#include "PlayerConfig.h"
#include "../../Common/HudDraw.h"
#include "PlayerHud.h"

using HudDraw::DrawStringRight;
using PlayerHudImage::Load;

namespace
{
	// 左下のコマンド一覧
	constexpr float CMD_LEFT = 40.0f;
	constexpr float CMD_BOTTOM = 40.0f;
	constexpr float CMD_WIDTH = 360.0f;		// 帯の見えている幅
	constexpr float CMD_ROW_H = 38.0f;		// 帯の見えている高さ
	constexpr float CMD_ROW_GAP = 14.0f;	// 帯と帯のあいだ(画像の光る余白ぶんを含む)
	constexpr float CMD_HEADER_H = 28.0f;
	constexpr float CMD_HEADER_GAP = 10.0f;
	constexpr int CMD_ROWS = 4;				// 行数(枠の高さの基準)

	// コマンド一覧の帯
	enum class RowKind
	{
		NORMAL,		// 通常
		ACTIVE,		// 実行中(光る)
		DISABLED	// 今は使えない
	};

	// 帯を描く(x,y,w,h = 見えている帯の大きさ。画像の光る余白ぶんは、中でふくらませる)
	void DrawRow(RowKind kind, float x, float y, float w, float h)
	{
		const char* file = "hud_cmd_row_normal.png";
		unsigned int color = GetColor(34, 40, 90);

		if (kind == RowKind::ACTIVE)
		{
			file = "hud_cmd_row_active.png";
			color = GetColor(250, 200, 60);
		}
		else if (kind == RowKind::DISABLED)
		{
			file = "hud_cmd_row_disabled.png";
			color = GetColor(70, 72, 84);
		}

		const int handle = Load(file);

		// 画像が無いときは、四角い帯にする
		if (handle == -1)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 200);
			DrawBoxAA(x, y, x + w, y + h, color, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			return;
		}

		// 画像(300x36)は、上下左右に6pxずつ余白(光る部分)がある。見えている帯(288x24)が w x h になるよう広げる
		const float padX = w * (6.0f / 288.0f);
		const float padY = h * (6.0f / 24.0f);
		DrawExtendGraphF(x - padX, y - padY, x + w + padX, y + h + padY, handle, TRUE);
	}

	// 見出しの背景
	void DrawHeader(float x, float y, float w, float h)
	{
		const int handle = Load("hud_cmd_header.png");

		if (handle == -1)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 190);
			DrawBoxAA(x, y, x + w, y + h, GetColor(12, 16, 30), TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			return;
		}

		DrawExtendGraphF(x, y, x + w, y + h, handle, TRUE);
	}

	// ボタンの絵(例: "key_f" "pad_a" "pad_plus" "hold")。Data/Image/UI/icon_○○.png
	// 高さ h にそろえた横幅を返す(画像が無いときは 0)
	float IconWidth(const char* name, float h)
	{
		const int handle = Load((std::string("icon_") + name + ".png").c_str());
		if (handle == -1)
		{
			return 0.0f;
		}

		int gw = 0;
		int gh = 0;
		GetGraphSize(handle, &gw, &gh);
		return h * (float)gw / (float)gh;
	}

	// 絵を描いて、描いた横幅を返す(x = 左端、cy = 縦の中心)
	float DrawIcon(const char* name, float x, float cy, float h)
	{
		const int handle = Load((std::string("icon_") + name + ".png").c_str());
		if (handle == -1)
		{
			return 0.0f;
		}

		const float w = IconWidth(name, h);
		DrawExtendGraphF(x, cy - h * 0.5f, x + w, cy + h * 0.5f, handle, TRUE);
		return w;
	}

	// 文字を縦の中心 cy にそろえて描く
	void DrawTextCenter(float x, float cy, const char* text, unsigned int color, int font, float s, float nudge = 0.0f)
	{
		const float size = (float)GetFontSizeToHandle(font);
		DrawStringToHandle((int)x, (int)(cy - size * 0.5f + nudge * s), text, color, font);
	}
}

// 使っている入力機器(最後に触った方の絵を出す)
void PlayerHud::UpdateCommandPage(void)
{
	const int padState = (GetJoypadNum() > 0) ? GetJoypadInputState(DX_INPUT_PAD1) : 0;

	if (padState != 0)
	{
		usePadIcons_ = true;
	}
	else if (CheckHitKeyAll(DX_CHECKINPUT_KEY) != 0)
	{
		usePadIcons_ = false;
	}
}

// 左下のコマンド一覧(最低限の4つだけ。必殺技とフォームは、見出しの案内から押している間に切り替わる)
void PlayerHud::DrawCommandPanel(const Player& player) const
{
	int sw = 0;
	int sh = 0;
	GetDrawScreenSize(&sw, &sh);
	const float s = sw / BASE_WIDTH;

	const bool isSuper = (player.GetForm() == Player::FORM::SUPER);
	const float ki = player.GetKi();

	struct Command
	{
		const char* key;		// キーボードの絵の名前
		const char* pad[4];		// パッドの絵の名前(pad_plus でつなぐ)
		int padCount;
		bool hold;				// 長押しか
		const char* name;
		bool enabled;			// 今使えるか
		bool active;			// 今実行中か
	};

	// 通常
	const Command pageBasic[] =
	{
		{ "key_f",     { "pad_x" },  1, false, "攻撃",     true, player.IsAttack() },
		{ "key_u",     { "pad_b" },  1, false, "気弾",     true, false },
		{ "key_space", { "pad_ls" }, 1, false, "高速接近", true, false },
		{ "key_j",     { "pad_a" },  1, false, "回避",     true, player.IsDodging() },
	};

	// 必殺技パレット(TAB / LB を押している間)
	const Command pageSpecial[] =
	{
		{ "key_r", { "pad_x" }, 1, false, "かめはめ波",
			ki >= Player::KAMEHAME_KI_COST, player.IsKamehame() },
		{ "key_u", { "pad_b" }, 1, false, "連続気弾",
			ki >= PlayerConfig::Barrage::KI_COST, player.IsBarrageActive() },
		{ "key_i", { "pad_y" }, 1, false, "ビッグバン",
			ki >= PlayerConfig::BigBang::KI_COST, player.IsBigBangActive() },
	};

	// フォームチェンジパレット(H / LT+RT を押している間)
	const Command pageForm[] =
	{
		{ "key_g", { "pad_x" }, 1, false,
			isSuper ? "元に戻る" : "変身",
			isSuper || ki >= PlayerConfig::Transform::KI_COST, player.IsTransforming() },
	};

	const Command* commands = pageBasic;
	int count = (int)(sizeof(pageBasic) / sizeof(pageBasic[0]));
	const char* title = "コマンド";
	unsigned int titleColor = GetColor(255, 255, 255);
	const bool isPalette = (palette_ != 0);

	if (palette_ == 2)
	{
		commands = pageForm;
		count = (int)(sizeof(pageForm) / sizeof(pageForm[0]));
		title = "フォーム";
		titleColor = GetColor(150, 225, 255);
	}
	else if (palette_ == 1)
	{
		commands = pageSpecial;
		count = (int)(sizeof(pageSpecial) / sizeof(pageSpecial[0]));
		title = "必殺技";
		titleColor = GetColor(255, 235, 120);
	}

	const float rowH = CMD_ROW_H * s;
	const float rowStep = (CMD_ROW_H + CMD_ROW_GAP) * s;
	const float headerH = CMD_HEADER_H * s;
	const float w = CMD_WIDTH * s;
	const float h = headerH + CMD_HEADER_GAP * s + rowStep * (float)CMD_ROWS;	// 高さはパレットによらず固定
	const float x = CMD_LEFT * s;
	const float y = sh - CMD_BOTTOM * s - h;

	// ---- 見出し ----
	{
		DrawHeader(x, y, w, headerH);

		const int ty = (int)(y + headerH * 0.5f - 10.0f * s);
		if (isPalette)
		{
			DrawTextCenter(x + 18.0f * s, y + headerH * 0.5f, title, titleColor, fontSmall_, s);
			DrawStringRight((int)(x + w - 12.0f * s), ty, "押している間",
				GetColor(255, 210, 90), fontCmd_);
		}
		else
		{
			// 通常のときは、パレットを開くボタンの案内(「必殺技 [TAB]」「フォーム [H]」)
			const float hy = y + headerH * 0.5f;
			const float hIcon = headerH - 6.0f * s;
			const float hGap = 4.0f * s;
			float hx = x + 18.0f * s;

			auto hint = [&](const char* key, const char* const* pad, int padCount, const char* label)
				{
					if (!usePadIcons_)
					{
						hx += DrawIcon(key, hx, hy, hIcon);
					}
					else
					{
						for (int k = 0; k < padCount; k++)
						{
							if (k > 0) { hx += hGap; }
							hx += DrawIcon(pad[k], hx, hy, hIcon);
						}
					}

					hx += hGap * 2.0f;
					DrawTextCenter(hx, hy, label, GetColor(255, 235, 150), fontCmd_, s);
					hx += GetDrawStringWidthToHandle(label, (int)std::strlen(label), fontCmd_) + 18.0f * s;
				};

			const char* const specialPad[] = { "pad_lb" };
			const char* const formPad[] = { "pad_lt", "pad_plus", "pad_rt" };

			hint("key_tab", specialPad, 1, "必殺技");
			hint("key_h", formPad, 3, "フォーム");
		}
	}

	// ---- 列をそろえる(ボタン表示 / 名前の位置を全行で同じにする) ----
	const float iconH = rowH - 4.0f * s;
	const float gap = 4.0f * s;

	// 1行ぶんの、ボタンの絵の横幅(長押しの札は含めない)
	auto calcInputW = [&](const Command& c) -> float
		{
			if (!usePadIcons_)
			{
				return IconWidth(c.key, iconH);
			}

			float inner = 0.0f;

			for (int k = 0; k < c.padCount; k++)
			{
				inner += IconWidth(c.pad[k], iconH);
				if (k > 0) { inner += gap; }
			}

			return inner;
		};

	const float holdW = IconWidth("hold", iconH);

	float maxInputW = 0.0f;
	for (int i = 0; i < count; i++)
	{
		const float iw = calcInputW(commands[i]) + (commands[i].hold ? gap + holdW : 0.0f);
		if (iw > maxInputW) { maxInputW = iw; }
	}

	const float inputX = x + 20.0f * s;
	const float nameX = inputX + maxInputW + 16.0f * s;

	// ---- 各行 ----
	for (int i = 0; i < count; i++)
	{
		const Command& cmd = commands[i];

		const float ry = y + headerH + CMD_HEADER_GAP * s + rowStep * (float)i + 2.0f * s;

		RowKind kind = RowKind::NORMAL;

		if (cmd.active)
		{
			kind = RowKind::ACTIVE;
		}
		else if (!cmd.enabled)
		{
			kind = RowKind::DISABLED;
		}

		DrawRow(kind, x, ry, w, rowH);

		const float cy = ry + rowH * 0.5f;
		float ix = inputX;

		if (!usePadIcons_)
		{
			ix += DrawIcon(cmd.key, ix, cy, iconH);
		}
		else
		{
			for (int k = 0; k < cmd.padCount; k++)
			{
				if (k > 0) { ix += gap; }
				ix += DrawIcon(cmd.pad[k], ix, cy, iconH);
			}
		}

		if (cmd.hold)
		{
			DrawIcon("hold", ix + gap, cy, iconH);
		}

		DrawTextCenter(nameX, cy, cmd.name,
			cmd.enabled ? GetColor(255, 255, 255) : GetColor(170, 172, 182), fontCmd_, s);			
	}
}
