#include <cmath>
#include "EnemyKiBlast.h"
#include "../../../Manager/EffekseerEffect.h"

namespace
{
	// 見た目の大きさ
	constexpr float kOuterScale = 1.0f;
	constexpr float kMidScale = 0.7f;
	constexpr float kCoreScale = 0.45f;
	constexpr float kTailOuterScale = 0.45f;
	constexpr float kTailInnerScale = 0.2f;
	constexpr float kTailLength = 7.0f;

	// ビッグバンの弾のエフェクトの大きさ(1.0 = エフェクトを作った大きさ)
	constexpr float kBigBangBallScale = 1.0f;
}

EnemyKiBlast::EnemyKiBlast(void)
	:
	pos_(VGet(0.0f, 0.0f, 0.0f)),
	dir_(VGet(0.0f, 0.0f, 1.0f)),
	speed_(0.0f),
	radius_(10.0f),
	life_(0.0f),
	time_(0.0f),
	isDead_(true),
	damage_(3)
{
}

void EnemyKiBlast::Kill(void)
{
	isDead_ = true;
	StopBigBangEffect();
}

void EnemyKiBlast::StopBigBangEffect(void)
{
	if (bigBangHandle_ != -1 && EffekseerEffect::GetInstance() != nullptr)
	{
		EffekseerEffect::GetInstance()->StopBigBangBall(bigBangHandle_);
	}

	bigBangHandle_ = -1;
}

void EnemyKiBlast::Init(const VECTOR& pos, const VECTOR& dir, float speed, float radius, float life)
{
	pos_ = pos;
	dir_ = (VSize(dir) > 0.001f) ? VNorm(dir) : VGet(0.0f, 0.0f, 1.0f);
	speed_ = speed;
	radius_ = radius;
	life_ = life;
	time_ = 0.0f;
	isDead_ = false;
}

void EnemyKiBlast::SetHoming(const VECTOR* target, float offsetY, float turnRate, float homingTime)
{
	homingTarget_ = target;
	homingOffsetY_ = offsetY;
	homingTurnRate_ = turnRate;
	homingTime_ = homingTime;
}

void EnemyKiBlast::SetFixedGoal(const VECTOR& point, float startDelay, float turnRate, float endTime)
{
	useFixedGoal_ = true;
	fixedGoal_ = point;
	homingDelay_ = startDelay;
	homingTurnRate_ = turnRate;
	homingTime_ = endTime;
}

bool EnemyKiBlast::HasReachedGoal(void) const
{
	if (!isExplodeType_)
	{
		return false;
	}

	const VECTOR toGoal = VSub(explodeGoal_, pos_);

	return VSize(toGoal) <= speed_ * 2.0f || VDot(toGoal, dir_) <= 0.0f;
}

void EnemyKiBlast::Update(float deltaTime)
{
	if (isDead_)
	{
		return;
	}

	time_ += deltaTime;

	// 時間だけ進める
	if (isFrozen_)
	{
		StopBigBangEffect();	// 止めている間は、エフェクトも消す(動いて見えないように)
		life_ += deltaTime;
		return;
	}

	if (time_ >= life_)
	{
		isDead_ = true;
		StopBigBangEffect();
		return;
	}

	// 追尾
	const bool homing = (homingTarget_ != nullptr || useFixedGoal_);

	if (homing && time_ >= homingDelay_ && time_ < homingTime_)
	{
		const VECTOR goal = useFixedGoal_
			? fixedGoal_
			: VAdd(*homingTarget_, VGet(0.0f, homingOffsetY_, 0.0f));
		const VECTOR toGoal = VSub(goal, pos_);

		if (VSize(toGoal) > 0.001f)
		{
			float rate = homingTurnRate_ * deltaTime;
			if (rate > 1.0f) { rate = 1.0f; }

			const VECTOR mixed = VAdd(dir_, VScale(VSub(VNorm(toGoal), dir_), rate));

			if (VSize(mixed) > 0.001f)
			{
				dir_ = VNorm(mixed);
			}
		}
	}

	// 速さはフレーム時間に合わせて直す
	pos_ = VAdd(pos_, VScale(dir_, speed_ * deltaTime * 60.0f));

	// ビッグバンの弾: エフェクトを弾に追従させる(出せなければ、Draw が球で代用する)
	if (isExplodeType_ && EffekseerEffect::GetInstance() != nullptr)
	{
		EffekseerEffect::GetInstance()->UpdateBigBangBall(
			bigBangHandle_, pos_, dir_, kBigBangBallScale);
	}
}

void EnemyKiBlast::Draw(void) const
{
	if (isDead_ || isFrozen_)
	{
		return;
	}

	if (isExplodeType_)
	{
		return;
	}

	// エフェクトが出ているときは、エフェクトに任せる
	if (bigBangHandle_ != -1)
	{
		return;
	}

	// 少しずつ大きさを変えて、エネルギーの塊に見せる
	const float wobble = 1.0f + 0.12f * sinf(time_ * 30.0f);

	SetUseLighting(FALSE);
	SetWriteZBuffer3D(FALSE);

	// 尾(進んできた方向へ伸びる光の筋)。速い弾ほど長くなる
	{
		const VECTOR tail = VSub(pos_, VScale(dir_, speed_ * kTailLength));

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 120);
		DrawCapsule3D(pos_, tail, radius_ * kTailOuterScale, 8, GetColor(230, 60, 255), GetColor(230, 60, 255), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 200);
		DrawCapsule3D(pos_, tail, radius_ * kTailInnerScale, 8, GetColor(255, 220, 255), GetColor(255, 220, 255), TRUE);
	}

	// 外側の光(半透明)
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
	DrawSphere3D(pos_, radius_ * kOuterScale * wobble, 16, GetColor(150, 30, 255), GetColor(150, 30, 255), TRUE);

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 230);
	DrawSphere3D(pos_, radius_ * kMidScale * wobble, 16, GetColor(210, 90, 255), GetColor(210, 90, 255), TRUE);

	// 芯
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawSphere3D(pos_, radius_ * kCoreScale, 16, GetColor(255, 255, 255), GetColor(255, 255, 255), TRUE);

	// 描画設定を元に戻す
	SetWriteZBuffer3D(TRUE);
	SetUseLighting(TRUE);
}