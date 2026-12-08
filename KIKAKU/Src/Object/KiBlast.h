#pragma once
#include <DxLib.h>

class KiBlast
{
public:

	// homing: true なら、SetTarget で教えられた位置へ曲がる
	KiBlast(VECTOR pos, VECTOR dir, bool homing = false);
	~KiBlast(void);

	// 追尾する位置を教える(毎フレーム、Update の前に呼ぶ)
	void SetTarget(const VECTOR& targetPos, bool hasTarget);

	void Update(void);
	void Draw(void)const;

	bool IsDead(void) const;

	VECTOR GetPos(void) const;
	void Hit(void);

	// ---------------------------------------------------------------
	// 発射位置: キャラの右手(mixamorig:RightHand)の位置から、
	//           撃つ向き dir へ forward だけ前に出した位置を返す
	//   ・アニメの時間を設定した後(MV1SetAttachAnimTime の後)に呼ぶ
	//   ・右手のフレームが見つからなければ、モデルの位置を返す
	// ---------------------------------------------------------------
	static VECTOR GetMuzzlePos(int modelHandle, const VECTOR& dir, float forward = 10.0f);

	// 右手の位置から目標への向き(目標が無ければ fallbackDir)
	static VECTOR GetAimDir(int modelHandle, const VECTOR& targetPos, bool hasTarget, const VECTOR& fallbackDir);

	// ---------------------------------------------------------------
	// 撃つアニメ(Anim_KiBlast, 30fps / 42フレーム)の連打処理
	//   連打中は最初から再生し直さず、腕を上げたまま撃ち続ける
	//
	//   プレイヤー側で持つもの
	//     float animTime      : 気弾アニメの再生時間(フレーム)
	//     float sinceLastPress: 最後に押してからの秒数
	//     bool  queued        : 腕を上げきる前に押された(予約)
	// ---------------------------------------------------------------
	static constexpr float ANIM_FIRE = 6.0f;	// 腕が伸びきる = 気弾を出す
	static constexpr float ANIM_LOOP_BEGIN = 9.0f;	// 腕を伸ばしたままの区間
	static constexpr float ANIM_LOOP_END = 30.0f;	//   (連打中はここをループ)
	static constexpr float ANIM_TOTAL = 42.0f;	// 最後(構えに戻り終わる)
	static constexpr float KEEP_SEC = 0.5f;	// 最後に押してからこの秒数は腕を下ろさない

	// 撃つボタンが押された時に呼ぶ
	//   isPlaying: 今、気弾アニメを再生中か
	//   戻り値   : 新しいアニメ時間
	//              (isPlaying が false の時は 0 = 最初から再生してください)
	//   fire     : true なら、今すぐ気弾を出す
	static float OnShotPressed(bool isPlaying, float animTime, bool& queued, float& sinceLastPress, bool& fire);

	// 毎フレーム、アニメ時間を進めた後に呼ぶ
	//   prevTime : 進める前のアニメ時間 / animTime: 進めた後のアニメ時間
	//   戻り値   : 補正した新しいアニメ時間 (これを MV1SetAttachAnimTime に渡す)
	//   fire     : true なら、今すぐ気弾を出す
	//   ANIM_TOTAL 以上になったら撃ち終わり(待機アニメへ戻す)
	static float OnShotUpdate(float prevTime, float animTime, float deltaTime, bool& queued, float& sinceLastPress, bool& fire);

private:

	// 向きを、目標の向きへ上限つきで曲げる
	void SteerToTarget(float deltaTime);

	// 気弾のエフェクト(KiShot_Bullet)を、弾の位置・向きに合わせる / 止める
	void UpdateEffect(void);
	void StopEffect(void);

	// 右手のフレーム番号 (見つからなければ -1)
	static int FindRightHandFrame(int modelHandle);

	VECTOR pos_ = {};
	VECTOR dir_ = {};

	float speed_ = 0.0f;
	float lifeTime_ = 0.0f;
	float age_ = 0.0f;

	bool isDead_ = false;

	int effectHandle_ = -1;		// 気弾のエフェクト(出せなければ -1。そのときは球を描く)

	bool homing_ = false;
	bool lostTarget_ = false;	// 追い越したら、追尾をやめる
	bool hasTarget_ = false;
	VECTOR targetPos_ = {};

	// 見た目(エフェクトが出せないときの、代わりの球)
	static constexpr float RADIUS = 12.0f;		// 芯の半径
	static constexpr float GLOW_SCALE = 1.7f;	// 外側の光の大きさ(芯の何倍か)
};