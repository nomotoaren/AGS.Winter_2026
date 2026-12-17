#pragma once
#include <string>
#include <DxLib.h>
#include <EffekseerForDXLib.h>
#include <functional>

// エフェクト(Effekseer)をまとめて扱うクラス
//   ・読み込みに失敗しても(ファイルが無い / 版が合わなくて落ちる)ゲームは止まらず、そのエフェクトだけ出ない
//   ・失敗したファイルは、出力ウィンドウに [Effect] で始まる行で出る
class EffekseerEffect
{
public:

    // シングルトン（生成・取得・削除）
    static void CreateInstance(void) { if (instance_ == nullptr) { instance_ = new EffekseerEffect(); } };
    static EffekseerEffect* GetInstance(void) { return instance_; };
    static void DeleteInstance(void) { if (instance_ != nullptr) { delete instance_; instance_ = nullptr; } }

private:

    static EffekseerEffect* instance_;

    EffekseerEffect(void) = default;
    ~EffekseerEffect(void) = default;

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

    // 初期化(全部のエフェクトを読む。読めなかったものは出ないだけ)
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
    void PlayTutorialEffect(const VECTOR& pos, float rotY) const;

    void PlayComboEffect(const VECTOR& pos, float rotY) const;
    void PlayComboEffect2(const VECTOR& pos, float rotY) const;
    void PlayComboEffect3(const VECTOR& pos, float rotY) const;
    void PlayComboEffect4(const VECTOR& pos, float rotY) const;
    void PlayComboEffect5(const VECTOR& pos, float rotY) const;
    void PlayComboEffect6(const VECTOR& pos, float rotY) const;

    void PlayHitEffect(const VECTOR& pos, float rotY) const;

    void PlaySmashHit(const VECTOR& pos, float scale) const;

    // 気溜め(useTransformColor = true のときは、変身のエフェクトと同じ色にする)
    void PlayChargeEffect(const VECTOR& pos, bool useTransformColor = false);
    void UpdateChargeEffect(const VECTOR& pos) const;
    void StopChargeEffect(void);

    // 変身の瞬間の爆発エフェクト
    void PlayTransformEffect(const VECTOR& pos) const;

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

    // 気弾(KiShot_Bullet)。弾が1発ごとに handle を持ち、毎フレーム呼ぶ
    //   handle が -1 なら出し、終わっていたら出し直す(弾が飛んでいる間はずっと出し続ける)
    //   dir は弾の進む向き。出せなければ handle は -1 のまま(そのときは弾側で代わりの絵を描く)
    void UpdateKiBullet(int& handle, const VECTOR& pos, const VECTOR& dir, float scale) const;
    void StopKiBullet(int& handle) const;

    // 気弾が敵に当たったときの衝撃(KiShot_Impact)。1回流れて自然に消える
    void PlayKiImpact(const VECTOR& pos, float scale) const;

    // ビッグバン(敵の大技)。弾(BigBang_Ball)は、気弾と同じく毎フレーム呼んで追従させる
    void UpdateBigBangBall(int& handle, const VECTOR& pos, const VECTOR& dir, float scale) const;
    void StopBigBangBall(int& handle) const;

    // ビッグバンの爆発(BigBang_Explosion)。1回流れて自然に消える
    void PlayBigBangExplosion(const VECTOR& pos, float scale) const;

    // ギガンティックボム: 警告の球(着弾点に出し続ける)と、爆発
    int PlayGiganticBall(const VECTOR& pos, float scale) const;
    void StopGiganticBall(int& handle) const;
    void PlayGiganticBlast(const VECTOR& pos, float scale) const;

    // 再生中のエフェクトをすべて止める(シーンを切り替えるときに使う)
    void StopAll(void);

    // 大きなエフェクト(ビッグバン・ギガンティックボム)が出ている間 true(プレイヤーを最前面に描き直すのに使う)
    bool IsBigEffectActive(void) const { return bigEffectFrames_ > 0; }

    // エフェクトを描いた直後に呼ぶ処理(大きなエフェクトが出ている間だけ呼ばれる)
    void SetAfterDraw(std::function<void(void)> func) { afterDraw_ = std::move(func); }
private:

    // 読み込み: 失敗したら -1(ファイルが無い / 読み込み中に落ちた)
    static int LoadEffect(const char* fileName);

    // 1回だけ流すエフェクトを、位置・向き・大きさ・速さを決めて出す。出せなければ -1
    static int PlayOnce(int effectId, const VECTOR& pos, float rotY, float scale, float speed);

    // 止める(ハンドルが有効なときだけ)
    static void StopHandle(int& handle);

    // ループさせるエフェクト(体の周り / 高速移動)の共通処理
    //   戻り値: 今フレーム、出し直したか
    static bool KeepPlaying(int effectId, int& handle, bool active, float scale);

    // エフェクトのID(読めなかったものは -1)
    int comboId_[6] = { -1, -1, -1, -1, -1, -1 };
    int tutorialId_ = -1;
    int hitId_ = -1;
    int chargeId_ = -1;
    int transformChargeId_ = -1;		// 変身中の気溜め(MagicTornade2.efkefc)
    int transformId_ = -1;				// 変身の爆発
    int kamehameId_ = -1;
    int bodySparkId_ = -1;
    int boostMoveId_ = -1;
    int kiBulletId_ = -1;				// 気弾(KiShot_Bullet.efkefc)
    int kiImpactId_ = -1;				// 気弾が当たったとき(KiShot_Impact.efkefc)
    int bigBangBallId_ = -1;			// ビッグバンの弾(BigBang_Ball.efkefc)
    int bigBangExplosionId_ = -1;		// ビッグバンの爆発(BigBang_Explosion.efkefc)
    int giganticBallId_ = -1;			// 警告の球(GiganticMeteor_Ball.efkefc)
    int giganticBlastId_ = -1;			// 爆発(GiganticMeteor_Shot.efkefc)

    // 再生中のハンドル
    int chargeHandle_ = -1;
    int kamehameHandle_ = -1;
    int bodySparkHandle_ = -1;
    int boostMoveHandle_ = -1;
    int smashHitId_ = -1;

    mutable int bigEffectFrames_ = 0;

    std::function<void(void)> afterDraw_;
};