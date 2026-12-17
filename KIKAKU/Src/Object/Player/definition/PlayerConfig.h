#pragma once

// プレイヤーの調整用の数値（PlayerConfig::機能名::定数名 で参照する）
namespace PlayerConfig
{
	// 変身
	namespace Transform
	{
		inline constexpr float ANIM_SPEED = 30.0f;			// Transform.mv1 は 30fps で作ってある
		inline constexpr float ANIM_END_STEP = 90.0f;
		inline constexpr float SWAP_STEP = 32.0f;			// モデルを差し替えるフレーム(腕を広げきったところ)
		inline constexpr float BURST_STEP = 27.0f;			// 光を出すフレーム(腕を広げ始めるところ)
		inline constexpr float MAX_TIME = 5.0f;			// 保険のタイムアウト(秒)
		inline constexpr float KI_COST = 30.0f;
		inline constexpr bool USE_CHARGE_EFFECT = false;	// 変身中に気溜めのエフェクトも出すか(出すと爆発と混ざる)
		inline constexpr float BURST_OFFSET_Y = 0.0f;		// 爆発を出す高さ(プレイヤーの位置からの差。0=足元)
		inline constexpr float START_BLEND = 0.35f;	// 待機から変身の構えへ混ぜる時間(秒)。
	}

	// 変身中に体のまわりへ出すエフェクト(BodySpark.efkefc)
	namespace BodySpark
	{
		inline constexpr float SCALE = 10.0f;			// 大きさ
		inline constexpr float OFFSET_Y = 60.0f;		// 体の中心の高さ(プレイヤーの位置からの差)
	}

	// 高速移動・高速接近のときに出すエフェクト(BoostMove.efkefc)
	namespace BoostMove
	{
		inline constexpr float SCALE = 10.0f;			// 大きさ
		inline constexpr float OFFSET_Y = 40.0f;		// 体の中心の高さ(プレイヤーの位置からの差)
		inline constexpr float YAW_OFFSET_DEG = 0.0f;	// 進む向きとずれて見えたら 180 などにする(度)
		inline constexpr float FORWARD_OFFSET = 40.0f;	// 進む向きへずらす距離(マイナスで後ろ)。輪の中心にプレイヤーが来るよう調整
		inline constexpr bool ON_CHASE = true;			// 高速接近(SPACE)のとき
		inline constexpr bool ON_RUN = true;			// 高速移動(走り / パッドのダッシュ)のとき
		inline constexpr bool ON_DODGE = true;			// 回避ステップのとき
	}

	// 高速接近（弧を描いて敵へ近づく）
	namespace Boost
	{
		inline constexpr float ARC_ANGLE = 8.0f * 3.14159265f / 180.0f;	// 最初に横へ振る角度(rad)
		inline constexpr float ARC_MIN_DISTANCE = 300.0f;	// これ以下なら弧なし
		inline constexpr float ARC_FULL_DISTANCE = 800.0f;	// これ以上なら弧を最大に
		inline constexpr float TURN_BASE = 6.0f;			// 曲がる速さ(1秒あたり)
		inline constexpr float TURN_GROW = 20.0f;
		inline constexpr float TURN_NEAR = 30.0f;
		inline constexpr float NEAR_DISTANCE = 300.0f;
		inline constexpr float COOLDOWN = 0.4f;			// 秒
		inline constexpr float STOP_DISTANCE = 90.0f;		// 敵の手前で止まる水平距離
		inline constexpr float ARRIVE_MARGIN = 10.0f;
		inline constexpr float MAX_SPEED = 90.0f;			// 1フレームの移動量の上限
		inline constexpr float DURATION_MIN = 0.35f;		// 到着までの時間(秒)
		inline constexpr float DURATION_MAX = 0.70f;
		inline constexpr float DURATION_PER_DISTANCE = 0.0002f;
		inline constexpr float INITIAL_DELAY = 0.06f;		// 秒
		inline constexpr float MAX_DURATION = 1.0f;		// 保険のタイムアウト(秒)
		inline constexpr float AFTER_IMAGE_INTERVAL = 0.03f;	// 秒
		inline constexpr bool AUTO_ATTACK = true;			// 着いたらそのまま1段目の攻撃へ
	}

