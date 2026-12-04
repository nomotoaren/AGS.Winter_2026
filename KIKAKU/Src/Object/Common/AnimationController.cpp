#include <map>
#include <DxLib.h>
#include "../../Manager/SceneManager.h"
#include "AnimationController.h"

namespace
{
	// アニメーションファイルに複数のアニメが入っているとき、
	// 一番長いもの(=本体のモーション)の番号を返す。
	// ダミーの "Armature|..." などが混ざっていても拾わないようにする
	int FindMainAnimIndex(int animModel)
	{
		const int num = MV1GetAnimNum(animModel);

		int best = 0;
		float bestTime = -1.0f;

		for (int i = 0; i < num; i++)
		{
			const float t = MV1GetAnimTotalTime(animModel, i);
			if (t > bestTime)
			{
				bestTime = t;
				best = i;
			}
		}

		return best;
	}

	// アニメーションファイルを1回だけ読み込んでおき、以降は複製して使う
	// (ファイルを毎回読むと、変身などでモデルを作り直すときにカクつくため)
	int LoadAnimModelCached(const std::string& path)
	{
		static std::map<std::string, int> cache;

		auto it = cache.find(path);

		if (it == cache.end())
		{
			it = cache.emplace(path, MV1LoadModel(path.c_str())).first;
		}

		int dup = (it->second != -1) ? MV1DuplicateModel(it->second) : -1;

		// 元のデータが無効になっていたら(シーン切り替えなど)、読み直す
		if (dup == -1)
		{
			it->second = MV1LoadModel(path.c_str());
			dup = (it->second != -1) ? MV1DuplicateModel(it->second) : -1;
		}

		return dup;
	}

	// ---- アニメの切り替えを なめらかにつなぐ (クロスフェード) ----
	//   切り替えた瞬間に前のアニメを外すと、ポーズが1フレームで飛んでカクッとなる。
	//   前のアニメをしばらく付けたままにして、BLEND_TIME 秒かけて新しいアニメへ重みを移す。
	//   (ヘッダを変えずに済むよう、コントローラごとの状態はここで持つ)
	constexpr float BLEND_TIME = 0.18f;

	struct BlendState
	{
		int prevAttachNo = -1;	// フェードアウト中の前のアニメ
		float time = 0.0f;		// 経過時間
	};

	std::map<const AnimationController*, BlendState>& BlendStates(void)
	{
		static std::map<const AnimationController*, BlendState> states;
		return states;
	}
}

AnimationController::AnimationController(int modelId)
{
	modelId_ = modelId;

	playType_ = -1;
	isLoop_ = false;

	isStop_ = false;
	switchLoopReverse_ = 0.0f;
	endLoopSpeed_ = 0.0f;
	stepEndLoopStart_ = 0.0f;
	stepEndLoopEnd_ = 0.0f;
}

AnimationController::~AnimationController(void)
{
	// 再生中のアニメを先にモデルから外す(付いたままアニメ元を消すと例外になる)
	if (playType_ != -1 && playAnim_.attachNo >= 0)
	{
		MV1DetachAnim(modelId_, playAnim_.attachNo);
	}

	// フェードアウト中の前のアニメも外す
	auto it = BlendStates().find(this);
	if (it != BlendStates().end())
	{
		if (it->second.prevAttachNo >= 0)
		{
			MV1DetachAnim(modelId_, it->second.prevAttachNo);
		}
		BlendStates().erase(it);
	}

	for (const auto& anim : animations_)
	{
		MV1DeleteModel(anim.second.model);
	}
}

void AnimationController::Add(int type, const std::string& path, float speed)
{

	Animation anim;

	anim.model = LoadAnimModelCached(path);
	anim.animIndex = type;
	anim.speed = speed;

	if (animations_.count(type) == 0)
	{
		// 入れ替え
		animations_.emplace(type, anim);
	}
	else
	{
		// 追加
		animations_[type].model = anim.model;
		animations_[type].speed = anim.speed;
		animations_[type].animIndex = anim.animIndex;
		animations_[type].attachNo = anim.attachNo;
		animations_[type].totalTime = anim.totalTime;
	}

}

void AnimationController::Play(int type, bool isLoop,
	float startStep, float endStep, bool isStop, bool isForce)
{

	// 登録されていない種類は再生しない(空のデータで再生するとTポーズになる)
	if (animations_.count(type) == 0)
	{
		return;
	}

	if (playType_ != type || isForce) {

		BlendState& blend = BlendStates()[this];

		// まだフェードアウト中の古いアニメが残っていたら外す
		if (blend.prevAttachNo >= 0)
		{
			MV1DetachAnim(modelId_, blend.prevAttachNo);
			blend.prevAttachNo = -1;
		}

		// 同じアニメを頭から再生し直すとき (気弾の連射など) は、つながず すぐ切り替える
		const bool doBlend = (playType_ != -1 && playType_ != type);

		if (playType_ != -1)
		{
			if (doBlend)
			{
				// 前のアニメは外さずに残して、Update() でだんだん薄くする
				blend.prevAttachNo = playAnim_.attachNo;
				blend.time = 0.0f;
				MV1SetAttachAnimBlendRate(modelId_, blend.prevAttachNo, 1.0f);
			}
			else
			{
				// モデルからアニメーションを外す
				playAnim_.attachNo = MV1DetachAnim(modelId_, playAnim_.attachNo);
			}
		}

		// アニメーション種別を変更
		playType_ = type;
		playAnim_ = animations_[type];

		// 初期化
		playAnim_.step = startStep;

		// モデルにアニメーションを付ける
		const int animIdx = FindMainAnimIndex(playAnim_.model);
		playAnim_.attachNo = MV1AttachAnim(modelId_, animIdx, playAnim_.model);

		// 開始フレームの姿勢をすぐ反映する
		//   (付けた直後は 0 フレーム目の姿勢なので、Update() の前に手の位置などを取ると、ずれてしまう)
		MV1SetAttachAnimTime(modelId_, playAnim_.attachNo, playAnim_.step);

		// つなぐときは新しいアニメの重み 0 から始める
		MV1SetAttachAnimBlendRate(modelId_, playAnim_.attachNo, doBlend ? 0.0f : 1.0f);

		// アニメーション総時間の取得
		if (endStep > 0.0f)
		{
			playAnim_.totalTime = endStep;
		}
		else
		{
			playAnim_.totalTime = MV1GetAttachAnimTotalTime(modelId_, playAnim_.attachNo);

		}

		//printfDx(
		//	"ANIM type:%d totalTime:%f speed:%f\n",
		//	type,
		//	playAnim_.totalTime,
		//	playAnim_.speed
		//);

		// アニメーションループ
		isLoop_ = isLoop;

		// アニメーションしない
		isStop_ = isStop;

		stepEndLoopStart_ = -1.0f;
		stepEndLoopEnd_ = -1.0f;
		switchLoopReverse_ = 1.0f;
	}

}

