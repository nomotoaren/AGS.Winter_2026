#pragma once
#include <string>
#include <memory>
#include <vector>
#include <map>
#include <functional>
#include <DxLib.h>
#include "../ActorBase.h"
#include "../Common/FloatLegPose.h"
#include "../KiBlast.h"
#include "definition/PlayerHud.h"
#include "definition/PlayerConfig.h"
#include "Skill/PlayerKamehameha.h"
#include "Skill/PlayerBigBang.h"
#include "PlayerTransform.h"
#include "Skill/PlayerBoostChase.h"
#include "Skill/PlayerGuard.h"
#include "Skill/PlayerAttack.h"
#include "Skill/PlayerFinishBlast.h"
#include "Skill/PlayerBarrage.h"
#include "../../Manager/ResourceManager.h"

class AnimationController;
class Collider;
class Capsule;

class Player : public ActorBase
{
public:

	// スピード
	static constexpr float SPEED_MOVE = 4.0f;
	static constexpr float SPEED_RUN = 8.0f;

	// SHIFTで記録する時間
	static constexpr int SHIFT_RECORD_FRAME = 300;

	// 回転完了までの時間
	static constexpr float TIME_ROT = 1.0f;

	// ジャンプ力
	static constexpr float POW_JUMP = 35.0f;

	// ジャンプ受付時間
	static constexpr float TIME_JUMP_IN = 0.5f;

	static constexpr int ATTACK_DAMAGE = 1;

	// 最大HP(HUDの表示にも使う)
	static constexpr int MAX_HP = 10000;

	static constexpr float ATTACK_END_WAIT = 0.15f;

	// かめはめ波の発射までの時間
	static constexpr float KAMEHAME_SHOT_TIME = PlayerConfig::Kamehame::SHOT_TIME;
	static constexpr float KAMEHAME_END_TIME = PlayerConfig::Kamehame::END_TIME;
	static constexpr float KAMEHAME_BEAM_LENGTH = PlayerConfig::Kamehame::BEAM_LENGTH;
	static constexpr float KAMEHAME_BEAM_RADIUS = PlayerConfig::Kamehame::BEAM_RADIUS;
	static constexpr float KAMEHAME_TRANSITION_TIME = PlayerConfig::Kamehame::TRANSITION_TIME;

	// 気
	static constexpr float MAX_KI = 100.0f;
	static constexpr float KI_CHARGE_SPEED = 20.0f;
	static constexpr float KAMEHAME_KI_COST = PlayerConfig::Kamehame::KI_COST;

	// 状態
	enum class STATE
	{
		NONE,
		PLAY,
		WARP_RESERVE,
		WARP_MOVE,
		DEAD,
		VICTORY,
		END
	};

	// 形態
	enum class FORM
	{
		BASE,
		SUPER,
		MAX
	};

	// 形態ごとのデータ
	struct FormData
	{
		ResourceManager::SRC model;	// モデル
		const char* animDir;		// アニメーションのフォルダ
		float scale;				// モデルのスケール
		float speedRate;			// 移動速度の倍率
		float attackRate;			// 攻撃力の倍率
	};

	// アニメーション種別
	enum class ANIM_TYPE
	{
		IDLE,
		RUN,
		FAST_RUN,
		LOCK_LEFT,
		LOCK_RIGHT,
		LOCK_LEFT_RUN,
		LOCK_RIGHT_RUN,
		LOCK_BACK,
		LOCK_BACK_RUN,
		BOOST_CHASE,
		ATTACK01,
		ATTACK02,
		ATTACK03,
		ATTACK04,
		ATTACK05,
		ATTACK06,
		ATTACK07,
		ATTACK08,
		KI_BLAST,
		KAMEHAME,
		BIG_BANG,
		CHARGE,
		DAMAGE,
		GUARD,
		GUARD_BREAK,
		GUARD_BURST,
		BARRAGE,
		TRANSFORM,		// スーパーサイヤ人への変身(元に戻るときも同じ)
		DODGE_LEFT,		// 回避: キャラの左へ
		DODGE_RIGHT,	// 回避: キャラの右へ
		DODGE_FORWARD,	// 回避: 前へ
		DODGE_BACK,		// 回避: 後ろへ
	};

