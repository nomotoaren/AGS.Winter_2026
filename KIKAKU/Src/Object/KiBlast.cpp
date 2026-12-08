#include <cmath>
#include "../Manager/SceneManager.h"
#include "../Manager/EffekseerEffect.h"
#include "Player/definition/PlayerConfig.h"
#include "KiBlast.h"

namespace
{
	// 1フレームあたりの移動量に掛ける倍率
	//   (弾の速さは 144fps の1フレーム分で決めてあるので、60fps なら約2.4倍にして同じ速さにする)
	float FrameScale(void)
	{
		float s = SceneManager::GetInstance().GetFrameScale();

		// 処理落ちした1フレームで、飛びすぎないようにする
		if (s > 4.0f)
		{
			s = 4.0f;
		}

		return s;
	}
}

KiBlast::KiBlast(VECTOR pos, VECTOR dir, bool homing)
{
	pos_ = pos;
	dir_ = dir;
	homing_ = homing;

	speed_ = 25.0f;

	// 飛んでいる時間(秒)
	lifeTime_ = 1.25f;

	isDead_ = false;

	if (VSize(dir_) > 0.001f)
	{
		dir_ = VNorm(dir_);
	}

	// 撃った瞬間から、エフェクトを出す
	UpdateEffect();
}

KiBlast::~KiBlast(void)
{
	StopEffect();
}

void KiBlast::UpdateEffect(void)
{
	EffekseerEffect* fx = EffekseerEffect::GetInstance();
	if (fx == nullptr)
	{
		return;
	}

	fx->UpdateKiBullet(effectHandle_, pos_, dir_, PlayerConfig::KiShot::BULLET_EFFECT_SCALE);
}

void KiBlast::StopEffect(void)
{
	EffekseerEffect* fx = EffekseerEffect::GetInstance();
	if (fx == nullptr)
	{
		effectHandle_ = -1;
		return;
	}

	fx->StopKiBullet(effectHandle_);
}

void KiBlast::SetTarget(const VECTOR& targetPos, bool hasTarget)
{
	targetPos_ = targetPos;
	hasTarget_ = hasTarget;
}

// 向きを、目標の向きへ上限つきで曲げる
void KiBlast::SteerToTarget(float deltaTime)
{
	const VECTOR toTarget = VSub(targetPos_, pos_);
	const float dist = VSize(toTarget);

	if (dist < 0.001f)
	{
		return;
	}

	const VECTOR want = VScale(toTarget, 1.0f / dist);

	float dot = VDot(dir_, want);
	if (dot > 1.0f) { dot = 1.0f; }
	if (dot < -1.0f) { dot = -1.0f; }

	// 敵を追い越した(後ろに回った)ら、そのまま飛んでいく(周りを回り続けない)
	if (dot < 0.0f)
	{
		lostTarget_ = true;
		return;
	}

	const float angle = acosf(dot);
	const float maxStep = PlayerConfig::KiShot::HOMING_TURN_SPEED * deltaTime;

	if (angle <= maxStep)
	{
		dir_ = want;
		return;
	}

	// 上限の分だけ、目標の向きへ寄せる
	const float t = maxStep / angle;
	const VECTOR mixed = VAdd(dir_, VScale(VSub(want, dir_), t));

	if (VSize(mixed) > 0.001f)
	{
		dir_ = VNorm(mixed);
	}
}

void KiBlast::Update(void)
{
	if (isDead_)
	{
		return;
	}

	const float dt = SceneManager::GetInstance().GetDeltaTime();

	age_ += dt;

	if (homing_ && hasTarget_ && !lostTarget_ && age_ >= PlayerConfig::KiShot::HOMING_DELAY)
	{
		SteerToTarget(dt);
	}

	pos_ =
		VAdd(
			pos_,
			VScale(
				dir_,
				speed_ * FrameScale()
			)
		);

	lifeTime_ -= dt;

	if (lifeTime_ <= 0.0f)
	{
		isDead_ = true;
		StopEffect();
		return;
	}

	UpdateEffect();
}