	// 攻撃（届く範囲は GameScene の ATTACK_RANGE）
	namespace Attack
	{
		inline constexpr float LUNGE_TIME = 0.35f;			// 飛び込める最大時間(秒)
		inline constexpr float FOLLOW_MAX_DISTANCE = 350.0f;	// コンボ中に吸い付く距離
		inline constexpr float FOLLOW_MAX_HEIGHT = 120.0f;	// これ以上高さが離れたら吸い付かない

		inline constexpr float DISTANCE = 90.0f;			// 攻撃するときの敵との水平距離
		inline constexpr float FOLLOW_RATE = 0.25f;		// 1フレームで縮める割合
		inline constexpr float NEXT_PLAY_RATE_THRESHOLD = 1.0f;	// 最後(足の入れ替え)まで再生してから次の段へ
		inline constexpr float FINISH_GAP = 0.3f;

		// 攻撃アニメの再生速度
			inline constexpr float ANIM_SPEED = 40.0f;

		inline constexpr float COMBO8_FOLLOW_END = 15.0f / ANIM_SPEED;	// 秒
		inline constexpr float STEP_MAX_TIME = 1.2f;		// 1段が始まってからこの秒数で必ず終わらせる

		// コンボ中の瞬間移動
		inline constexpr float WARP_DISTANCE = 90.0f;		// 4,6,7段目
		inline constexpr float WARP_BACK_DISTANCE = 50.0f;	// 8段目
		inline constexpr float WARP_HEIGHT = 130.0f;		// 8段目
		inline constexpr bool COMBO8_WARP = false;

		inline constexpr int MAX_COMBO = 8;

		// 段ごとの攻撃判定時間(秒)
		inline constexpr float HIT_DELAY_F = 2.0f;		// 拳が当たってから何フレーム後に判定を出すか
		inline constexpr float HIT_LENGTH_F = 3.0f;		// 判定を出す長さ(フレーム)

		inline constexpr float HIT_FRAME[MAX_COMBO] = { 4.0f, 2.0f, 2.0f, 3.0f, 3.0f, 1.0f, 2.0f, 4.0f };

		struct HitWindow { float start; float end; };

		inline constexpr HitWindow MakeHitWindow(int i)
		{
			return { (HIT_FRAME[i] + HIT_DELAY_F) / ANIM_SPEED,
					 (HIT_FRAME[i] + HIT_DELAY_F + HIT_LENGTH_F) / ANIM_SPEED };
		}

		inline constexpr HitWindow HIT_WINDOWS[MAX_COMBO] =
		{
			MakeHitWindow(0), MakeHitWindow(1), MakeHitWindow(2), MakeHitWindow(3),
			MakeHitWindow(4), MakeHitWindow(5), MakeHitWindow(6), MakeHitWindow(7),
		};

		// アニメが終わってから、次の入力を待つ時間(秒)
		inline constexpr float COMBO_WAIT_TIME = 0.30f;

		// 各段のアニメの長さ(秒) = フレーム数 / ANIM_SPEED
		inline constexpr float STEP_ANIM_TIME[MAX_COMBO] =
		{
			15.0f / ANIM_SPEED,	// 1
			13.0f / ANIM_SPEED,	// 2
			 8.0f / ANIM_SPEED,	// 3
			14.0f / ANIM_SPEED,	// 4
			14.0f / ANIM_SPEED,	// 5
			 9.0f / ANIM_SPEED,	// 6
			10.0f / ANIM_SPEED,	// 7
			20.0f / ANIM_SPEED,	// 8
		};
	}

	namespace SmashHit
	{
		inline constexpr float EFFECT_SCALE = 1.0f;	// 8段目・バニッシュの命中エフェクトの大きさ
	}

