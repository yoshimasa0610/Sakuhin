#pragma once

#include <DxLib.h>

#include "AnimationController.h"
#include "PlayerAttack.h"

// プレイヤーのアニメ関連責務を集約するクラス
class PlayerAnimation
{
public:
    PlayerAnimation();

    // 初期化 / モデル接続 / 終了
    void Initialize();
    bool BindModel(int modelHandle);
    void Finalize();

    // 毎フレーム更新
    void Update();

    // 待機・移動のループ切替
    void SwitchAnimation(bool useWalkAnimation, bool modelLoaded);

    // ロックオン時を含む移動ループ切替
    void SwitchMovementAnimation(bool modelLoaded, bool isLockOnActive, bool moveForward, bool moveBack, bool moveLeft, bool moveRight, bool isMoving);

    // 単発アクション再生（回避など）
    void PlayActionAnimation(int animIndex, float duration);

    // ダッシュ攻撃再生
    void PlayDashAttack();

    // 右クリック強攻撃（三日月斬撃）再生
    void PlayHeavyAttack();

    // 回避攻撃再生
    void PlayDodgeAttack();

    // 引き寄せ攻撃再生
    void PlayPullAttack();

    // 打ち上げ攻撃再生
    void PlayLaunchAttack();

    // 通常攻撃コンボ段の再生
    void PlayComboSegment(int step,
        bool isGrounded,
        const VECTOR& position,
        bool& isAirAttackLocked,
        VECTOR& airAttackLockPosition,
        int& comboStep,
        Attack& attack);

    // コンボ進行と終了処理
    void UpdateAttackAnimation(bool modelLoaded,
        int modelHandle,
        VECTOR& position,
        bool isGrounded,
        bool& isFallingAnimActive,
        bool& isAirAttackLocked,
        VECTOR& airAttackLockPosition,
        int& comboStep,
        bool& pendingCombo,
        Attack& attack);

    // 外部制御用のアニメ操作API
    float GetAnimTotalTime(int animIndex) const;
    bool PlaySegment(int animIndex, float startTime, float endTime, float duration, bool loop);
    bool IsPlaying() const;
    int GetCurrentAnimIndex() const;
    void SetCurrentTime(float time);

    // ロックオン時の描画向き補正込みヨー角を計算する
    float GetRenderRotationY(float baseRotationY, bool isLockOnActive, bool isDodging, bool forceLockOnFlip) const;

    // 現在再生中アニメが描画向き反転対象かどうか
    bool ShouldFlipRenderFacing() const;

    // ロックオン横移動アニメ専用の描画向き補正量を取得する
    float GetLockOnStrafeRenderYawOffset() const;

    // 主要アニメーション番号取得
    int GetJumpAnimIndex() const;
    int GetDodgeNeutralAnimIndex() const;
    int GetDodgeForwardAnimIndex() const;
    int GetDodgeLockOnRightAnimIndex() const;
    int GetDodgeLockOnLeftAnimIndex() const;

    // ジャンプ上昇区間（前半）を再生する
    void PlayJumpRise();

    // ジャンプ落下区間（後半）を再生する
    bool PlayJumpFallHalf();

    // ジャンプ落下保持位置から着地残り区間を再生する
    bool PlayJumpLandingFromHold();

    // ジャンプ落下保持フレームへ再生位置を固定する
    void HoldJumpFallFrame();

private:
    // DxLibアニメ再生本体
    AnimationController animationController_;

    // 現在が移動ループかどうか
    bool useWalkAnimation_;

    // モデル内アニメ番号テーブル
    int attackAnimIndex_;
    int walkAnimIndex_;
    int idleAnimIndex_;
    int jumpAnimIndex_;
    int dodgeNeutralAnimIndex_;
    int dodgeForwardAnimIndex_;
    int dodgeLockOnRightAnimIndex_;
    int dodgeLockOnLeftAnimIndex_;
    int dashAttackAnimIndex_;
    int strongAttackAnimIndex_;
    int dodgeAttackAnimIndex_;
    int pullAttackAnimIndex_;
    int lockOnMoveRightAnimIndex_;
    int lockOnMoveLeftAnimIndex_;
    int lockOnMoveForwardAnimIndex_;
    int lockOnMoveBackAnimIndex_;
    int launchAttackAnimIndex_;
};
