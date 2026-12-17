#include <string>
#include <cmath>
#include <cfloat>
#include <algorithm>
#include <filesystem>
#include "../../Application.h"
#include "../../Utility/AsoUtility.h"
#include "../../Utility/DamageCalc.h"
#include "../../Manager/InputManager.h"
#include "../../Manager/PadInput.h"
#include "../../Manager/SceneManager.h"
#include "../../Manager/ResourceManager.h"
#include "../../Manager/Camera/Camera.h"
#include "../Common/AnimationController.h"
#include "../Common/Capsule.h"
#include "../Common/Collider.h"
#include "../Planet.h"
#include "Player.h"
#include "definition/PlayerConfig.h"
#include "../../Manager/EffekseerEffect.h"
#include "Player_Internal.h"

namespace cfg = PlayerConfig;
using namespace PlayerInternal;

Player::Player(void)
	:
	animationController_(nullptr),
	state_(STATE::NONE),

	movePow_(AsoUtility::VECTOR_ZERO),
	movedPos_(AsoUtility::VECTOR_ZERO),
	knockBackPow_(AsoUtility::VECTOR_ZERO),
	isDamage_(false),
	damageTimer_(0.0f),

	playerRotY_(Quaternion()),

	jumpPow_(AsoUtility::VECTOR_ZERO),
	isJump_(false),
	stepJump_(0.0f),

	// 衝突チェック
	gravHitPosDown_(AsoUtility::VECTOR_ZERO),
	gravHitPosUp_(AsoUtility::VECTOR_ZERO),

	imgShadow_(-1),
	isRecording_(false),

	// 攻撃
	hasAttackTarget_(false),
	attackTargetPos_(AsoUtility::VECTOR_ZERO),
	canChase_(false),
	isAfterImage_(false),
	afterImageTimer_(0.0f),
	afterImageMatrix_({}),

	// 気溜め
	isCharging_(false),
	isChargeEnding_(false),
	ki_(0.0f),

	// 気弾
	isKiBlast_(false),
	isKiBlastShot_(false),
	kiBlastTimer_(0.0f),

	// ロックオン
	isLockOn_(false),
	lockOnPitch_(0.0f),

	// 回避
	isDodge_(false),
	dodgeTimer_(0.0f),
	dodgeDir_(AsoUtility::VECTOR_ZERO),

	hp_(MAX_HP),
	isDead_(false),

	attackEndTimer_(0.0f),
	attackBuffer_(0.0f),
	rightHandFrame_(-1),

	capsule_(nullptr),

	// 変身
	form_(FORM::BASE),
	nextForm_(FORM::BASE)
{
	// 状態ごとの初期処理を登録
	stateChanges_.emplace(STATE::NONE, std::bind(&Player::ChangeStateNone, this));
	stateChanges_.emplace(STATE::PLAY, std::bind(&Player::ChangeStatePlay, this));
}

Player::~Player(void)
{
}

void Player::Init(void)
{
	// モデル
	transform_.SetModel(resMng_.LoadModelDuplicate(ResourceManager::SRC::PLAYER));

	transform_.scl = { 1.5f, 1.5f, 1.5f };
	transform_.pos = { 0.0f, 1000.0f, 0.0f };
	transform_.quaRot = Quaternion();
	transform_.quaRotLocal =
		Quaternion::Euler({ 0.0f, AsoUtility::Deg2RadF(180.0f), 0.0f });
	transform_.Update();

	// アニメーション
	InitAnimation(kFormData[(int)FORM::BASE].animDir);

	// 手・腰・脚のフレーム
	InitFrames();

	// かめはめ波
	kamehame_.Init(transform_.pos);

	// カプセルコライダ
	capsule_ = std::make_unique<Capsule>(transform_);
	capsule_->SetLocalPosTop({ 0.0f, 110.0f, 0.0f });
	capsule_->SetLocalPosDown({ 0.0f, 30.0f, 0.0f });
	capsule_->SetRadius(20.0f);

	// 丸影
	imgShadow_ = resMng_.Load(ResourceManager::SRC::PLAYER_SHADOW).handleId_;

	// 変身後のモデルも一度読んでおき、通常の形態に戻す
	ApplyForm(FORM::SUPER);
	ApplyForm(FORM::BASE);

	// HUD
	hud_.Init();
	hud_.SetName("PLAYER");
	hud_.SetIconText("P");

	// 初期状態
	ChangeState(STATE::PLAY);
}

