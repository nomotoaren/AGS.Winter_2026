#include "EffekseerEffect.h"
#include <cmath>
#include <filesystem>
#include "../Application.h"
#include "AppFlow.h"

EffekseerEffect* EffekseerEffect::instance_ = nullptr;

namespace
{
    // 被弾(HIT)エフェクトの大きさ(1.0 = エフェクトを作ったときの大きさ)
    constexpr float HIT_EFFECT_SCALE = 1.0f;

    // 変身のエフェクト(気溜め + 爆発)に共通でかける色(0~255)
    constexpr int TRANSFORM_COLOR_R = 255;
    constexpr int TRANSFORM_COLOR_G = 215;
    constexpr int TRANSFORM_COLOR_B = 90;
    constexpr int TRANSFORM_COLOR_A = 255;

    // 変身のエフェクトの大きさ・速さ
    constexpr float TRANSFORM_BURST_SCALE = 12.0f;
    constexpr float TRANSFORM_BURST_SPEED = 1.0f;
    constexpr bool TRANSFORM_BURST_TINT = true;
    constexpr float TRANSFORM_CHARGE_SCALE = 10.0f;
    constexpr bool TRANSFORM_CHARGE_TINT = false;

    // コンボのエフェクトの大きさ・速さ
    constexpr float COMBO_SPEED = 0.2f;

    // かめはめ波
    //   進行方向(dir)を向くための回転。ビームはエフェクトの +Z 方向へ伸びる
    //   上下が逆に出るときは、PITCH_SIGN を -1.0f に変える
    constexpr float KAMEHAME_PITCH_SIGN = 1.0f;
    //   ビームが後ろへ出てしまうので、エフェクトの向きを反転させる(前へ出るなら 1.0f に戻す)
    constexpr float KAMEHAME_AXIS_SIGN = -1.0f;
    //   エフェクト全体にかける色(0~255)
    constexpr int KAMEHAME_TINT_R = 90;
    constexpr int KAMEHAME_TINT_G = 225;
    constexpr int KAMEHAME_TINT_B = 255;

    // 気弾(KiShot_Bullet)
    //   進行方向(dir)を向くための回転。尾や光の粒が前へ出てしまうときは、AXIS_SIGN を -1.0f にする
    constexpr float KI_BULLET_AXIS_SIGN = 1.0f;
    constexpr float KI_BULLET_PITCH_SIGN = 1.0f;	// 上下が逆に出るときは -1.0f

    // ビッグバン
    constexpr float BIG_BANG_BALL_AXIS_SIGN = 1.0f;		// 弾の向きが逆に出るときは -1.0f
    constexpr float BIG_BANG_EXPLOSION_SPEED = 1.0f;	// 爆発の再生速度
    // 大きなエフェクトが出てから、プレイヤーを最前面に描き直す時間(1/60秒単位)
    constexpr int BIG_EFFECT_FRAMES = 180;

    // 再生中のエフェクトに変身の色をかける
    void ApplyTransformColor(int playHandle)
    {
        SetColorPlayingEffekseer3DEffect(
            playHandle,
            TRANSFORM_COLOR_R,
            TRANSFORM_COLOR_G,
            TRANSFORM_COLOR_B,
            TRANSFORM_COLOR_A);
    }

    void CalcBulletRotation(const VECTOR& dir, float& rotX, float& rotY)
    {
        const float dx = dir.x * KI_BULLET_AXIS_SIGN;
        const float dy = dir.y * KI_BULLET_AXIS_SIGN;
        const float dz = dir.z * KI_BULLET_AXIS_SIGN;
        const float horizontal = sqrtf(dx * dx + dz * dz);

        rotY = atan2f(dx, dz);
        rotX = -atan2f(dy, horizontal) * KI_BULLET_PITCH_SIGN;
    }