	struct BoostAfterImage
	{
		MATRIX matrix;
		float timer;
	};

	// コンストラクタ
	Player(void);

	// デストラクタ
	~Player(void);

	void Init(void) override;
	void Update(void) override;
	void Draw(void) override;

	// HUD
	void DrawHud(void);

	void DrawOnTop(void);

	// ヒートアップ発動の演出中か / 演出が始まってからの経過時間(演出中でなければ -1)
	bool IsHeatActivating(void) const { return heatActivate_ > 0.0f; }
	float GetHeatActivateElapsed(void) const;

	void StopRecord(void);

	// 衝突判定に用いるコライダ制御
	void AddCollider(std::weak_ptr<Collider> collider);
	void ClearCollider(void);

	// 衝突用カプセルの取得
	const Capsule& GetCapsule(void) const;

	// 攻撃判定
	bool IsAttack(void) const;
	bool IsAttackHitTiming(void) const;

	bool HasAttackHit(void) const;

	void SetAttackHit(void);

	// プレイヤーの前方向を取得
	VECTOR GetForward(void) const;

	// ダメージ
	void Damage(int damage);

	// ノックバック
	void AddKnockBack(VECTOR dir, float power);
	void ExtendDamageStun(float time);	// 被弾中なら、動けない時間を time 秒までのばす

	// 敵と重ならないように位置をずらす(GameScene から呼ぶ)
	void PushOut(const VECTOR& offset);

	// 死亡しているか
	bool IsDead(void) const;

	// HP取得
	int GetHp(void) const;

	bool IsRecording(void) const;

	// かめはめ波
	void DrawKamehame(void);

	bool IsKamehameBeam(void) const;
	VECTOR GetKamehameStartPos(void) const;
	VECTOR GetKamehameEndPos(void) const;
	VECTOR GetKamehameDir(void) const { return kamehame_.GetDir(); }	// 敵側の判定用
	float GetKamehameRadius(void) const;

	bool IsKamehame(void) const;

	int GetCombo(void) const;

	void SetAttackTarget(VECTOR pos);
	void ClearAttackTarget(void);
	void SetCanChase(bool canChase);
	bool CanChase(void) const;

	bool UseKi(float amount);
	float GetKi(void) const { return ki_; }	// HUD表示用

	void AddAttackMove(VECTOR dir, float power);

	const std::vector<std::unique_ptr<KiBlast>>&
		GetKiBlasts(void) const;

	// 連続エネルギー弾(弾も枠も PlayerBarrage が持つ)
	PlayerBarrage& GetBarrage(void) { return barrage_; }
	bool IsBarrageActive(void) const { return barrage_.IsActive(); }
	// ビッグバンアタック
	PlayerBigBang& GetBigBang(void) { return bigBang_; }
	bool IsBigBangActive(void) const { return bigBang_.IsActive(); }
	float GetBarrageAimYaw(void) const { return barrage_.GetAimYaw(); }
	float GetBarrageAimPitch(void) const { return barrage_.GetAimPitch(); }

	void SetLockOn(bool lockOn);
	bool IsLockOn(void) const;

	void LookAtTarget(VECTOR targetPos);
	void LookAtDamageEnemy(VECTOR enemyPos);

	void UpdateBoostChase(void);

	bool IsDodging(void) const;

	// テンションゲージ / ヒートアップ
	static constexpr float MAX_TENSION = PlayerConfig::Tension::MAX;
	float GetTension(void) const { return tension_; }
	void AddTension(float amount);
	bool IsHeatUp(void) const { return heatUp_; }
	bool CanHeatUp(void) const;			// テンション満タン + 気力MAX(長押しで発動できる)
	float GetHeatHoldRate(void) const;	// 長押しの進み具合(0~1)