// playIdle: 最後に待機アニメを再生するか(変身の入れ替え中は、続きのアニメを呼び出し側が流すので false)
void Player::InitAnimation(const std::string& animDir, bool playIdle)
{
	const std::string basePath =
		Application::PATH_MODEL + kFormData[(int)FORM::BASE].animDir;
	const std::string path = Application::PATH_MODEL + animDir;

	animationController_ = std::make_unique<AnimationController>(transform_.modelId);

	// 形態のフォルダに無いアニメは、通常形態のものを使う
	auto add = [&](ANIM_TYPE type, const char* file, float speed)
		{
			std::string full = path + file;

			if (!std::filesystem::exists(full))
			{
				full = basePath + file;
			}

			animationController_->Add((int)type, full, speed);
		};

	// 待機モーション
	add(ANIM_TYPE::IDLE, "Idle.mv1", 20.0f);

	// 移動
	add(ANIM_TYPE::RUN, "Walk.mv1", 20.0f);
	add(ANIM_TYPE::FAST_RUN, "Running.mv1", 20.0f);
	add(ANIM_TYPE::LOCK_LEFT, "LSWalking.mv1", 20.0f);
	add(ANIM_TYPE::LOCK_RIGHT, "RSWalking.mv1", 20.0f);
	add(ANIM_TYPE::LOCK_LEFT_RUN, "LSRunning.mv1", 20.0f);
	add(ANIM_TYPE::LOCK_RIGHT_RUN, "RSRunning.mv1", 20.0f);
	add(ANIM_TYPE::LOCK_BACK, "Walking Back.mv1", 20.0f);
	add(ANIM_TYPE::LOCK_BACK_RUN, "Running Back.mv1", 20.0f);
	add(ANIM_TYPE::BOOST_CHASE, "Flying.mv1", 40.0f);

	// 攻撃 (速さは PlayerConfig の Attack::ANIM_SPEED で変える)
	add(ANIM_TYPE::ATTACK01, "Attack01.mv1", cfg::Attack::ANIM_SPEED);
	add(ANIM_TYPE::ATTACK02, "Attack02.mv1", cfg::Attack::ANIM_SPEED);
	add(ANIM_TYPE::ATTACK03, "Attack03.mv1", cfg::Attack::ANIM_SPEED);
	add(ANIM_TYPE::ATTACK04, "Attack04.mv1", cfg::Attack::ANIM_SPEED);
	add(ANIM_TYPE::ATTACK05, "Attack05.mv1", cfg::Attack::ANIM_SPEED);
	add(ANIM_TYPE::ATTACK06, "Attack06.mv1", cfg::Attack::ANIM_SPEED);
	add(ANIM_TYPE::ATTACK07, "Attack07.mv1", cfg::Attack::ANIM_SPEED);
	add(ANIM_TYPE::ATTACK08, "Attack08.mv1", cfg::Attack::ANIM_SPEED);

	// 気弾・かめはめ波・気溜め
	add(ANIM_TYPE::KI_BLAST, "KiBlast.mv1", cfg::KiShot::ANIM_SPEED);
	add(ANIM_TYPE::KAMEHAME, "Special.mv1", 40.0f);
	add(ANIM_TYPE::BARRAGE, "Special2.mv1", 40.0f);
	add(ANIM_TYPE::CHARGE, "pawer.mv1", 40.0f);
	add(ANIM_TYPE::TRANSFORM, "Transform.mv1", cfg::Transform::ANIM_SPEED);
	add(ANIM_TYPE::BIG_BANG, "BigBang.mv1", cfg::BigBang::ANIM_SPEED);

	// 回避(4方向)
	add(ANIM_TYPE::DODGE_LEFT, "DodgeLeft.mv1", cfg::Step::DODGE_ANIM_SPEED);
	add(ANIM_TYPE::DODGE_RIGHT, "DodgeRight.mv1", cfg::Step::DODGE_ANIM_SPEED);
	add(ANIM_TYPE::DODGE_FORWARD, "DodgeForward.mv1", cfg::Step::DODGE_ANIM_SPEED);
	add(ANIM_TYPE::DODGE_BACK, "DodgeBack.mv1", cfg::Step::DODGE_ANIM_SPEED);

	// ダメージ・ガード
	add(ANIM_TYPE::DAMAGE, "Damege.mv1", 60.0f);
	add(ANIM_TYPE::GUARD, "Block.mv1", 80.0f);
	add(ANIM_TYPE::GUARD_BURST, "pawer.mv1", 100.0f);
	add(ANIM_TYPE::GUARD_BREAK, "GuardBreak.mv1", 20.0f);

	// 初期アニメーション
	if (playIdle)
	{
		animationController_->Play((int)ANIM_TYPE::IDLE);
	}
}