    void CalcDirRotation(const VECTOR& dir, float& rotX, float& rotY)
    {
        const float dx = dir.x * KAMEHAME_AXIS_SIGN;
        const float dy = dir.y * KAMEHAME_AXIS_SIGN;
        const float dz = dir.z * KAMEHAME_AXIS_SIGN;
        const float horizontal = sqrtf(dx * dx + dz * dz);

        rotY = atan2f(dx, dz);
        rotX = -atan2f(dy, horizontal) * KAMEHAME_PITCH_SIGN;
    }

#ifdef _MSC_VER
    // ライブラリの中で落ちる(アクセス違反)ファイルがあっても、ゲームを止めないで -1 を返す
    //   (__try は、デストラクタのあるものを持つ関数の中では使えないので、ここだけ別の関数にしてある)
    int TryLoadEffekseerEffect(const char* path)
    {
        int id = -1;

        __try
        {
            id = LoadEffekseerEffect(path);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            id = -1;
        }

        return id;
    }
#else
    int TryLoadEffekseerEffect(const char* path)
    {
        return LoadEffekseerEffect(path);
    }
#endif
}

//------------------------------------------------------------
// 部品
//------------------------------------------------------------
int EffekseerEffect::LoadEffect(const char* fileName)
{
    const std::string path = Application::PATH_EFFECT + fileName;

    if (!std::filesystem::exists(path))
    {
        OutputDebugStringA(("[Effect] file not found: " + path + "\n").c_str());
        return -1;
    }

    const int id = TryLoadEffekseerEffect(path.c_str());

    if (id == -1)
    {
        OutputDebugStringA(("[Effect] load failed (version mismatch?): " + path + "\n").c_str());
    }

    return id;
}

int EffekseerEffect::PlayOnce(int effectId, const VECTOR& pos, float rotY, float scale, float speed)
{
    if (effectId == -1)
    {
        return -1;
    }

    const int handle = PlayEffekseer3DEffect(effectId);

    if (handle == -1)
    {
        return -1;
    }

    SetPosPlayingEffekseer3DEffect(handle, pos.x, pos.y, pos.z);
    SetRotationPlayingEffekseer3DEffect(handle, 0.0f, rotY, 0.0f);
    SetScalePlayingEffekseer3DEffect(handle, scale, scale, scale);
    SetSpeedPlayingEffekseer3DEffect(handle, speed);

    return handle;
}

void EffekseerEffect::StopHandle(int& handle)
{
    if (handle == -1)
    {
        return;
    }

    StopEffekseer3DEffect(handle);
    handle = -1;
}

bool EffekseerEffect::KeepPlaying(int effectId, int& handle, bool active, float scale)
{
    if (effectId == -1)
    {
        return false;
    }

    if (!active)
    {
        StopHandle(handle);
        return false;
    }

    // まだ出していない / 再生が終わった → 出し直す
    if (handle == -1 || IsEffekseer3DEffectPlaying(handle) != 0)
    {
        handle = PlayEffekseer3DEffect(effectId);

        if (handle == -1)
        {
            return false;
        }

        SetScalePlayingEffekseer3DEffect(handle, scale, scale, scale);
        return true;
    }

    return false;
}

void EffekseerEffect::Init(void)
{
    tutorialId_ = LoadEffect("nomotoaren.efkefc");
    hitId_ = LoadEffect("PunchHit.efkefc");
    smashHitId_ = LoadEffect("SmashHit.efkefc");
    chargeId_ = LoadEffect("KiCharge.efkefc");
    transformChargeId_ = LoadEffect("KiCharge_Yellow.efkefc");
    transformId_ = LoadEffect("Henshin.efkefc");
    kamehameId_ = LoadEffect("blue_laser.efkefc");
    bodySparkId_ = LoadEffect("BodySpark.efkefc");
    boostMoveId_ = LoadEffect("BoostMove.efkefc");
    kiBulletId_ = LoadEffect("KiShot_Bullet.efkefc");
    kiImpactId_ = LoadEffect("KiShot_Impact.efkefc");
    bigBangBallId_ = LoadEffect("BigBang_Ball.efkefc");
    bigBangExplosionId_ = LoadEffect("BigBang_Explosion.efkefc");
    giganticBallId_ = LoadEffect("GiganticMeteor_Ball.efkefc");
    giganticBlastId_ = LoadEffect("GiganticMeteor_Explosion.efkefc");
}