	// 先行入力(秒)
	namespace Input
	{
		inline constexpr float BOOST_BUFFER = 0.25f;
		inline constexpr float DODGE_BUFFER = 0.20f;
		inline constexpr float KI_BUFFER = 0.25f;
	}

	// 追撃（Fキー接近）
	namespace Chase
	{
		inline constexpr float MAX_TIME = 2.5f;			// 秒
		inline constexpr float STUCK_TIME = 0.3f;			// 進めない状態がこれ続いたら終了(秒)
		inline constexpr float STUCK_MIN_MOVE = 1.0f;
		inline constexpr float ARRIVE_MARGIN = 15.0f;
		inline constexpr float HEIGHT_TOLERANCE = 50.0f;
		inline constexpr float SPEED = 18.0f;				// 1フレームの移動量
		inline constexpr float STOP_DISTANCE = 80.0f;
	}

	// ガード
	namespace Guard
	{
		inline constexpr float MAX_HP = 200.0f;
		inline constexpr float RECOVER_SPEED = 25.0f;		// 1秒あたり
		inline constexpr float RECOVER_DELAY = 2.0f;		// 秒
		inline constexpr float BREAK_TIME = 3.0f;			// 秒
		inline constexpr float BURST_KI_COST = 20.0f;
		inline constexpr float BURST_TIME = 0.5f;			// 秒
		inline constexpr float BURST_ANIM_END_STEP = 45.0f;
		inline constexpr float ANIM_HOLD_STEP = 20.0f;
		inline constexpr float VANISH_WINDOW = 1.0f;		// ガードで受けてからバニッシュを出せる時間(秒)
		inline constexpr float VANISH_KI_COST = 40.0f;
		inline constexpr float VANISH_TIME = 0.5f;			// 秒
	}

	// バニッシュアタック（敵の背後へ瞬間移動して叩き落とす）
	namespace Vanish
	{
		inline constexpr float MAX_RANGE = 1500.0f;
		inline constexpr float BEHIND_DISTANCE = 140.0f;
		inline constexpr float ABOVE_HEIGHT = 60.0f;
		inline constexpr float SIDE_ANGLE_DEG = 40.0f;		// 真後ろからずらす角度(度)
		inline constexpr float HIT_DELAY = 0.30f;			// 秒
		inline constexpr float CAMERA_CALM_TIME = 1.0f;	// 秒
		inline constexpr int   DAMAGE_RATE = 3;			// 通常攻撃の倍率
		inline constexpr float STUN = 30.0f;
		inline constexpr float KNOCK = 100.0f;
		inline constexpr float HIT_STOP = 0.10f;
		inline constexpr float SHAKE_TIME = 0.15f;
		inline constexpr float SHAKE_POWER = 8.0f;
	}

	// 気溜め
	namespace Charge
	{
		inline constexpr float END_MAX_TIME = 1.5f;		// 保険のタイムアウト(秒)
		inline constexpr float VISUAL_YAW_DEG = 0.0f;
		inline constexpr float ANIM_LOOP_START = 40.0f;
		inline constexpr float ANIM_LOOP_END = 45.0f;
		inline constexpr float ANIM_LOOP_SPEED = 5.0f;
		inline constexpr float ANIM_END_STEP = 70.0f;
	}

	// かめはめ波
	namespace Kamehame
	{
		inline constexpr float EFFECT_TIME_SCALE = 0.5f;	// エフェクトの再生速度の倍率
		inline constexpr float EFFECT_SCALE = 6.0f;		// 溜めの光の大きさ
		inline constexpr float BEAM_SCALE_XY = 10.0f;		// ビームの太さ
		inline constexpr float BEAM_SCALE_Z = 66.0f;		// ビームの長さ(BEAM_LENGTH に合わせる)
		inline constexpr float EFFECT_FORWARD = 40.0f;
		inline constexpr float EFFECT_FIRE_FRAME = 140.0f;	// ビームが出るフレーム