// エフェクトが出ているときは、エフェクト側が描くので何もしない
//   (エフェクトが出せないときだけ、光の玉として描く)
//   ライティングを切る → 影がつかず黒っぽくならない
//   加算ブレンド      → 光って見える
//   Zバッファに書かない → 外側の光が後ろの物を四角く消さない
void KiBlast::Draw(void)const
{
	if (isDead_ || effectHandle_ != -1)
	{
		return;
	}

	SetUseLighting(FALSE);
	SetWriteZBuffer3D(FALSE);

	// 外側のぼんやりした光
	SetDrawBlendMode(DX_BLENDMODE_ADD, 90);
	DrawSphere3D(pos_, RADIUS * GLOW_SCALE, 16, GetColor(60, 140, 255), GetColor(0, 0, 0), TRUE);

	// 真ん中の光
	SetDrawBlendMode(DX_BLENDMODE_ADD, 220);
	DrawSphere3D(pos_, RADIUS, 16, GetColor(110, 200, 255), GetColor(0, 0, 0), TRUE);

	// いちばん明るい芯
	SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
	DrawSphere3D(pos_, RADIUS * 0.55f, 12, GetColor(230, 250, 255), GetColor(0, 0, 0), TRUE);

	// 元に戻す
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetWriteZBuffer3D(TRUE);
	SetUseLighting(TRUE);
}

bool KiBlast::IsDead(void) const
{
	return isDead_;
}

VECTOR KiBlast::GetPos(void) const
{
	return pos_;
}

void KiBlast::Hit(void)
{
	isDead_ = true;
	StopEffect();
}

// ---------------------------------------------------------------------------
// 発射位置
// ---------------------------------------------------------------------------
int KiBlast::FindRightHandFrame(int modelHandle)
{
	int frame = MV1SearchFrame(modelHandle, "mixamorig:RightHand");
	if (frame < 0)
	{
		// 変換で ':' が別の文字になっている場合の予備
		frame = MV1SearchFrame(modelHandle, "mixamorig_RightHand");
	}
	return frame;
}

VECTOR KiBlast::GetMuzzlePos(int modelHandle, const VECTOR& dir, float forward)
{
	const int frame = FindRightHandFrame(modelHandle);
	if (frame < 0)
	{
		return MV1GetPosition(modelHandle);
	}

	const VECTOR hand = MV1GetFramePosition(modelHandle, frame);

	if (VSize(dir) < 0.001f)
	{
		return hand;
	}

	return VAdd(hand, VScale(VNorm(dir), forward));
}

VECTOR KiBlast::GetAimDir(int modelHandle, const VECTOR& targetPos, bool hasTarget, const VECTOR& fallbackDir)
{
	if (hasTarget)
	{
		const int frame = FindRightHandFrame(modelHandle);
		const VECTOR from = (frame >= 0) ? MV1GetFramePosition(modelHandle, frame) : MV1GetPosition(modelHandle);
		const VECTOR to = VSub(targetPos, from);
		if (VSize(to) > 0.001f)
		{
			return VNorm(to);
		}
	}

	if (VSize(fallbackDir) > 0.001f)
	{
		return VNorm(fallbackDir);
	}
	return VGet(0.0f, 0.0f, 1.0f);
}
// ---------------------------------------------------------------------------
// 撃つアニメの連打処理
// ---------------------------------------------------------------------------
float KiBlast::OnShotPressed(bool isPlaying, float animTime, bool& queued, float& sinceLastPress, bool& fire)
{
	sinceLastPress = 0.0f;
	fire = false;

	// 1発目: 最初から再生 (腕が伸びきった時に OnShotUpdate が fire を返す)
	if (!isPlaying)
	{
		queued = false;
		return 0.0f;
	}

	// 2発目以降: 最初に戻さず、腕が伸びきった所(ANIM_FIRE)に戻す
	//   → 腕は上げたまま、反動の動きだけ繰り返す
	if (animTime >= ANIM_FIRE)
	{
		fire = true;
		return ANIM_FIRE;
	}

	// 腕を上げている途中 → 予約しておき、1発目の直後に撃つ
	queued = true;
	return animTime;
}

float KiBlast::OnShotUpdate(float prevTime, float animTime, float deltaTime, bool& queued, float& sinceLastPress, bool& fire)
{
	fire = false;
	sinceLastPress += deltaTime;

	// 腕が伸びきった瞬間 (1発目)
	if (prevTime < ANIM_FIRE && animTime >= ANIM_FIRE)
	{
		fire = true;
	}

	// 予約分: 1発目の少し後に撃つ
	if (queued && animTime >= ANIM_FIRE + 1.0f)
	{
		queued = false;
		fire = true;
		return ANIM_FIRE;
	}

	// 連打中は、腕を伸ばしたままの区間をループして腕を下ろさない
	if (animTime >= ANIM_LOOP_END && sinceLastPress < KEEP_SEC)
	{
		return ANIM_LOOP_BEGIN + fmodf(animTime - ANIM_LOOP_END, ANIM_LOOP_END - ANIM_LOOP_BEGIN);
	}

	return animTime;
}