void EffekseerEffect::Update(void)
{
    // ポーズ中・ゲームオーバー中は、エフェクトの時間を止める
    if (AppFlow::IsEffectFrozen())
    {
        return;
    }

    if (bigEffectFrames_ > 0)
    {
        bigEffectFrames_--;
    }

    UpdateEffekseer3D();
}

void EffekseerEffect::Draw(void)
{
    DrawEffekseer3D();
}

void EffekseerEffect::UpdateKiBullet(int& handle, const VECTOR& pos, const VECTOR& dir, float scale) const
{
    if (kiBulletId_ == -1)
    {
        handle = -1;
        return;
    }

    // 終わっていたら、出し直す(IsEffekseer3DEffectPlaying は、再生中が 0 / 終わっていたら 0 以外)
    if (handle != -1 && IsEffekseer3DEffectPlaying(handle) != 0)
    {
        handle = -1;
    }

    if (handle == -1)
    {
        handle = PlayEffekseer3DEffect(kiBulletId_);

        if (handle == -1)
        {
            return;
        }

        SetScalePlayingEffekseer3DEffect(handle, scale, scale, scale);
    }

    float rotX = 0.0f;
    float rotY = 0.0f;
    CalcBulletRotation(dir, rotX, rotY);

    SetPosPlayingEffekseer3DEffect(handle, pos.x, pos.y, pos.z);
    SetRotationPlayingEffekseer3DEffect(handle, rotX, rotY, 0.0f);
}

void EffekseerEffect::StopKiBullet(int& handle) const
{
    StopHandle(handle);
}

void EffekseerEffect::PlayKiImpact(const VECTOR& pos, float scale) const
{
    // 1回流れて自然に消えるので、ハンドルは覚えない
    PlayOnce(kiImpactId_, pos, 0.0f, scale, 1.0f);
}

void EffekseerEffect::UpdateBigBangBall(int& handle, const VECTOR& pos, const VECTOR& dir, float scale) const
{
 
    bigEffectFrames_ = BIG_EFFECT_FRAMES;

    if (bigBangBallId_ == -1)
    {
        handle = -1;
        return;
    }

    // 終わっていたら出し直す(弾が飛んでいる間は、ずっと出し続ける)
    if (handle != -1 && IsEffekseer3DEffectPlaying(handle) != 0)
    {
        handle = -1;
    }

    if (handle == -1)
    {
        handle = PlayEffekseer3DEffect(bigBangBallId_);

        if (handle == -1)
        {
            return;
        }

        SetScalePlayingEffekseer3DEffect(handle, scale, scale, scale);
    }

    // 進む向きに合わせる(気弾と同じ計算)
    const float dx = dir.x * BIG_BANG_BALL_AXIS_SIGN;
    const float dy = dir.y * BIG_BANG_BALL_AXIS_SIGN;
    const float dz = dir.z * BIG_BANG_BALL_AXIS_SIGN;
    const float horizontal = sqrtf(dx * dx + dz * dz);

    SetPosPlayingEffekseer3DEffect(handle, pos.x, pos.y, pos.z);
    SetRotationPlayingEffekseer3DEffect(handle, -atan2f(dy, horizontal), atan2f(dx, dz), 0.0f);
}

void EffekseerEffect::StopBigBangBall(int& handle) const
{
    StopHandle(handle);
}

void EffekseerEffect::PlayBigBangExplosion(const VECTOR& pos, float scale) const
{
    bigEffectFrames_ = BIG_EFFECT_FRAMES;

    // 1回流れて自然に消えるので、ハンドルは覚えない
    PlayOnce(bigBangExplosionId_, pos, 0.0f, scale, BIG_BANG_EXPLOSION_SPEED);
}