	// 追撃(ふっ飛ばした直後に攻撃ボタンで追い打ち。GameScene が瞬間移動と攻撃をする)
	void OpenPursuit(bool fromPursuit);	// 追撃できる時間を始める(追撃の直後なら true で回数を数える)
	bool ConsumePursuit(void);			// 追撃を出したことを1回だけ受け取る
	bool IsPursuitReady(void) const { return pursuitWindow_ > 0.0f; }
	float GetPursuitRate(void) const;	// 受付の残り(1~0)

	// フィニッシュ気弾
	const std::vector<std::unique_ptr<PlayerFinishBlast>>& GetFinishBlasts(void) const { return finishBlasts_; }

	// 相殺勝負(GameScene が決める。かめはめ波を出し続けて、HUDに優劣を出す)
	void SetClash(bool active, float rate);
	bool IsClash(void) const { return clashActive_; }
	float GetClashRate(void) const { return clashRate_; }

	// ジャスト回避(敵の攻撃が回避に当たったときに敵側から呼ぶ。成立したら true)
	bool TryJustDodge(void);
	bool ConsumeVanish(void);			// バニッシュアタックを出したことを1回だけ受け取る(GameScene が瞬間移動と攻撃をする)
	void DashStepTo(const VECTOR& pos, const VECTOR& targetPos);	// 追撃の移動: 瞬間移動せず、1コマ分だけ pos へ動く
	void VanishTo(const VECTOR& pos, const VECTOR& targetPos);	// 残像を残して pos へ瞬間移動し、targetPos の方を向く
	bool ConsumeJustDodge(void);		// 成立したことを1回だけ受け取る(GameScene がスローモーションを始めるのに使う)

	// 高速移動中か(カメラが落ち着いて追うために使う)
	// 回避ステップ中も含める(横へ飛んでもカメラがついていけるように)
	bool IsBoostChasing(void) const { return boostChase_.IsActive() || isDodge_ || vanishCalmTimer_ > 0.0f; }

	// ガード
	bool IsGuard(void) const;
	void GuardDamage(float damage);
	bool IsGuardBreak(void) const;
	float GetGuardRate(void) const;
	float GetGuardBreakRate(void) const;
	bool IsGuardBurst(void) const;
	bool IsGuardBurstTrigger(void) const;

	// 変身
	bool IsTransforming(void) const;
	float GetAttackRate(void) const;	// 形態ごとの攻撃力倍率
	// 敵に当てたときのダメージ数字(worldPos = 3D位置)
	void AddDamagePopup(const VECTOR& worldPos, int damage)
	{
		hud_.AddDamagePopup(worldPos, damage, lastCritical_);
		AddTension(PlayerConfig::Tension::GAIN_DEAL);
	}

	FORM GetForm(void) const { return form_; }	// HUD表示用
	int GetAttackDamage(int baseDamage) const;	// 基本ダメージに倍率をかけた値(最低1)

	// 直前の GetAttackDamage がクリティカルだったか
	bool IsLastCritical(void) const { return lastCritical_; }

private:

	// 定数グループ
	struct Constants
	{
		// 汎用しきい値 / 減衰
		static constexpr float KnockBackThreshold = 0.1f;
		static constexpr float KnockBackDamping = 0.8f;

		// ダメージ
		static constexpr float DamageStateTime = 0.35f;

		// 残像
		static constexpr float AfterImageDuration = 0.10f;
		static constexpr float BoostAfterImageDuration = 0.15f;

		// 移動 / 高さ
		static constexpr float VerticalMoveSpeed = 5.0f;
		static constexpr float MinHeight = 100.0f;
		static constexpr float MaxHeight = 2000.0f;

		// 影描画
		static constexpr float PlayerShadowHeight = 300.0f;
		static constexpr float PlayerShadowSize = 30.0f;

