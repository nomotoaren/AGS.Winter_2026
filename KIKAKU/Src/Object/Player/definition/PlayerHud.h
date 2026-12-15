#pragma once
#include <map>
#include <string>
#include <vector>
#include <DxLib.h>

class Player;

// HUDの画像を読む道具(この HUD の中だけで使う)
//   画像は Data/Image/UI/ に置く。見つからないときは -1 を返すので、呼ぶ側でコード描画に切り替える
namespace PlayerHudImage
{
	inline constexpr const char* DIR = "Data/Image/UI/";

	// 読み込み(読み込み済みなら、そのまま返す。消えていたら、読み直す)
	//   読めなかったファイルは、もう試さない(毎フレーム読みにいくと、ログが出続けて重くなる)
	inline int Load(const char* file)
	{
		// 値が -1 のもの = 一度読んで、読めなかった。map に無いもの = まだ試していない
		static std::map<std::string, int> cache;

		const auto it = cache.find(file);

		if (it != cache.end())
		{
			int w = 0;
			int h = 0;

			if (it->second == -1 || GetGraphSize(it->second, &w, &h) != -1)
			{
				return it->second;
			}
		}

		const int handle = LoadGraph((std::string(DIR) + file).c_str());
		cache[file] = handle;
		return handle;
	}

	// 右端をそろえて、frac(0~1)の幅だけ描く。color で色を付ける(白い画像に色を掛ける)
	inline void DrawFill(int handle, float x, float y, float w, float h, float frac, unsigned int color)
	{
		int iw = 0;
		int ih = 0;
		GetGraphSize(handle, &iw, &ih);

		const int cut = (int)(iw * frac);
		if (frac <= 0.0f || cut <= 0)
		{
			return;
		}

		int r = 255;
		int g = 255;
		int b = 255;
		GetColor2(color, &r, &g, &b);

		SetDrawBright(r, g, b);
		DrawRectExtendGraphF(x + w * (1.0f - frac), y, x + w, y + h, iw - cut, 0, cut, ih, handle, TRUE);
		SetDrawBright(255, 255, 255);
	}

	// 細いゲージ(気 / ガード)。右から左へ減る。画像が無ければ false を返す
	inline bool DrawThinGauge(float x, float y, float w, float h, float s,
		float rate, unsigned int color, bool flash)
	{
		const int back = Load("hud_thin_back.png");
		const int fill = Load("hud_thin_fill.png");
		const int gloss = Load("hud_thin_gloss.png");
		const int frame = Load("hud_thin_frame.png");

		if (back == -1 || fill == -1 || gloss == -1 || frame == -1)
		{
			return false;
		}

		DrawExtendGraphF(x, y, x + w, y + h, back, TRUE);

		if (rate > 0.0f)
		{
			DrawFill(fill, x, y, w, h, rate, color);
			DrawFill(gloss, x, y, w, h, rate, GetColor(255, 255, 255));
		}

		// 枠はゲージより少し大きく描く(画像の中の窓がゲージに重なる)
		const float padX = 10.0f * s;
		const float padY = 4.0f * s;
		DrawExtendGraphF(x - padX, y - padY, x + w + padX, y + h + padY, frame, TRUE);

		if (flash)
		{
			SetDrawBlendMode(DX_BLENDMODE_ADD, 150);
			DrawExtendGraphF(x - padX, y - padY, x + w + padX, y + h + padY, frame, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}

		return true;
	}
}

// プレイヤーのHUD(ドラゴンボール カカロット風)
//   右下 : 名前 / HP / 気 / アイコン
//   右上 : バトル条件(敵のHPバーの下)
//   右中 : COMBO 表示
//   左下 : コマンド一覧
//   ダメージ数字は AddDamagePopup() で出す
// 使い方:
//   Init() を1回、毎フレーム Update(player)、3D描画のあとに Draw(player)
class PlayerHud
{
public:

	PlayerHud(void);
	~PlayerHud(void);

	void Init(void);
	void Update(const Player& player);
	void Draw(const Player& player);

	// 名前とアイコンに出す文字
	void SetName(const std::string& name);
	void SetIconText(const std::string& text);

	// 画面右上に出す「バトル条件」の文字
	void SetObjective(const std::string& text);

	// ダメージ数字を出す(worldPos = 3D空間の位置)
	void AddDamagePopup(const VECTOR& worldPos, int damage, bool critical = false);

private:

	static constexpr float BASE_WIDTH = 1500.0f;	// 基準にする画面の横幅
	static constexpr float COMBO_POP_TIME = 0.18f;	// コンボが増えた瞬間の演出の長さ

	struct DamagePopup
	{
		VECTOR pos;
		int value;
		float timer;
		bool critical;
	};

	void DrawObjective(void) const;
	void DrawCombo(void) const;
	void DrawCommandPanel(const Player& player) const;
	void DrawBattleHints(const Player& player) const;	// 追撃の案内・相殺勝負のゲージ
	void DrawGuardGauge(const Player& player, float x, float y, float w, float h, float s) const;
	void DrawDamagePopups(void) const;
	void UpdateCommandPage(void);		// コマンド一覧の入力機器


	// 作ったフォントを消す
	void DeleteFonts(void);

	int fontName_;
	int fontNum_;
	int fontIcon_;
	int fontSmall_;
	int fontCmd_;
	int fontCombo_;
	int fontDamage_;

	std::string name_;
	std::string iconText_;
	std::string objective_;

	float prevHp_;		// 前フレームのHP
	float delayedHp_;	// 遅れて減るバーのHP
	float delayWait_;	// 減り始めるまでの待ち時間
	float flashTimer_;	// 被弾フラッシュ
	float time_;		// ピンチ点滅用

	int shownCombo_;	// 表示中のコンボ数
	float comboHold_;	// コンボが終わったあと表示を残す時間
	float comboPop_;	// コンボが増えた瞬間の演出

	int palette_;		// コマンド一覧のパレット(0=通常 1=必殺技 2=フォーム)

	bool usePadIcons_ = false;		// true=パッドの絵 / false=キーの絵

	std::vector<DamagePopup> popups_;
};