void EffekseerEffect::StopAll(void)
{
    // いま再生中のエフェクトを、すべて止める
    GetEffekseer3DManager()->StopAllEffects();

    // 自分が覚えている再生ハンドルも、無効にしておく
    chargeHandle_ = -1;
    kamehameHandle_ = -1;
    bodySparkHandle_ = -1;
    boostMoveHandle_ = -1;
}

void EffekseerEffect::Release(void)
{
    Effkseer_End();
}

void EffekseerEffect::Delete(void) const
{
}

//------------------------------------------------------------
// 1回だけ流すエフェクト
//------------------------------------------------------------
void EffekseerEffect::PlayTutorialEffect(const VECTOR& pos, float rotY) const
{
    PlayOnce(tutorialId_, pos, rotY, 50.0f, COMBO_SPEED);
}

void EffekseerEffect::PlayComboEffect(const VECTOR& pos, float rotY) const
{
    PlayOnce(comboId_[0], pos, rotY, 5.0f, COMBO_SPEED);
}

void EffekseerEffect::PlayComboEffect2(const VECTOR& pos, float rotY) const
{
    PlayOnce(comboId_[1], pos, rotY, 50.0f, COMBO_SPEED);
}

void EffekseerEffect::PlayComboEffect3(const VECTOR& pos, float rotY) const
{
    PlayOnce(comboId_[2], pos, rotY, 50.0f, COMBO_SPEED);
}

void EffekseerEffect::PlayComboEffect4(const VECTOR& pos, float rotY) const
{
    PlayOnce(comboId_[3], pos, rotY, 50.0f, COMBO_SPEED);
}

void EffekseerEffect::PlayComboEffect5(const VECTOR& pos, float rotY) const
{
    PlayOnce(comboId_[4], pos, rotY, 50.0f, COMBO_SPEED);
}

void EffekseerEffect::PlayComboEffect6(const VECTOR& pos, float rotY) const
{
    PlayOnce(comboId_[5], pos, rotY, 50.0f, COMBO_SPEED);
}

void EffekseerEffect::PlayHitEffect(const VECTOR& pos, float rotY) const
{
    PlayOnce(hitId_, pos, rotY, HIT_EFFECT_SCALE, 1.0f);
}

void EffekseerEffect::PlaySmashHit(const VECTOR& pos, float scale) const
{
    // ファイルが無いときは、いつものHITにする
    if (smashHitId_ == -1)
    {
        PlayHitEffect(pos, 0.0f);
        return;
    }

    PlayOnce(smashHitId_, pos, 0.0f, scale, 1.0f);
}

void EffekseerEffect::PlayTransformEffect(const VECTOR& pos) const
{
    const int handle = PlayOnce(transformId_, pos, 0.0f,
        TRANSFORM_BURST_SCALE, TRANSFORM_BURST_SPEED);

    if (handle != -1 && TRANSFORM_BURST_TINT)
    {
        ApplyTransformColor(handle);
    }
}

//------------------------------------------------------------
// 気溜め
//------------------------------------------------------------
void EffekseerEffect::PlayChargeEffect(const VECTOR& pos, bool useTransformColor)
{
    // 変身中は専用のエフェクトを使う(読み込めていなければ普通の気溜めで代用)
    const bool isTransform = useTransformColor && transformChargeId_ != -1;
    const int effectId = isTransform ? transformChargeId_ : chargeId_;

    if (effectId == -1 || chargeHandle_ != -1)
    {
        return;
    }

    const float scale = isTransform ? TRANSFORM_CHARGE_SCALE : 10.0f;

    chargeHandle_ = PlayOnce(effectId, pos, 0.0f, scale, 1.0f);

    if (chargeHandle_ == -1)
    {
        return;
    }

    // 変身用のエフェクトは、そのままの色で出す(色をかけたいときは TRANSFORM_CHARGE_TINT)
    // 代用の気溜めを使うときだけ、爆発と同じ色にする
    if (useTransformColor && (!isTransform || TRANSFORM_CHARGE_TINT))
    {
        ApplyTransformColor(chargeHandle_);
    }
}

