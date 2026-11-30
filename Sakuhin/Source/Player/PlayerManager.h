#pragma once

#include <DxLib.h>
#include "Player.h"

// プレイヤーのライフサイクル管理クラス
class PlayerManager
{
public:
    // 初期化
    void Initialize();

    // 更新
    void Update(float cameraYaw, bool isLockOnActive);

    // 描画
    void Draw() const;

    // 終了処理
    void Finalize();

    // プレイヤー位置
    VECTOR GetPlayerPosition() const;

    // プレイヤーの前方向（攻撃判定生成用）
    VECTOR GetPlayerFacingDirection() const;

    // プレイヤー攻撃状態
    AttackType GetPlayerCurrentAttack() const;
    int GetPlayerComboStep() const;
    bool IsPlayerAttackHitboxActive() const;
    bool IsPlayerAerialStarterAttackActive() const;
    float GetPlayerAttackElapsedTime() const;
    bool IsPlayerAttacking() const;

    // 敵打ち上げ後の追従ジャンプをプレイヤーへ適用
    void ApplyAerialFollowJump(float targetY);

    // 三日月斬撃（強攻撃の飛び道具）の当たり判定クエリ
    int GetPlayerActiveSlashCount() const;
    int GetPlayerMaxSlashCount() const;
    bool GetPlayerSlashHitInfo(int index, VECTOR& outCenter, float& outRadius) const;
    void ConsumePlayerSlash(int index);

    // モデル読み込み状態
    bool IsPlayerModelLoaded() const;
    const TCHAR* GetLoadedModelPath() const;

private:
    Player player_;
    bool modelLoaded_ = false;
    TCHAR loadedModelPath_[MAX_PATH] = _T("");
};