		// 気弾
		static constexpr float KiBlastShotTime = 0.20f;
		static constexpr float KiBlastEndTime = 0.45f;

		// かめはめ波の狙う位置
		static constexpr float EnemyCenterHeight = 30.0f;	// attackTargetPos_(足元+40)から、当たり判定の中心(足元+70)までの高さ

		// 汎用比較
		static constexpr float Epsilon = 0.001f;
	};

	// アニメーション
	std::unique_ptr<AnimationController> animationController_;

	// 気弾
	std::vector<std::unique_ptr<KiBlast>> kiBlasts_;

	// 状態管理
	STATE state_;
	// 状態管理(状態遷移時の初期処理)
	std::map<STATE, std::function<void(void)>> stateChanges_;
	// 状態管理(更新ステップ)
	std::function<void(void)> stateUpdate_;

	// 移動量
	VECTOR movePow_;

	Quaternion damageRot_;

	// 移動後の座標
	VECTOR movedPos_;
	bool isRecording_;

	// 回転
	Quaternion playerRotY_;

	// ジャンプ量
	VECTOR jumpPow_;

	// ジャンプ判定
	bool isJump_;

	// ジャンプの入力受付時間
	float stepJump_;

	// 衝突判定に用いるコライダ
	std::vector<std::weak_ptr<Collider>> colliders_;
	std::unique_ptr<Capsule> capsule_;

	// 衝突チェック
	VECTOR gravHitPosDown_;
	VECTOR gravHitPosUp_;

	// 丸影
	int imgShadow_;

	// 近接攻撃
	PlayerAttack attack_;
	PlayerAttack::Context MakeAttackContext(void) const;


	bool hasAttackTarget_;
	VECTOR attackTargetPos_;
	bool canChase_;

	// 攻撃時の残像
	bool isAfterImage_;
	float afterImageTimer_;

	// 気を溜める
	bool isCharging_;
	bool isChargeEnding_;

	// HP
	int hp_;

	// ノックバック
	VECTOR knockBackPow_;

	// ダメージ中
	bool isDamage_;
	float damageTimer_;

	// ガード中
	PlayerGuard guard_;

	// 死亡
	bool isDead_;

	// 初期化
	//   playIdle: 最後に待機アニメを再生するか(変身の入れ替え中は false)
	void InitAnimation(const std::string& animDir, bool playIdle = true);
	void InitFrames(void);

	// 状態遷移
	void ChangeState(STATE state);
	void ChangeStateNone(void);
	void ChangeStatePlay(void);

	// 更新ステップ
	void UpdateNone(void);
	void UpdatePlay(void);

	// 更新
	void UpdateKnockBack(void);
	bool UpdateDamage(void);
	void UpdateAfterImages(void);

	// 浮遊の見た目(当たり判定には影響しない)
	void UpdateFloatLean(void);
	void ApplyVisualTransform(const Quaternion& logicRot);
	// 自分で移動している状態か
	bool IsFloatSelfMove(void) const;

	// 描画系
	void DrawShadow(void);
	void DrawKiBlast(void);
	void DrawAfterImage(const MATRIX& matrix, float opacity, bool disableLighting);

	// 操作
	void ProcessMove(void);
	void ProcessJump(void);
	void PlayMoveAnimation(bool isRun);

	// ベクトル・向きの補助
	static VECTOR ToHorizontal(VECTOR v);		// Y成分を捨てる
	static VECTOR NormalizeSafe(VECTOR v);		// 長さがあるときだけ正規化
	void FaceDirection(VECTOR dir);				// 正規化済みの方向を向く
	bool FaceHorizontal(VECTOR dir);			// 水平成分だけで向く
	void SetLockOnPitch(VECTOR dir);			// ロックオン時の上下の傾き
	bool GetMoveBasis(VECTOR& forward, VECTOR& right);