void AnimationController::Update(void)
{

	// 経過時間の取得
	float deltaTime = SceneManager::GetInstance().GetDeltaTime();

	if (!isStop_)
	{
		// 再生
		playAnim_.step += (deltaTime * playAnim_.speed * switchLoopReverse_);

		// アニメーション終了判定
		bool isEnd = false;
		if (switchLoopReverse_ > 0.0f)
		{
			// 通常再生の場合
			if (playAnim_.step > playAnim_.totalTime)
			{
				isEnd = true;
			}
		}
		else
		{
			// 逆再生の場合
			if (playAnim_.step < playAnim_.totalTime)
			{
				isEnd = true;
			}
		}

		if (isEnd)
		{
			// アニメーションが終了したら
			if (isLoop_)
			{
				// ループ再生
				if (stepEndLoopStart_ > 0.0f)
				{
					// アニメーション終了後の指定フレーム再生
					switchLoopReverse_ *= -1.0f;
					if (switchLoopReverse_ > 0.0f)
					{
						playAnim_.step = stepEndLoopStart_;
						playAnim_.totalTime = stepEndLoopEnd_;
					}
					else
					{
						playAnim_.step = stepEndLoopEnd_;
						playAnim_.totalTime = stepEndLoopStart_;
					}
					playAnim_.speed = endLoopSpeed_;

				}
				else
				{
					// 通常のループ再生
					playAnim_.step = 0.0f;
				}
			}
			else
			{
				// ループしない
				playAnim_.step = playAnim_.totalTime;
			}

		}

	}

	// アニメーション設定
	MV1SetAttachAnimTime(modelId_, playAnim_.attachNo, playAnim_.step);

	// 切り替え直後: 前のアニメから新しいアニメへ重みを移す
	auto it = BlendStates().find(this);
	if (it != BlendStates().end() && it->second.prevAttachNo >= 0)
	{
		BlendState& blend = it->second;
		blend.time += deltaTime;

		float t = blend.time / BLEND_TIME;
		if (t > 1.0f) t = 1.0f;
		const float rate = t * t * (3.0f - 2.0f * t);	// 出だしと終わりをゆっくり

		MV1SetAttachAnimBlendRate(modelId_, playAnim_.attachNo, rate);
		MV1SetAttachAnimBlendRate(modelId_, blend.prevAttachNo, 1.0f - rate);

		if (t >= 1.0f)
		{
			// つなぎ終わったら前のアニメを外す
			MV1DetachAnim(modelId_, blend.prevAttachNo);
			blend.prevAttachNo = -1;
			MV1SetAttachAnimBlendRate(modelId_, playAnim_.attachNo, 1.0f);
		}
	}

}

void AnimationController::SetEndLoop(float startStep, float endStep, float speed)
{
	stepEndLoopStart_ = startStep;
	stepEndLoopEnd_ = endStep;
	endLoopSpeed_ = speed;
}

int AnimationController::GetPlayType(void) const
{
	return playType_;
}

int AnimationController::CopyPose(int modelId)
{
	if (playType_ == -1)
	{
		return -1;
	}

	Animation anim =
		animations_[playType_];

	const int animIdx = FindMainAnimIndex(anim.model);

	int attachNo =
		MV1AttachAnim(
			modelId,
			animIdx,
			anim.model
		);

	MV1SetAttachAnimTime(
		modelId,
		attachNo,
		playAnim_.step
	);

	return attachNo;
}

bool AnimationController::IsEnd(void) const
{

	bool ret = false;

	if (isLoop_)
	{
		// ループ設定されているなら、
		// 無条件で終了しないを返す
		return ret;
	}

	if (playAnim_.step >= playAnim_.totalTime)
	{
		// 再生時間を過ぎたらtrue
		return true;
	}

	return ret;

}

float AnimationController::GetPlayRate(void) const
{
	if (playAnim_.totalTime <= 0.0f)
	{
		return 0.0f;
	}

	return playAnim_.step /
		playAnim_.totalTime;
}

void AnimationController::ClearEndLoop(void)
{
	stepEndLoopStart_ = -1.0f;
	stepEndLoopEnd_ = -1.0f;
	endLoopSpeed_ = 0.0f;
	switchLoopReverse_ = 1.0f;
}