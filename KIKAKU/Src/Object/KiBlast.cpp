#include <cmath>
#include "../Manager/SceneManager.h"
#include "Player/definition/PlayerConfig.h"
#include "KiBlast.h"

namespace
{
	// 1ƒtƒŒ[ƒ€‚ ‚½‚è‚ÌˆÚ“®—Ê‚ÉŠ|‚¯‚é”{—¦
	//   (’e‚Ì‘¬‚³‚Í 144fps ‚Ì1ƒtƒŒ[ƒ€•ª‚ÅŒˆ‚ß‚Ä‚ ‚é‚Ì‚ÅA60fps ‚È‚ç–ñ2.4”{‚É‚µ‚Ä“¯‚¶‘¬‚³‚É‚·‚é)
	float FrameScale(void)
	{
		float s = SceneManager::GetInstance().GetFrameScale();

		// ˆ——‚¿‚µ‚½1ƒtƒŒ[ƒ€‚ÅA”ò‚Ñ‚·‚¬‚È‚¢‚æ‚¤‚É‚·‚é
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

	// ”ò‚ñ‚Å‚¢‚éŠÔ(•b)
	lifeTime_ = 1.25f;

	isDead_ = false;

	if (VSize(dir_) > 0.001f)
	{
		dir_ = VNorm(dir_);
	}
}

KiBlast::~KiBlast(void)
{
}

void KiBlast::SetTarget(const VECTOR& targetPos, bool hasTarget)
{
	targetPos_ = targetPos;
	hasTarget_ = hasTarget;
}

// Œü‚«‚ğA–Ú•W‚ÌŒü‚«‚ÖãŒÀ‚Â‚«‚Å‹È‚°‚é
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

	// “G‚ğ’Ç‚¢‰z‚µ‚½(Œã‚ë‚É‰ñ‚Á‚½)‚çA‚»‚Ì‚Ü‚Ü”ò‚ñ‚Å‚¢‚­(ü‚è‚ğ‰ñ‚è‘±‚¯‚È‚¢)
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

	// ãŒÀ‚Ì•ª‚¾‚¯A–Ú•W‚ÌŒü‚«‚ÖŠñ‚¹‚é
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
	}
}

// Œõ‚Ì‹Ê‚Æ‚µ‚Ä•`‚­
//   ƒ‰ƒCƒeƒBƒ“ƒO‚ğØ‚é ¨ ‰e‚ª‚Â‚©‚¸•‚Á‚Û‚­‚È‚ç‚È‚¢
//   ‰ÁZƒuƒŒƒ“ƒh      ¨ Œõ‚Á‚ÄŒ©‚¦‚é
//   Zƒoƒbƒtƒ@‚É‘‚©‚È‚¢ ¨ ŠO‘¤‚ÌŒõ‚ªŒã‚ë‚Ì•¨‚ğlŠp‚­Á‚³‚È‚¢
void KiBlast::Draw(void)const
{
	if (isDead_)
	{
		return;
	}

	SetUseLighting(FALSE);
	SetWriteZBuffer3D(FALSE);

	// ŠO‘¤‚Ì‚Ú‚ñ‚â‚è‚µ‚½Œõ
	SetDrawBlendMode(DX_BLENDMODE_ADD, 90);
	DrawSphere3D(pos_, RADIUS * GLOW_SCALE, 16, GetColor(60, 140, 255), GetColor(0, 0, 0), TRUE);

	// ^‚ñ’†‚ÌŒõ
	SetDrawBlendMode(DX_BLENDMODE_ADD, 220);
	DrawSphere3D(pos_, RADIUS, 16, GetColor(110, 200, 255), GetColor(0, 0, 0), TRUE);

	// ‚¢‚¿‚Î‚ñ–¾‚é‚¢c
	SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
	DrawSphere3D(pos_, RADIUS * 0.55f, 12, GetColor(230, 250, 255), GetColor(0, 0, 0), TRUE);

	// Œ³‚É–ß‚·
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
}

// ---------------------------------------------------------------------------
// ”­ËˆÊ’u
// ---------------------------------------------------------------------------
int KiBlast::FindRightHandFrame(int modelHandle)
{
	int frame = MV1SearchFrame(modelHandle, "mixamorig:RightHand");
	if (frame < 0)
	{
		// •ÏŠ·‚Å ':' ‚ª•Ê‚Ì•¶š‚É‚È‚Á‚Ä‚¢‚éê‡‚Ì—\”õ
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
// Œ‚‚ÂƒAƒjƒ‚Ì˜A‘Åˆ—
// ---------------------------------------------------------------------------
float KiBlast::OnShotPressed(bool isPlaying, float animTime, bool& queued, float& sinceLastPress, bool& fire)
{
	sinceLastPress = 0.0f;
	fire = false;

	// 1”­–Ú: Å‰‚©‚çÄ¶ (˜r‚ªL‚Ñ‚«‚Á‚½‚É OnShotUpdate ‚ª fire ‚ğ•Ô‚·)
	if (!isPlaying)
	{
		queued = false;
		return 0.0f;
	}

	// 2”­–ÚˆÈ~: Å‰‚É–ß‚³‚¸A˜r‚ªL‚Ñ‚«‚Á‚½Š(ANIM_FIRE)‚É–ß‚·
	//   ¨ ˜r‚Íã‚°‚½‚Ü‚ÜA”½“®‚Ì“®‚«‚¾‚¯ŒJ‚è•Ô‚·
	if (animTime >= ANIM_FIRE)
	{
		fire = true;
		return ANIM_FIRE;
	}

	// ˜r‚ğã‚°‚Ä‚¢‚é“r’† ¨ —\–ñ‚µ‚Ä‚¨‚«A1”­–Ú‚Ì’¼Œã‚ÉŒ‚‚Â
	queued = true;
	return animTime;
}

float KiBlast::OnShotUpdate(float prevTime, float animTime, float deltaTime, bool& queued, float& sinceLastPress, bool& fire)
{
	fire = false;
	sinceLastPress += deltaTime;

	// ˜r‚ªL‚Ñ‚«‚Á‚½uŠÔ (1”­–Ú)
	if (prevTime < ANIM_FIRE && animTime >= ANIM_FIRE)
	{
		fire = true;
	}

	// —\–ñ•ª: 1”­–Ú‚Ì­‚µŒã‚ÉŒ‚‚Â
	if (queued && animTime >= ANIM_FIRE + 1.0f)
	{
		queued = false;
		fire = true;
		return ANIM_FIRE;
	}

	// ˜A‘Å’†‚ÍA˜r‚ğL‚Î‚µ‚½‚Ü‚Ü‚Ì‹æŠÔ‚ğƒ‹[ƒv‚µ‚Ä˜r‚ğ‰º‚ë‚³‚È‚¢
	if (animTime >= ANIM_LOOP_END && sinceLastPress < KEEP_SEC)
	{
		return ANIM_LOOP_BEGIN + fmodf(animTime - ANIM_LOOP_END, ANIM_LOOP_END - ANIM_LOOP_BEGIN);
	}

	return animTime;
}