	// 衝突判定
	void Collision(void);
	void CollisionGravity(void);
	void CollisionCapsule(void);

	// 移動量の計算
	void CalcGravityPow(void);

	// 着地モーション終了
	bool IsEndLanding(void);

	// 攻撃関連
	void UpdateAttack(void);
	void StartAttack(void);
	void FinishAttack(void);
	void AdvanceCombo(void);
	void LeaveAfterImage(void);
	void AddBoostAfterImage(void);		// 高速移動の残像を1枚残す
	void MoveAndFace(const VECTOR& pos, const VECTOR& targetPos);	// posへ移動してtargetPosを向く
	bool IsBeforeGold(void) const;		// ヒートアップ発動の演出中で、まだ金色になる前か
	void UpdateKiBlast(void);
	void UpdateBarrage(void);
	void UpdateBigBang(void);
	void ShotKiBlast(float chargeRate = -1.0f);
	void ChainKiBlast(void);				// 連打の2発目以降(腕を上げたまま撃つ)
	void BeginKiHold(void);
	void UpdateKiHold(bool held);
	void EndKiHold(void);
	void UpdateKamehame(void);

	// 追撃・高速接近
	void UpdateAttackChase(void);
	void EndChase(bool startAttack);
	void EndBoostChase(void);
	void SnapToTargetAndAttack(void);	// 敵の手前に位置を合わせて、1段目の攻撃を始める

	// 気溜め
	void UpdateKiCharge(void);
	void StopCharge(void);
	void BeginChargeEnding(void);
	void PlayChargeLoop(void);			// 気溜めモーションをループ付きで流す
	void AddKi(float amount);			// 気を増やす(最大で止める)
	void DrawKiHoldGauge(void) const;

	// 回避
	void UpdateDodge(void);
	void StartStep(void);				// ステップを始める(向き・アニメ)
	void UpdateDodgeAnim(void);			// 回避の向きに合わせて 4方向の回避アニメを再生する
	ANIM_TYPE SelectDodgeAnim(void) const;	// dodgeDir_ をキャラの向きから見て、一番近い回避アニメを選ぶ
	void UpdateGuard(void);

	// テンション・ヒートアップ・追撃・フィニッシュ気弾
	void UpdateHeatUp(void);
	void UpdateTensionTimers(float deltaTime);
	void DrawHeatAura(void) const;

	// 変身
	void UpdateTransform(void);
	//   playIdle: false にすると、待機アニメを再生しない(変身の入れ替え中に、アニメの続きをそのまま流すため)
	void ApplyForm(FORM form, bool playIdle = true);

	float attackEndTimer_;
	float attackBuffer_;	// 攻撃ボタンの先行入力(残り秒数)
	float boostBuffer_ = 0.0f;	// 高速接近の先行入力
	float dodgeBuffer_ = 0.0f;	// 回避の先行入力
	float kiBuffer_ = 0.0f;		// 気弾の先行入力
	float kiPressTime_ = 0.0f;	// 気弾の連打のあと押し続けている時間

	// 先行入力
	static constexpr float ATTACK_BUFFER_TIME = 0.2f;	// 覚えておく長さ(秒)

	// 確認用(確認が終わったら消してよい)
	int dbgPress_ = 0;		// 攻撃ボタンを押した回数
	int dbgExpired_ = 0;	// 使えないまま期限切れになった回数
	void DrawInputDebug(void) const;

	// かめはめ波
	PlayerKamehameha kamehame_;		// かめはめ波
	PlayerKamehameha::Context MakeKamehameContext(void) const;
	int rightHandFrame_;

	// 気
	float ki_;

	// 気弾
	bool isKiBlast_;
	bool isKiBlastShot_;
	float kiBlastTimer_;

	// 連続エネルギー弾
	PlayerBarrage barrage_;

	PlayerBigBang bigBang_;

	// 残像
	MATRIX afterImageMatrix_;
	std::vector<BoostAfterImage> boostAfterImages_;