		inline constexpr float SHOT_TIME = 0.8f;
		inline constexpr float END_TIME = 2.4f;
		inline constexpr float HOLD_MARGIN = 0.2f;			// 相殺勝負中、終わるこの秒数前で止める
		inline constexpr float TRANSITION_TIME = 0.12f;
		inline constexpr float ANIM_LOOP_START = 40.0f;
		inline constexpr float ANIM_LOOP_END = 45.0f;
		inline constexpr float ANIM_LOOP_SPEED = 20.0f;
		inline constexpr float BEAM_LENGTH = 4000.0f;		// 当たり判定
		inline constexpr float BEAM_RADIUS = 25.0f;			// 当たり判定
		inline constexpr float KI_COST = 30.0f;
		inline constexpr float ENEMY_CENTER_HEIGHT = 30.0f;	// attackTargetPos_(足元+40)からの高さ。当たり判定の中心(足元+70)に合わせる
	}

	// ビッグバンアタック(大きな気弾を1発。敵へ飛んでいって爆発)
	namespace BigBang
	{
		inline constexpr float KI_COST = 40.0f;
		inline constexpr int DAMAGE = 2000;				// 一発ぶん(爆発に巻き込んだ敵ごとに1回)
		inline constexpr float STUN = 10.0f;
		inline constexpr float KNOCK = 40.0f;

		inline constexpr float CHARGE_TIME = 0.8f;		// 構えてから撃つまで
		inline constexpr float END_DELAY = 0.8f;		// 撃ったあと、動けるようになるまで

		inline constexpr float SPEED = 2200.0f;			// 弾の速さ
		inline constexpr float LIFE = 3.0f;				// 当たらなくても、この時間で爆発する
		inline constexpr float HOMING_TIME = 1.5f;		// 敵を追う時間
		inline constexpr float TURN = 4.0f;				// 曲がる強さ
		inline constexpr float RADIUS = 40.0f;			// 弾の当たり判定
		inline constexpr float BLAST_RADIUS = 260.0f;	// 爆発の範囲

		inline constexpr float HAND_HEIGHT = 100.0f;	// 撃つ位置
		inline constexpr float FORWARD_OFFSET = 250.0f;	// 撃つ位置
		inline constexpr float FORWARD_AIM_DIST = 1500.0f;	// 敵がいないとき、正面のこの先を狙う

		inline constexpr float BALL_EFFECT_SCALE = 0.6f;		// 弾のエフェクトの大きさ
		inline constexpr float EXPLOSION_EFFECT_SCALE = 1.0f;	// 爆発のエフェクトの大きさ

		inline constexpr float ANIM_SPEED = 50.0f;
		inline constexpr float ANIM_LOOP_START = 15.0f;
		inline constexpr float ANIM_LOOP_END = 50.0f;
		inline constexpr float ANIM_LOOP_SPEED = 5.0f;
		inline constexpr float ANIM_FIRE_STEP = 41.0f;
	}

	// 連続エネルギー弾
	namespace Barrage
	{
		inline constexpr float KI_COST = 20.0f;
		inline constexpr int SHOT_COUNT = 16;
		inline constexpr float START_DELAY = 0.5f;
		inline constexpr float INTERVAL = 0.14f;
		inline constexpr float END_DELAY = 0.6f;
		inline constexpr float RING_RADIUS = 140.0f;
		inline constexpr float AIM_RATE = 0.7f;
		inline constexpr float AIM_SPEED = 300.0f;
		inline constexpr float AIM_MAX = 250.0f;
		inline constexpr float TARGET_HEIGHT = 70.0f;
		inline constexpr float FORWARD_AIM_DIST = 800.0f;
		inline constexpr float SPEED = 2200.0f;
		inline constexpr float MIN_FLIGHT = 0.18f;
		inline constexpr float ARC = 0.08f;
		inline constexpr float LIFE = 1.5f;
		inline constexpr float RADIUS = 9.0f;
		inline constexpr float TAIL_STEP = 14.0f;
		inline constexpr float STUN = 4.0f;
	}

