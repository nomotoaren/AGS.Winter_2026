#pragma once
#include <DxLib.h>
#include <EffekseerForDXLib.h>

class EffekseerEffect
{
public:
    // シングルトン（生成・取得・削除）
    static void CreateInstance(void) { if (instance_ == nullptr) { instance_ = new EffekseerEffect(); } };
    static EffekseerEffect* GetInstance(void) { return instance_; };
    static void DeleteInstance(void) { if (instance_ != nullptr) { delete instance_; instance_ = nullptr; } }

private:
    // 静的インスタンス
    static EffekseerEffect* instance_;
private:
    // デフォルトコンストラクタをprivateにして、外部から生成できない様にする
    EffekseerEffect(void);
    // デストラクタも同様
    ~EffekseerEffect(void);

    // コピー・ムーブ操作を禁止
    EffekseerEffect(const EffekseerEffect&) = delete;
    EffekseerEffect& operator=(const EffekseerEffect&) = delete;
    EffekseerEffect(EffekseerEffect&&) = delete;
    EffekseerEffect& operator=(EffekseerEffect&&) = delete;

public:

    enum class ComboStep
    {
        First,      // 1段目
        Second,     // 2段目
        Third,      // 3段目
        Finish      // フィニッシュ
    };

    // 初期化
    void Init(void);

    // 更新
    void Update(void);

    // 描画
    void Draw(void);

    // 解放
    void Release(void);

    // デリート
    void Delete(void) const;

    // チュートリアルエフェクト
    void PlayTutorialEffect(const VECTOR& pos, float rotY);

    void PlayComboEffect(const VECTOR& pos, float rotY);

    void PlayComboEffect2(const VECTOR& pos, float rotY);

    void PlayComboEffect3(const VECTOR& pos, float rotY);

    void PlayComboEffect4(const VECTOR& pos, float rotY);

    void PlayComboEffect5(const VECTOR& pos, float rotY);

    void PlayComboEffect6(const VECTOR& pos, float rotY);

    void PlayHitEffect(
        const VECTOR& pos,
        float rotY
    );

    // 気溜め(useTransformColor = true のときは、変身のエフェクトと同じ色にする)
    void PlayChargeEffect(const VECTOR& pos, bool useTransformColor = false);

    void UpdateChargeEffect(const VECTOR& pos) const;

    void StopChargeEffect(void);

    // 変身の瞬間の爆発エフェクト
    void PlayTransformEffect(const VECTOR& pos);

    // かめはめ波(溜め → 発射 が1つのエフェクトになっている)
    //   speed: 再生速度(発射の瞬間を、ゲーム側の発射タイミングに合わせる)
    void PlayKamehameEffect(const VECTOR& pos, const VECTOR& dir, float scale, float speed);
    void UpdateKamehameEffect(const VECTOR& pos, const VECTOR& dir) const;	// 溜め中に手元へ追従させる
    void SetKamehameEffectScale(float x, float y, float z) const;			// 発射時にビームを長くする
    void SetKamehameEffectSpeed(float speed) const;
    void StopKamehameEffect(void);

    // 変身中に体の周りに出すエフェクト(BodySpark)
    //   毎フレーム呼ぶ。active が true の間は出し続け(終わったら出し直してループさせる)、false で止める
    void UpdateBodySpark(const VECTOR& pos, bool active, float scale);

    // 高速移動・高速接近のエフェクト(BoostMove)
    //   毎フレーム呼ぶ。yaw は進む向き(ラジアン)。active が false になったら止める
    void UpdateBoostMove(const VECTOR& pos, float yaw, bool active, float scale);

    // 再生中のエフェクトをすべて止める(シーンを切り替えるときに使う)
    void StopAll(void);

private:
    int shalshutEffectId_;

    int PlayshalshuEffectHandle;

    int slashHandle_ = -1;

    bool isSlashing_ = false;

    // チュートリアルのエフェクト
    //-------------------------------
    int tutorialEffectId_;
    int playTutorialHandle;
    //-------------------------------

    int finisyuId;

    int finisyu2Id;

    int finisyu3Id;

    int finisyu4Id;

    int finisyu5Id;

    int finisyu6Id;

    int playFinisyuHandle;

    int playFinisyu2Handle;

    int playFinisyu3Handle;

    int playFinisyu4Handle;

    int playFinisyu5Handle;

    int playFinisyu6Handle;

    int hitEffectId_;
    int playHitEffectHandle_;

    int chargeEffectId_;
    int playChargeEffectHandle_;
    int transformChargeEffectId_ = -1;		// 変身中の気溜め(MagicTornade2.efkefc)

    // 変身の爆発エフェクト
    int transformEffectId_;
    int playTransformEffectHandle_;

    // かめはめ波
    int kamehameEffectId_ = -1;
    int playKamehameEffectHandle_ = -1;

    // 変身中の体のまわりのエフェクト
    int bodySparkEffectId_ = -1;
    int playBodySparkHandle_ = -1;

    // 高速移動・高速接近
    int boostMoveEffectId_ = -1;
    int playBoostMoveHandle_ = -1;
};