void EffekseerEffect::UpdateChargeEffect(const VECTOR& pos) const
{
    if (chargeHandle_ == -1)
    {
        return;
    }

    SetPosPlayingEffekseer3DEffect(chargeHandle_, pos.x, pos.y, pos.z);
}

void EffekseerEffect::StopChargeEffect(void)
{
    StopHandle(chargeHandle_);
}

//------------------------------------------------------------
// かめはめ波
//------------------------------------------------------------
void EffekseerEffect::PlayKamehameEffect(
    const VECTOR& pos, const VECTOR& dir, float scale, float speed)
{
    if (kamehameId_ == -1)
    {
        return;
    }

    // 前のが残っていたら止める
    StopKamehameEffect();

    kamehameHandle_ = PlayEffekseer3DEffect(kamehameId_);

    if (kamehameHandle_ == -1)
    {
        return;
    }

    SetScalePlayingEffekseer3DEffect(kamehameHandle_, scale, scale, scale);
    SetSpeedPlayingEffekseer3DEffect(kamehameHandle_, speed);

    // 手元の気弾(水色)に合わせて、エフェクトの紫っぽい部分を水色に寄せる
    SetColorPlayingEffekseer3DEffect(
        kamehameHandle_, KAMEHAME_TINT_R, KAMEHAME_TINT_G, KAMEHAME_TINT_B, 255);

    UpdateKamehameEffect(pos, dir);
}

void EffekseerEffect::UpdateKamehameEffect(const VECTOR& pos, const VECTOR& dir) const
{
    if (kamehameHandle_ == -1)
    {
        return;
    }

    float rotX = 0.0f;
    float rotY = 0.0f;
    CalcDirRotation(dir, rotX, rotY);

    SetPosPlayingEffekseer3DEffect(kamehameHandle_, pos.x, pos.y, pos.z);
    SetRotationPlayingEffekseer3DEffect(kamehameHandle_, rotX, rotY, 0.0f);
}

void EffekseerEffect::SetKamehameEffectScale(float x, float y, float z) const
{
    if (kamehameHandle_ == -1)
    {
        return;
    }

    SetScalePlayingEffekseer3DEffect(kamehameHandle_, x, y, z);
}

void EffekseerEffect::SetKamehameEffectSpeed(float speed) const
{
    if (kamehameHandle_ == -1)
    {
        return;
    }

    SetSpeedPlayingEffekseer3DEffect(kamehameHandle_, speed);
}

void EffekseerEffect::StopKamehameEffect(void)
{
    StopHandle(kamehameHandle_);
}

//------------------------------------------------------------
// 変身中の体のまわり / 高速移動
//------------------------------------------------------------
void EffekseerEffect::UpdateBodySpark(const VECTOR& pos, bool active, float scale)
{
    KeepPlaying(bodySparkId_, bodySparkHandle_, active, scale);

    if (bodySparkHandle_ != -1)
    {
        SetPosPlayingEffekseer3DEffect(bodySparkHandle_, pos.x, pos.y, pos.z);
    }
}

void EffekseerEffect::UpdateBoostMove(const VECTOR& pos, float yaw, bool active, float scale)
{
    KeepPlaying(boostMoveId_, boostMoveHandle_, active, scale);

    if (boostMoveHandle_ != -1)
    {
        SetPosPlayingEffekseer3DEffect(boostMoveHandle_, pos.x, pos.y, pos.z);
        SetRotationPlayingEffekseer3DEffect(boostMoveHandle_, 0.0f, yaw, 0.0f);
    }
}
int EffekseerEffect::PlayGiganticBall(const VECTOR& pos, float scale) const
{
    return PlayOnce(giganticBallId_, pos, 0.0f, scale, 1.0f);
}

void EffekseerEffect::StopGiganticBall(int& handle) const
{
    StopHandle(handle);
}

void EffekseerEffect::PlayGiganticBlast(const VECTOR& pos, float scale) const
{
    bigEffectFrames_ = BIG_EFFECT_FRAMES;

    PlayOnce(giganticBlastId_, pos, 0.0f, scale, 1.0f);
}