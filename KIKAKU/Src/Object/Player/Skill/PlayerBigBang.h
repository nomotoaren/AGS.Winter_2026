#pragma once
#include <DxLib.h>

class PlayerBigBang
{
public:

	enum class STATE
	{
		IDLE,		// 使っていない
		CHARGE,		// 構え(撃つまで)
		END			// 撃ち終わって、動けるようになるまで
	};

	// 毎フレーム Player から渡す情報
	struct Context
	{
		float deltaTime;
		VECTOR playerPos;
		VECTOR forward;		// プレイヤーの正面
		bool hasTarget;		// ロックオンしている敵がいるか
		VECTOR targetPos;	// その敵の足元(attackTargetPos_)
	};

	PlayerBigBang(void);
	~PlayerBigBang(void);

	void Start(void);

	// 毎フレーム(撃ち終わったあとも、飛んでいる弾を動かすので呼び続ける)
	//   構え・撃ち終わりが終わったフレームだけ true を返す
	bool Update(const Context& ctx);

	// 被弾などで構えを中断する(飛んでいる弾は、そのまま飛んでいく)
	void Cancel(void);

	bool IsActive(void) const { return state_ != STATE::IDLE; }

	// 撃った瞬間に1回だけ true(アニメを撃つ動きへ切り替えるのに使う)
	bool ConsumeFired(void);

	// 弾
	bool IsBallFlying(void) const { return ballAlive_; }
	bool HasBallExpired(void) const;				// 当たらないまま時間切れ(その場で爆発させる)
	const VECTOR& GetBallPos(void) const { return ballPos_; }
	static float BallRadius(void);

	// 弾を消して、爆発のエフェクトを出す(GameScene が、当たったと判断したときに呼ぶ)
	void Explode(void);

	// 弾のエフェクトを止める
	void StopEffect(void);

private:

	void Fire(const Context& ctx);
	void UpdateBall(const Context& ctx);

	STATE state_;
	float timer_;
	bool firedFlag_;

	bool ballAlive_;
	VECTOR ballPos_;
	VECTOR ballDir_;
	float ballAge_;
	int ballFxHandle_;
};