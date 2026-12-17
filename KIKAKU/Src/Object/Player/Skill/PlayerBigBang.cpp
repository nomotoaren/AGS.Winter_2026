#include <cmath>
#include "../definition/PlayerConfig.h"
#include "../../../Manager/EffekseerEffect.h"
#include "../../../Audio/AudioManager.h"
#include "PlayerBigBang.h"

namespace cfg = PlayerConfig;

PlayerBigBang::PlayerBigBang(void)
	:
	state_(STATE::IDLE),
	timer_(0.0f),
	firedFlag_(false),
	ballAlive_(false),
	ballPos_(VGet(0.0f, 0.0f, 0.0f)),
	ballDir_(VGet(0.0f, 0.0f, 1.0f)),
	ballAge_(0.0f),
	ballFxHandle_(-1)
{
}

PlayerBigBang::~PlayerBigBang(void)
{
	StopEffect();
}

void PlayerBigBang::Start(void)
{
	state_ = STATE::CHARGE;
	timer_ = 0.0f;
	firedFlag_ = false;
}

void PlayerBigBang::Cancel(void)
{
	// 構えの途中なら、撃たずにやめる。撃ったあとなら、弾はそのまま飛ぶ
	state_ = STATE::IDLE;
	timer_ = 0.0f;
}

bool PlayerBigBang::ConsumeFired(void)
{
	const bool result = firedFlag_;
	firedFlag_ = false;
	return result;
}

float PlayerBigBang::BallRadius(void)
{
	return cfg::BigBang::RADIUS;
}

bool PlayerBigBang::HasBallExpired(void) const
{
	return ballAlive_ && ballAge_ >= cfg::BigBang::LIFE;
}

bool PlayerBigBang::Update(const Context& ctx)
{
	bool finished = false;

	if (state_ == STATE::CHARGE)
	{
		timer_ += ctx.deltaTime;

		if (timer_ >= cfg::BigBang::CHARGE_TIME)
		{
			Fire(ctx);

			state_ = STATE::END;
			timer_ = 0.0f;
		}
	}
	else if (state_ == STATE::END)
	{
		timer_ += ctx.deltaTime;

		if (timer_ >= cfg::BigBang::END_DELAY)
		{
			state_ = STATE::IDLE;
			timer_ = 0.0f;
			finished = true;
		}
	}

	UpdateBall(ctx);

	return finished;
}

void PlayerBigBang::Fire(const Context& ctx)
{
	// 撃つ位置: 胸のあたり、少し前
	const VECTOR origin = VAdd(
		VAdd(ctx.playerPos, VGet(0.0f, cfg::BigBang::HAND_HEIGHT, 0.0f)),
		VScale(ctx.forward, cfg::BigBang::FORWARD_OFFSET));

	// 狙う位置: ロックオンしている敵の中心。いなければ正面の先
	VECTOR aim = VAdd(origin, VScale(ctx.forward, cfg::BigBang::FORWARD_AIM_DIST));

	if (ctx.hasTarget)
	{
		aim = VAdd(ctx.targetPos, VGet(0.0f, cfg::KiShot::AIM_HEIGHT, 0.0f));
	}

	const VECTOR toAim = VSub(aim, origin);

	ballPos_ = origin;
	ballDir_ = (VSize(toAim) > 0.001f) ? VNorm(toAim) : ctx.forward;
	ballAge_ = 0.0f;
	ballAlive_ = true;
	ballFxHandle_ = -1;

	firedFlag_ = true;
}

void PlayerBigBang::UpdateBall(const Context& ctx)
{
	if (!ballAlive_)
	{
		return;
	}

	ballAge_ += ctx.deltaTime;

	// 時間切れ: その場で止めて、GameScene の爆発を待つ
	if (ballAge_ >= cfg::BigBang::LIFE)
	{
		return;
	}

	// 狙っている敵の方へ、少しずつ曲がる
	if (ctx.hasTarget && ballAge_ < cfg::BigBang::HOMING_TIME)
	{
		const VECTOR aim = VAdd(ctx.targetPos, VGet(0.0f, cfg::KiShot::AIM_HEIGHT, 0.0f));
		const VECTOR toAim = VSub(aim, ballPos_);

		if (VSize(toAim) > 0.001f)
		{
			float rate = cfg::BigBang::TURN * ctx.deltaTime;
			if (rate > 1.0f) { rate = 1.0f; }

			const VECTOR mixed = VAdd(ballDir_, VScale(VSub(VNorm(toAim), ballDir_), rate));

			if (VSize(mixed) > 0.001f)
			{
				ballDir_ = VNorm(mixed);
			}
		}
	}

	ballPos_ = VAdd(ballPos_, VScale(ballDir_, cfg::BigBang::SPEED * ctx.deltaTime));

	// 弾のエフェクトを、弾に追従させる
	if (EffekseerEffect::GetInstance() != nullptr)
	{
		EffekseerEffect::GetInstance()->UpdateBigBangBall(
			ballFxHandle_, ballPos_, ballDir_, cfg::BigBang::BALL_EFFECT_SCALE);
	}
}

void PlayerBigBang::Explode(void)
{
	if (!ballAlive_)
	{
		return;
	}

	StopEffect();

	if (EffekseerEffect::GetInstance() != nullptr)
	{
		EffekseerEffect::GetInstance()->PlayBigBangExplosion(
			ballPos_, cfg::BigBang::EXPLOSION_EFFECT_SCALE);

		if (AudioManager::GetInstance() != nullptr)
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_EXPLOSION);
		}
	}

	ballAlive_ = false;
}

void PlayerBigBang::StopEffect(void)
{
	if (ballFxHandle_ != -1 && EffekseerEffect::GetInstance() != nullptr)
	{
		EffekseerEffect::GetInstance()->StopBigBangBall(ballFxHandle_);
	}

	ballFxHandle_ = -1;
}