	// 気弾
	namespace KiShot
	{
		inline constexpr float AIM_HEIGHT = 30.0f;		// attackTargetPos_(足元+40)からの高さ。当たり判定の中心(足元+70)に合わせる
		inline constexpr float HOMING_DELAY = 0.15f;
		inline constexpr float HOMING_TURN_SPEED = 6.0f;
		inline constexpr float CHARGE_TIME = 3.0f;
		inline constexpr float FINISH_MIN_SCALE = 0.6;
		inline constexpr float HOLD_DECIDE_TIME = 0.08f;
		inline constexpr float THROW_MAX_TIME = 1.6f;		// 保険。気弾アニメ(42フレーム / 30fps = 1.4秒)が腕を下ろし終わるまで待つ
		inline constexpr float MIN_CHARGE_TIME = 0.35f;

		// 気弾アニメ(KiBlast.mv1, 30fps / 42フレーム)
		inline constexpr float ANIM_SPEED = 30.0f;			// InitAnimation の値。30 で作ったとおりの速さ
		inline constexpr float ANIM_FIRE_STEP = 6.0f;		// 腕が伸びきるフレーム(連打はここから再生し直す)
		inline constexpr float CHAIN_QUEUE_DELAY = 0.05f;	// 1発目の前に押された分を、撃ってから何秒後に出すか
		inline constexpr float CHAIN_HOLD_TIME = 0.25f;	// 連打のあと、これ以上押し続けたら溜めに入る(秒)

		// 気弾のエフェクト(KiShot_Bullet.efkefc)
		inline constexpr float IMPACT_EFFECT_SCALE = 4.0f;	// 当たったときの衝撃エフェクトの大きさ
		inline constexpr float BULLET_EFFECT_SCALE = 4.0f;	// 大きさ。弾の当たり判定(半径12)に光の玉が合う値。大きく見せたいなら上げる
	}

	// 回避ステップ
	namespace Step
	{
		inline constexpr float SPEED_START = 30.0f;
		inline constexpr float SPEED_END = 2.0f;
		inline constexpr float DURATION = 0.20f;
		inline constexpr float CHAIN_TIME = 0.18f;			// 次のステップを出せるまで(秒)
		inline constexpr float LEAN = 0.15f;			// rad (回避アニメで体を大きく倒すので 0.5 → 0.15。元に戻すなら 0.5)
		inline constexpr float LEAN_SMOOTH = 22.0f;
		inline constexpr float AFTER_IMAGE_INTERVAL = 0.014f;	// 秒

		// 回避アニメ (DodgeLeft/Right/Forward/Back.mv1, 30fps / 14フレーム)
		//   40 で再生すると、ブレーキ(9F)までが 0.22秒 = DURATION とほぼ同じになる
		inline constexpr float DODGE_ANIM_SPEED = 40.0f;
		inline constexpr float DODGE_CHAIN_STEP = 1.0f;		// 同じ向きで連続したときは初動(1F)からやり直す
		inline constexpr bool DODGE_SWAP_LR = false;		// 左右が逆に見えたら true にする
	}

	// ジャスト回避
	namespace JustDodge
	{
		inline constexpr float WINDOW = 0.16f;				// 秒
		inline constexpr float COOLDOWN = 0.6f;			// 秒
		inline constexpr float KI_GAIN = 20.0f;
		inline constexpr float BUFF_TIME = 2.0f;			// 秒
		inline constexpr float DAMAGE_RATE = 1.5f;
		inline constexpr float SLOW_TIME = 0.4f;			// 秒
		inline constexpr int SLOW_DIV = 3;					// 敵を何フレームに1回動かすか
	}

	// 移動
	namespace Move
	{
		inline constexpr float LOCK_BASIS_MIN_DISTANCE = 30.0f;	// これ以下ならカメラ基準で移動
		inline constexpr float DASH_SPEED = 14.0f;
		inline constexpr float DASH_HOLD_TIME = 0.25f;		// Step::CHAIN_TIME より長くする
	}

