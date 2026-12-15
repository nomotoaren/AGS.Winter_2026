#pragma once
#include <string>
#include <map>
class SceneManager;

class AnimationController
{

public:

	// アニメーションデータ
	struct Animation
	{
		int model = -1;
		int attachNo = -1;
		int animIndex = 0;
		float speed = 0.0f;
		float totalTime = 0.0f;
		float step = 0.0f;
	};

	// コンストラクタ
	AnimationController(int modelId);
	// デストラクタ
	~AnimationController(void);

	// アニメーション追加
	void Add(int type, const std::string& path, float speed);

	// アニメーション再生
	//   blendTime: 前のアニメから混ぜる時間(秒)。負なら標準(0.18秒)、0 なら混ぜずに切り替える
	void Play(int type, bool isLoop = true,
		float startStep = 0.0f, float endStep = -1.0f, bool isStop = false, bool isForce = false,
		float blendTime = -1.0f);

	void Update(void);

	// アニメーション終了後に繰り返すループステップ
	void SetEndLoop(float startStep, float endStep, float speed);

	// 終端ループ解除
	void ClearEndLoop(void);

	// 再生中のアニメーション
	int GetPlayType(void) const;

	// 現在のアニメーション姿勢を別モデルに設定
	int CopyPose(int modelId);

	// 再生終了
	bool IsEnd(void) const;

	float GetPlayRate(void) const;

private:

	// モデルのハンドルID
	int modelId_;

	// 種類別のアニメーションデータ
	std::map<int, Animation> animations_;

	int playType_;
	Animation playAnim_;

	// アニメーションをループするかしないか
	bool isLoop_;

	// アニメーションを止めたままにする
	bool isStop_;

	// アニメーション終了後に繰り返すループステップ
	float stepEndLoopStart_;
	float stepEndLoopEnd_;
	float endLoopSpeed_;

	// 逆再生
	float switchLoopReverse_;

};