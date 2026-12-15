#pragma once

class Scene {
public:
	virtual ~Scene() {}

	virtual void Initialize() = 0; //シーン開始時の初期化
	virtual void Update() = 0;     //毎フレームの計算・入力処理
	virtual void Draw() = 0;       //毎フレームの描画処理
	virtual void Finalize() = 0;   //シーン終了時の解放処理
};