	// 浮遊の見た目（描画用の行列だけ傾ける）
	namespace Float
	{
		inline constexpr float BOB_AMPLITUDE = 3.0f;
		inline constexpr float BOB_SPEED = 2.0f;			// rad/秒
		inline constexpr float PIVOT_HEIGHT = 70.0f;
		inline constexpr float LEAN_PER_SPEED = 0.025f;	// rad
		inline constexpr float VERTICAL_LEAN = 0.02f;
		inline constexpr float MAX_PITCH = 0.35f;			// rad
		inline constexpr float MAX_ROLL = 0.25f;			// rad
		inline constexpr float LEAN_SMOOTH = 8.0f;
		inline constexpr float ROLL_SIGN = 1.0f;			// 逆に傾いたら -1
	}

	// 浮遊移動中の脚のポーズ（角度は度。F1 の調整モードで確認できる）
	namespace LegPose
	{
		inline constexpr float BLEND_SPEED = 6.0f;
		inline constexpr bool IN_IDLE = false;				// 止まっているときもこのポーズにするか

		inline constexpr float L_THIGH = 45.0f;
		inline constexpr float L_KNEE = 100.0f;
		inline constexpr float L_OPEN = 5.0f;
		inline constexpr float R_THIGH = 0.0f;
		inline constexpr float R_KNEE = 40.0f;
		inline constexpr float R_OPEN = 18.0f;
		inline constexpr float FOOT = 30.0f;
		inline constexpr float LEAN_RATE = 0.6f;

		inline constexpr float SIDE_SPREAD = 12.0f;
		inline constexpr float SWAY = 4.0f;

		// 向きが逆になったら -1
		inline constexpr float FORWARD_SIGN = 1.0f;
		inline constexpr float SIDE_SIGN = 1.0f;
		inline constexpr float OPEN_SIGN = 1.0f;
	}

	// テンションゲージ
	namespace Tension
	{
		inline constexpr float MAX = 100.0f;
		inline constexpr float GAIN_DEAL = 2.0f;
		inline constexpr float GAIN_TAKEN_RATE = 0.3f;		// 受けたダメージ x これ
		inline constexpr float GAIN_TAKEN_MAX = 6.0f;
		inline constexpr float GAIN_GUARD = 1.0f;
		inline constexpr float GAIN_JUST_DODGE = 25.0f;
	}

	// ヒートアップ（時間は秒）
	namespace HeatUp
	{
		inline constexpr float ACTIVATE_YAW_DEG = -75.0f;	// 度
		inline constexpr float ACTIVATE_FLASH = 0.8f;
		inline constexpr float ACTIVATE_BURST_END = 1.3f;
		inline constexpr float ACTIVATE_CLOSE_END = 2.0f;
		inline constexpr float ACTIVATE_TIME = 2.4f;
		inline constexpr float HOLD_TIME = 0.8f;
		inline constexpr float DURATION = 25.0f;
		inline constexpr float ATTACK_RATE = 1.5f;
		inline constexpr float SPEED_RATE = 1.2f;
		inline constexpr float PURSUIT_AUTO_DELAY = 0.35f;
		inline constexpr int CHAIN_MAX = 5;
	}

	// 追撃（ふっ飛ばした相手へ瞬間移動）
	namespace Pursuit
	{
		inline constexpr float WINDOW = 1.6f;				// 秒
		inline constexpr int CHAIN_MAX = 2;
		inline constexpr float DISTANCE = 120.0f;
		inline constexpr float HEIGHT = 30.0f;
		inline constexpr float MIN_HEIGHT = 100.0f;
		inline constexpr float HIT_DELAY = 0.50f;			// 秒
		inline constexpr float DASH_SPEED = 2200.0f;		// 1秒あたり
		inline constexpr int DAMAGE_RATE = 2;				// 通常攻撃の倍率
		inline constexpr float STUN = 15.0f;
		inline constexpr float KNOCK = 60.0f;
		inline constexpr float HIT_STOP = 0.08f;
		inline constexpr float SHAKE_TIME = 0.12f;
		inline constexpr float SHAKE_POWER = 6.0f;
		inline constexpr float RECOVER_TIME = 0.6f;		// 秒
	}