// モデルのフレームを探し直す(モデルが変わったら呼ぶ)
void Player::InitFrames(void)
{
	kamehame_.SetModel(transform_.modelId);
	rightHandFrame_ = MV1SearchFrame(transform_.modelId, "mixamorig:RightHand");
	barrage_.SetModel(transform_.modelId);

	// (足のポーズは廃止したので InitLegFrames は呼ばない)
}

// 形態を切り替える(モデル、アニメ、フレームを作り直す)
//   playIdle: false にすると、待機アニメを再生しない(変身の入れ替え中に、アニメの続きをそのまま流すため)
void Player::ApplyForm(FORM form, bool playIdle)
{
	const FormData& data = kFormData[(int)form];

	// 古いモデルを参照しているアニメを先に消す
	animationController_.reset();

	const int oldModel = transform_.modelId;

	// 新しい形態のモデル
	const int newModel = resMng_.LoadModelDuplicate(data.model);
	transform_.SetModel(newModel);
	transform_.scl = { data.scale, data.scale, data.scale };
	transform_.quaRotLocal =
		Quaternion::Euler({ 0.0f, AsoUtility::Deg2RadF(180.0f), 0.0f });
	transform_.Update();

	// アニメーションとフレーム
	InitAnimation(data.animDir, playIdle);
	InitFrames();

	// 古いモデルの残像は消す
	boostAfterImages_.clear();
	isAfterImage_ = false;

	// 古いモデルを消す
	MV1DeleteModel(oldModel);

	form_ = form;
}

// 変身(H+G / L2+R2+□)
// 気が足りれば変身、変身中なら元に戻る
void Player::UpdateTransform(void)
{
	auto& ins = InputManager::GetInstance();

	// 変身を始める
	if (!formChange_.IsActive() &&
		!attack_.IsAttack() &&
		!kamehame_.IsActive() &&
		!isKiBlast_ &&
		!isCharging_ &&
		!isChargeEnding_ &&
		!boostChase_.IsActive() &&
		((ins.IsNew(KEY_INPUT_H) &&	// Hを押しながらG
			ins.IsTrgDown(KEY_INPUT_G)) ||
			PadInput::IsTransformTrg()))	// パッド
	{
		const FORM next = (form_ == FORM::BASE) ? FORM::SUPER : FORM::BASE;

		// 元に戻るときは気を消費しない
		if (next == FORM::BASE || UseKi(cfg::Transform::KI_COST))
		{
			nextForm_ = next;

			movePow_ = AsoUtility::VECTOR_ZERO;

			// 変身アニメを1回だけ流す(待機から、時間をかけてなめらかに構えへつなぐ)
			animationController_->ClearEndLoop();
			animationController_->Play((int)ANIM_TYPE::TRANSFORM, false,
				0.0f, cfg::Transform::ANIM_END_STEP, false, true,
				cfg::Transform::START_BLEND);

			formChange_.Start(next == FORM::SUPER, transform_.pos);
		}
	}

	if (!formChange_.IsActive())
	{
		return;
	}

	movePow_ = AsoUtility::VECTOR_ZERO;

	const PlayerTransform::Result result =
		formChange_.Update(scnMng_.GetDeltaTime(), transform_.pos, animationController_->IsEnd());

	// モーションの途中でモデルを差し替える
	if (result.swap)
	{
		// 待機アニメは再生しない(再生すると、次の Play が待機から混ざって、ポーズが飛ぶ)
		ApplyForm(nextForm_, false);

		// 差し替えたモデルで、変身アニメの続きを、混ぜずにそのまま流す
		animationController_->ClearEndLoop();
		animationController_->Play((int)ANIM_TYPE::TRANSFORM, false,
			result.step, cfg::Transform::ANIM_END_STEP, false, true,
			0.0f);

		// 変身するときだけ画面を揺らす
		if (formChange_.IsToSuper())
		{
			mainCamera.StartShake(0.3f, 6.0f);
		}
	}

	if (result.finished)
	{
		animationController_->Play((int)ANIM_TYPE::IDLE);
	}
}

