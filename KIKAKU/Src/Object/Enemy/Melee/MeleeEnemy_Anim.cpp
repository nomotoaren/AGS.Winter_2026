#include <DxLib.h>
#include <string>
#include <filesystem>
#include <initializer_list>
#include "MeleeEnemy.h"
#include "../../../Application.h"
#include "MeleeEnemy_Internal.h"

using namespace MeleeEnemyInternal;

void MeleeEnemy::InitAnimation(void)
{
	const std::string path = Application::PATH_MODEL + "Enemy/Animation/";
	animationController_ = std::make_unique<AnimationController>(transform_.modelId);

	auto add = [&](ANIM_TYPE type, std::initializer_list<const char*> files, float speed)
		{
			for (const char* file : files)
			{
				const std::string full = path + file;

				if (std::filesystem::exists(full))
				{
					animationController_->Add((int)type, full, speed);
					return;
				}
			}

			animationController_->Add((int)type, path + *files.begin(), speed);
		};

	// 待機・移動
	add(ANIM_TYPE::IDLE, { "FlyIdle.mv1" }, 20.0f);
	add(ANIM_TYPE::RUN, { "FlyForward.mv1", "Walk.mv1" }, 20.0f);
	add(ANIM_TYPE::FAST_RUN, { "Fast Run.mv1", "Running.mv1" }, 20.0f);
	add(ANIM_TYPE::BOOST_CHASE, { "Male Action Pose.mv1", "Fast Run.mv1" }, 40.0f);
	add(ANIM_TYPE::RUN_LEFT, { "FlyLeft.mv1" }, 40.0f);
	add(ANIM_TYPE::RUN_RIGHT, { "Male Action Pose.mv1" }, 40.0f);
	add(ANIM_TYPE::FLY_LEFT, { "LSRunning.mv1" }, 40.0f);
	add(ANIM_TYPE::FLY_RIGHT, { "RSRunning.mv1" }, 40.0f);

	// 近接攻撃
	add(ANIM_TYPE::ATTACK01, { "Attack01.mv1" }, kAttackAnimSpeed);
	add(ANIM_TYPE::ATTACK02, { "Attack02.mv1" }, kAttackAnimSpeed);
	add(ANIM_TYPE::ATTACK03, { "Attack03.mv1" }, kAttackAnimSpeed);
	add(ANIM_TYPE::ATTACK04, { "Attack04.mv1" }, kAttackAnimSpeed);
	add(ANIM_TYPE::ATTACK05, { "Attack05.mv1" }, kAttackAnimSpeed);
	add(ANIM_TYPE::ATTACK06, { "Attack06.mv1" }, kAttackAnimSpeed);
	add(ANIM_TYPE::ATTACK07, { "Attack07.mv1" }, kAttackAnimSpeed);
	add(ANIM_TYPE::ATTACK08, { "Attack08.mv1" }, kAttackAnimSpeed);

	// 気弾・気溜め・大技
	add(ANIM_TYPE::KI_BLAST, { "KiBlast.mv1" }, 30.0f);
	add(ANIM_TYPE::CHARGE, { "pawer.mv1" }, 40.0f);
	add(ANIM_TYPE::BARRAGE, { "Special2.mv1" }, 40.0f);
	add(ANIM_TYPE::SPECIAL01, { "Special.mv1", "Special01.mv1" }, 40.0f);
	add(ANIM_TYPE::BROLY_BLAST, { "BrolyBlast.mv1" }, 40.0f);

	// ダメージ・ガード
	add(ANIM_TYPE::DAMAGE, { "Damage.mv1", "Damege.mv1" }, 60.0f);
	add(ANIM_TYPE::GUARD, { "Block.mv1" }, 60.0f);
	add(ANIM_TYPE::GUARD_BREAK, { "GuardBreak.mv1" }, 20.0f);
	add(ANIM_TYPE::BIG_BANG, { "BigBang.mv1" }, kBigBangAnimSpeed);

	// ギャリック砲の出どころにする手のフレーム
	leftHandFrame_ = MV1SearchFrame(transform_.modelId, "mixamorig:LeftHand");
	rightHandFrame_ = MV1SearchFrame(transform_.modelId, "mixamorig:RightHand");

	// 脚のポーズ(走るアニメの間だけ使う)
	legPose_.Init(transform_.modelId);
	hasPrevPos_ = false;

	animationController_->Play((int)ANIM_TYPE::IDLE);
}

void MeleeEnemy::PlayChargeAnim(void)
{
	animationController_->ClearEndLoop();
	animationController_->Play((int)ANIM_TYPE::CHARGE, true,
		0.0f, kChargeAnimLoopEnd, false, true);
	animationController_->SetEndLoop(
		kChargeAnimLoopStart, kChargeAnimLoopEnd, kChargeAnimLoopSpeed);
}

void MeleeEnemy::PlayBigBangAnim(void)
{
	animationController_->ClearEndLoop();
	animationController_->Play((int)ANIM_TYPE::BIG_BANG, true,
		0.0f, kBigBangAnimLoopEnd, false, true);
	animationController_->SetEndLoop(
		kBigBangAnimLoopStart, kBigBangAnimLoopEnd, kBigBangAnimLoopSpeed);
}

bool MeleeEnemy::IsAttackHitTiming(void) const
{
	if (!isAttack_ || attackCombo_ < 1 || attackCombo_ > kMaxCombo)
	{
		return false;
	}

	const float start =
		(kMeleeSteps[attackCombo_ - 1].hitFrame + kHitDelayFrames) / kAttackAnimSpeed;
	const float end = start + kHitLengthFrames / kAttackAnimSpeed;

	return attackTimer_ >= start && attackTimer_ <= end;
}