	// ロックオン
	bool isLockOn_;
	float lockOnPitch_;

	PlayerBoostChase boostChase_;	// 高速接近

	// 回避
	bool isDodge_;
	float dodgeTimer_;
	VECTOR dodgeDir_;
	bool isFastRun_ = false;			// このフレーム、走り(高速移動)で動いているか
	float boostFxYaw_ = 0.0f;			// 高速移動エフェクトの向き(最後に動いた向き)
	bool dodgeAnimActive_ = false;		// 回避アニメを再生中か(新しいステップの始まりを見つけるのに使う)
	float dodgeAnimPrevTimer_ = 0.0f;	// 前のフレームの dodgeTimer_ (巻き戻ったら連続ステップ)
	VECTOR dodgeAnimPrevDir_ = { 0.0f, 0.0f, 0.0f };	// 前のフレームの dodgeDir_

	// 浮遊の見た目
	float floatPitch_ = 0.0f;		// 前後の傾き
	float floatRoll_ = 0.0f;		// 左右の傾き
	float floatBobTime_ = 0.0f;		// 上下ゆれの時間

	// 脚のポーズ(敵と共通の部品)
	FloatLegPose legPose_;
	void CancelRootMotion(void);	// アニメの腰の水平移動を打ち消す

	float dashHold_ = 0.0f;			// ×を押し続けている時間(パッドのダッシュ用)

	float stepAfterImageTimer_ = 0.0f;
	int dashStepCount_ = 0;			// DashStepTo を呼んだ回数(残像を何回かに1回だけ出す)

	// ジャスト回避
	bool justDodged_ = false;
	float guardHitTimer_ = 0.0f;	// ガードで攻撃を受けてからの残り時間(この間だけバニッシュアタックを出せる)
	float vanishCalmTimer_ = 0.0f;	// バニッシュアタック後、カメラをゆっくり追従にする残り時間(秒)
	bool vanishPending_ = false;	// バニッシュアタックを出した(GameScene が受け取るまで true)
	float justCooldown_ = 0.0f;

	// テンション / ヒートアップ
	float tension_ = 0.0f;
	bool heatUp_ = false;
	float heatUpTimer_ = 0.0f;
	float heatHold_ = 0.0f;
	float heatActivate_ = 0.0f;		// ヒートアップ発動の演出の残り時間

	// 追撃
	float pursuitWindow_ = 0.0f;	// 追撃できる残り時間
	float pursuitAge_ = 0.0f;		// 追撃できるようになってからの時間
	int pursuitChain_ = 0;			// 続けて追撃した回数
	bool pursuitPending_ = false;	// 追撃を出した(GameScene が受け取るまで true)
	float pursuitRecover_ = 0.0f;	// 追撃のあと、待機に戻すまでの残り時間

	// フィニッシュ気弾
	int kiBlastCount_ = 0;
	float kiBlastChainTimer_ = 0.0f;
	bool isKiHold_ = false;
	bool kiAnimStarted_ = false;
	bool kiChainQueued_ = false;	// 1発目を撃つ前に、もう一度押された(撃ったらすぐ次を出す)
	float kiPendingRate_ = -1.0f;
	float KiHoldTime_ = 0.0f;
	std::vector<std::unique_ptr<PlayerFinishBlast>> finishBlasts_;

	// 相殺勝負
	bool clashActive_ = false;
	float clashRate_ = 0.5f;
	float justBuffTimer_ = 0.0f;		// ダメージが上がっている残り時間

	// HUD(HP・気ゲージ)
	PlayerHud hud_;

	// 直前のダメージ計算がクリティカルだったか
	mutable bool lastCritical_ = false;

	// 変身
	FORM form_;
	FORM nextForm_;
	PlayerTransform formChange_;	// 変身の流れ(流れは PlayerTransform に任せる)
	float chargeEndTimer_ = 0.0f;			// 気溜め終了モーションの経過時間(止まり防止用)
};