bool Player::IsTransforming(void) const
{
	return formChange_.IsActive();
}

float Player::GetAttackRate(void) const
{
	return kFormData[(int)form_].attackRate * (heatUp_ ? cfg::HeatUp::ATTACK_RATE : 1.0f);
}

int Player::GetAttackDamage(int baseDamage) const
{
	// ジャスト回避のあとは、ダメージが上がる
	const float justRate = (justBuffTimer_ > 0.0f) ? cfg::JustDodge::DAMAGE_RATE : 1.0f;

	// ダメージの計算
	// クリティカル判定も同時に行う
	const DamageCalc::Result result =
		DamageCalc::Roll(baseDamage * GetAttackRate() * justRate);

	lastCritical_ = result.critical;
	return result.damage;
}

void Player::Update(void)
{
	// パッドの入力
	PadInput::Update();

	// HUD
	hud_.Update(*this);

	// 変身している間は、体のまわりにエフェクトを出し続ける
	EffekseerEffect::GetInstance()->UpdateBodySpark(
		VAdd(transform_.pos, VGet(0.0f, cfg::BodySpark::OFFSET_Y, 0.0f)),
		form_ == FORM::SUPER,
		cfg::BodySpark::SCALE);

	// 高速移動・高速接近のエフェクト(動いている向きに合わせる)
	{
		const bool boostFx =
			(cfg::BoostMove::ON_CHASE && boostChase_.IsActive()) ||
			(cfg::BoostMove::ON_RUN && isFastRun_) ||
			(cfg::BoostMove::ON_DODGE && isDodge_);

		if (VSize(movePow_) > 0.001f)
		{
			boostFxYaw_ = atan2f(movePow_.x, movePow_.z) +
				AsoUtility::Deg2RadF(cfg::BoostMove::YAW_OFFSET_DEG);
		}

		// 進む向きの単位ベクトル(YAW_OFFSET を除いた本来の進行方向)
		const float headYaw = boostFxYaw_ - AsoUtility::Deg2RadF(cfg::BoostMove::YAW_OFFSET_DEG);
		const VECTOR fxPos = VAdd(
			VAdd(transform_.pos, VGet(0.0f, cfg::BoostMove::OFFSET_Y, 0.0f)),
			VGet(sinf(headYaw) * cfg::BoostMove::FORWARD_OFFSET, 0.0f,
				cosf(headYaw) * cfg::BoostMove::FORWARD_OFFSET));

		EffekseerEffect::GetInstance()->UpdateBoostMove(
			fxPos, boostFxYaw_, boostFx, cfg::BoostMove::SCALE);
	}

	// テンション、ヒートアップ、追撃などのタイマー
	UpdateTensionTimers(scnMng_.GetDeltaTime());

	UpdateKnockBack();

	// ダメージ中は動けない
	if (UpdateDamage())
	{
		return;
	}

	// 状態ごとの更新
	stateUpdate_();

	// ロックオン中は、敵の方へ上下にも傾ける
//   攻撃中は傾けない。ただし8段目(叩き落とし)だけは、上から殴るので傾ける
	Quaternion logicRot = playerRotY_;
	const bool tiltInAttack =
		attack_.IsAttack() && GetCombo() == cfg::Attack::MAX_COMBO;

	if (isLockOn_ && hasAttackTarget_ && (!attack_.IsAttack() || tiltInAttack))
	{
		logicRot = playerRotY_.Mult(Quaternion::Euler({ lockOnPitch_, 0.0f, 0.0f }));
	}

	// 浮遊の見た目(傾き、上下ゆれ)
	UpdateFloatLean();
	ApplyVisualTransform(logicRot);

	animationController_->Update();

	CancelRootMotion();

	UpdateAfterImages();
}

// 敵と重ならないように位置をずらす
void Player::PushOut(const VECTOR& offset)
{
	transform_.pos = VAdd(transform_.pos, offset);

	// 見た目の位置も合わせる
	ApplyVisualTransform(transform_.quaRot);
}