	// ブレイクした瞬間
	namespace Break
	{
		inline constexpr float KNOCK = 70.0f;
		inline constexpr float KNOCK_UP = 0.1f;			// 0で真横
		inline constexpr float SLOW_TIME = 1.5f;			// 秒
		inline constexpr float FREEZE_TIME = 1.8f;
	}

	// フィニッシュ気弾
	namespace Finish
	{
		inline constexpr int COUNT = 4;					// 何発目がフィニッシュか
		inline constexpr int COUNT_HEAT = 2;				// ヒートアップ中
		inline constexpr float RESET_TIME = 1.5f;			// 秒
		inline constexpr int DAMAGE = 6;
		inline constexpr float STUN = 40.0f;
		inline constexpr float KNOCK = 40.0f;
		inline constexpr float RADIUS = 38.0f;
		inline constexpr float SPEED = 26.0f;				// 1/60秒あたり
		inline constexpr float LIFE = 3.5f;
		inline constexpr float TURN = 3.0f;				// 1秒あたり
		inline constexpr float HOMING_TIME = 1.5f;
	}

	// 相殺勝負（0=負け 1=勝ち）
	namespace Clash
	{
		inline constexpr float START_RATE = 0.5f;
		inline constexpr float PUSH_PER_PRESS = 0.065f;
		inline constexpr float ENEMY_PUSH_PER_SEC = 0.20f;
		inline constexpr float HEAT_BONUS_PER_SEC = 0.12f;
		inline constexpr float MAX_TIME = 7.0f;			// 過ぎたら負け(秒)
		inline constexpr int WIN_DAMAGE = 15;				// 通常攻撃の倍率
		inline constexpr float WIN_STUN = 60.0f;
		inline constexpr float WIN_KNOCK = 100.0f;
		inline constexpr int LOSE_DAMAGE_RATE = 3;
		inline constexpr float LOSE_KNOCK = 40.0f;
		inline constexpr float POINT_MIN = 0.15f;		// ぶつかる光の位置(0=手元 1=敵)
		inline constexpr float POINT_MAX = 0.85f;
		inline constexpr float POINT_FOLLOW = 8.0f;
	}

	// カメラの揺れ(TIME = 秒, POWER = 強さ)
	namespace HitShake
	{
		inline constexpr float MELEE_TIME = 0.08f;
		inline constexpr float MELEE_POWER = 3.0f;
		inline constexpr float FINISH_TIME = 0.15f;
		inline constexpr float FINISH_POWER = 8.0f;
		inline constexpr float CRITICAL_TIME = 0.10f;
		inline constexpr float CRITICAL_POWER = 5.0f;
		inline constexpr float KI_BLAST_TIME = 0.08f;
		inline constexpr float KI_BLAST_POWER = 2.5f;
		inline constexpr float BARRAGE_TIME = 0.05f;
		inline constexpr float BARRAGE_POWER = 1.2f;
		inline constexpr float BEAM_TIME = 0.10f;
		inline constexpr float BEAM_POWER = 1.5f;
		inline constexpr float BREAK_TIME = 0.25f;
		inline constexpr float BREAK_POWER = 9.0f;

		// 受けたダメージが大きいほど強く・長く
		inline constexpr float TAKEN_TIME_MIN = 0.10f;
		inline constexpr float TAKEN_TIME_MAX = 0.30f;
		inline constexpr float TAKEN_POWER_MIN = 3.0f;
		inline constexpr float TAKEN_POWER_MAX = 12.0f;
		inline constexpr float TAKEN_FULL_RATE = 0.05f;	// 最大HPのこの割合で最大の揺れ
		inline constexpr float BARRAGE_TAKEN_RATE = 0.5f;

		inline constexpr float GUARD_TIME = 0.08f;
		inline constexpr float GUARD_POWER = 2.0f;
	}
}