// 回避の向きに合わせて 4方向の回避アニメを再生する
//   新しいステップが始まったフレームだけ Play する(連続ステップも拾う)。
//   回避が終わったら、いつもどおり移動・待機のアニメへ(AnimationController のクロスフェードでつながる)
void Player::UpdateDodgeAnim(void)
{
	if (!isDodge_)
	{
		dodgeAnimActive_ = false;
		dodgeAnimPrevTimer_ = dodgeTimer_;
		dodgeAnimPrevDir_ = dodgeDir_;
		return;
	}

	// 新しいステップか?
	//   ・回避していなかった → 回避になった
	//   ・回避のまま dodgeTimer_ が巻き戻った/向きが変わった(連続ステップ)
	bool newStep = !dodgeAnimActive_;
	if (!newStep)
	{
		if (fabsf(dodgeTimer_ - dodgeAnimPrevTimer_) > 0.1f)
		{
			newStep = true;
		}
		if (VSize(VSub(dodgeDir_, dodgeAnimPrevDir_)) > 0.3f)
		{
			newStep = true;
		}
	}
	dodgeAnimPrevTimer_ = dodgeTimer_;
	dodgeAnimPrevDir_ = dodgeDir_;

	if (!newStep)
	{
		return;
	}

	const ANIM_TYPE type = SelectDodgeAnim();

	// 同じ向きの回避が続くときは、構え(0F)に一瞬戻らないよう初動から再生し直す
	const bool same = (animationController_->GetPlayType() == (int)type);
	const float start = same ? cfg::Step::DODGE_CHAIN_STEP : 0.0f;

	animationController_->ClearEndLoop();
	animationController_->Play((int)type, false, start, -1.0f, false, true);

	dodgeAnimActive_ = true;
}

Player::ANIM_TYPE Player::SelectDodgeAnim(void) const
{
	// キャラの正面と右(水平)
	VECTOR fwd = playerRotY_.GetForward();
	fwd.y = 0.0f;
	if (VSize(fwd) < 0.0001f)
	{
		fwd = VGet(0.0f, 0.0f, 1.0f);
	}
	fwd = VNorm(fwd);
	const VECTOR right = VNorm(VCross(VGet(0.0f, 1.0f, 0.0f), fwd));

	VECTOR dir = dodgeDir_;
	dir.y = 0.0f;
	if (VSize(dir) < 0.0001f)
	{
		return ANIM_TYPE::DODGE_BACK;		// 向きが無いときは後ろへ下がる
	}
	dir = VNorm(dir);

	const float side = VDot(dir, right);	// +: 右へ
	const float front = VDot(dir, fwd);		// +: 前へ

	if (fabsf(side) >= fabsf(front))
	{
		bool toRight = (side > 0.0f);
		if (cfg::Step::DODGE_SWAP_LR)
		{
			toRight = !toRight;
		}
		return toRight ? ANIM_TYPE::DODGE_RIGHT : ANIM_TYPE::DODGE_LEFT;
	}

	return (front > 0.0f) ? ANIM_TYPE::DODGE_FORWARD : ANIM_TYPE::DODGE_BACK;
}

void Player::UpdateKnockBack(void)
{
	if (VSize(knockBackPow_) > Constants::KnockBackThreshold)
	{
		const float fs = FrameScale();

		transform_.pos = VAdd(transform_.pos, VScale(knockBackPow_, fs));

		// 地面より下には行かない
		if (transform_.pos.y < Constants::MinHeight)
		{
			transform_.pos.y = Constants::MinHeight;
			knockBackPow_.y = 0.0f;
		}

		knockBackPow_ = VScale(knockBackPow_, powf(Constants::KnockBackDamping, fs));
	}
	else
	{
		knockBackPow_ = AsoUtility::VECTOR_ZERO;
	}
}

bool Player::UpdateDamage(void)
{
	if (!isDamage_)
	{
		return false;
	}

	damageTimer_ -= SceneManager::GetInstance().GetDeltaTime();

	if (damageTimer_ <= 0.0f)
	{
		damageTimer_ = 0.0f;
		isDamage_ = false;

		animationController_->Play((int)ANIM_TYPE::IDLE);
		return false;
	}

	// ダメージ中も浮遊の見た目は続ける
	UpdateFloatLean();
	ApplyVisualTransform(damageRot_);
	animationController_->Update();

	return true;
}

void Player::ChangeState(STATE state)
{
	state_ = state;

	// 状態ごとの初期処理
	stateChanges_[state_]();
}

void Player::ChangeStateNone(void)
{
	stateUpdate_ = std::bind(&Player::UpdateNone, this);
}

void Player::ChangeStatePlay(void)
{
	stateUpdate_ = std::bind(&Player::UpdatePlay, this);
}

void Player::UpdateNone(void)
{
}

void Player::UpdatePlay(void)
{
	attack_.BeginFrame();

	// 走りは、ProcessMove で動いたフレームだけ true にする
	isFastRun_ = false;

	UpdateGuard();

	// ガード、ガードブレイク、バースト中は動けない
	if (guard_.IsBusy())
	{
		movePow_ = AsoUtility::VECTOR_ZERO;
		return;
	}

	// 変身
	UpdateTransform();

	// 変身中はほかの処理をできないようにする
	if (formChange_.IsActive())
	{
		Collision();
		return;
	}

	// ヒートアップ
	UpdateHeatUp();

	// ヒートアップ発動の演出中は動けない
	if (heatActivate_ > 0.0f)
	{
		movePow_ = AsoUtility::VECTOR_ZERO;
		Collision();
		return;
	}

	UpdateBarrage();
	UpdateBigBang();

	// 連続気弾・ビッグバン中は、ほかの行動をすべて受け付けない
	if (barrage_.IsActive() || bigBang_.IsActive())
	{
		movePow_ = AsoUtility::VECTOR_ZERO;
		jumpPow_ = AsoUtility::VECTOR_ZERO;
		Collision();
		transform_.quaRot = playerRotY_;
		return;
	}

	// 気溜め
	UpdateKiCharge();

	// 気溜め中は他のことをしない
	if (isCharging_ || isChargeEnding_)
	{
		return;
	}

	UpdateKiBlast();
	UpdateAttack();
	UpdateKamehame();
	UpdateBoostChase();
	UpdateDodge();
	UpdateDodgeAnim();

	if (!boostChase_.IsActive() && !isDodge_)
	{
		ProcessMove();
	}

	// 追撃
	UpdateAttackChase();

	jumpPow_ = AsoUtility::VECTOR_ZERO;

	Collision();

	transform_.quaRot = playerRotY_;
}

// 攻撃判定
bool Player::IsAttack(void) const
{
	return attack_.IsAttack();
}

bool Player::IsAttackHitTiming(void) const { return attack_.IsHitTiming(); }

bool Player::HasAttackHit(void) const { return attack_.HasHit(); }

void Player::SetAttackHit(void) { attack_.SetHit(); }

VECTOR Player::GetForward(void) const
{
	return playerRotY_.GetForward();
}

bool Player::IsDead(void) const { return isDead_; }

int Player::GetHp(void) const { return hp_; }

int Player::GetCombo(void) const { return attack_.GetCombo(); }

bool Player::IsRecording(void) const { return isRecording_; }

void Player::StopRecord(void) { isRecording_ = false; }

void Player::SetLockOn(bool lockOn) { isLockOn_ = lockOn; }

bool Player::IsLockOn(void) const { return isLockOn_; }

void Player::SetAttackTarget(VECTOR pos)
{
	hasAttackTarget_ = true;
	attackTargetPos_ = pos;
}

void Player::ClearAttackTarget(void)
{
	hasAttackTarget_ = false;
}

void Player::SetCanChase(bool canChase) { canChase_ = canChase; }

bool Player::CanChase(void) const { return canChase_; }

bool Player::UseKi(float amount)
{
	// ヒートアップ中は気を使わない
	if (heatUp_)
	{
		return true;
	}

	if (ki_ < amount)
	{
		return false;
	}

	ki_ -= amount;
	return true;
}

// 衝突判定に使うコライダ
void Player::AddCollider(std::weak_ptr<Collider> collider)
{
	colliders_.push_back(collider);
}

void Player::ClearCollider(void)
{
	colliders_.clear();
}

const Capsule& Player::GetCapsule(void) const
{
	return *capsule_;
}