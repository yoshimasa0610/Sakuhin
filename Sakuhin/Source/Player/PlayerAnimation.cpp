#include "PlayerAnimation.h"

namespace
{
    // ダッシュ攻撃は演出都合で少しスロー再生する
    constexpr float kDashAttackSlowScale = 1.8f;

    // ジャンプ再生区間の時間定義はアニメ管理側に集約する
    constexpr float kJumpRiseAnimDuration = 0.35f;
    constexpr float kJumpFallAnimDuration = 0.70f;
    constexpr float kJumpLandingAnimDuration = 0.20f;
    constexpr float kJumpFallHoldFrame = 30.0f;

    // ロックオン横移動時に正面向きを敵へ寄せるための追加ヨー補正量（約20度）
    constexpr float kLockOnStrafeRenderYawOffset = 1.50f;

    // モデル側で固定して使っているアニメーション番号
    constexpr int kKnownAttackAnimIndex = 0;
    constexpr int kKnownDodgeAttackAnimIndex = 1;
    constexpr int kKnownMoveAnimIndex = 2;
    constexpr int kKnownIdleAnimIndex = 3;
    constexpr int kKnownPullAttackAnimIndex = 4;
    constexpr int kKnownDodgeNeutralAnimIndex = 5;
    constexpr int kKnownDodgeForwardAnimIndex = 6;
    constexpr int kKnownDodgeLockOnRightAnimIndex = 7;
    constexpr int kKnownJumpAnimIndex = 8;
    constexpr int kKnownDashAttackAnimIndex = 9;
    constexpr int kKnownStrongAttackAnimIndex = 10;
    constexpr int kKnownLockOnMoveRightAnimIndex = 11;
    constexpr int kKnownLockOnMoveLeftAnimIndex = 12;
    constexpr int kKnownLockOnMoveBackAnimIndex = 13;
    constexpr int kKnownLaunchAttackAnimIndex = 14;
    constexpr int kKnownDodgeLockOnLeftAnimIndex = 15;
}

PlayerAnimation::PlayerAnimation()
    : useWalkAnimation_(false)
    , attackAnimIndex_(kKnownAttackAnimIndex)
    , walkAnimIndex_(kKnownMoveAnimIndex)
    , idleAnimIndex_(kKnownIdleAnimIndex)
    , jumpAnimIndex_(kKnownJumpAnimIndex)
    , dodgeNeutralAnimIndex_(kKnownDodgeNeutralAnimIndex)
    , dodgeForwardAnimIndex_(kKnownDodgeForwardAnimIndex)
    , dodgeLockOnRightAnimIndex_(kKnownDodgeLockOnRightAnimIndex)
    , dodgeLockOnLeftAnimIndex_(kKnownDodgeForwardAnimIndex)
    , dashAttackAnimIndex_(kKnownDashAttackAnimIndex)
    , strongAttackAnimIndex_(kKnownStrongAttackAnimIndex)
    , dodgeAttackAnimIndex_(kKnownDodgeAttackAnimIndex)
    , pullAttackAnimIndex_(kKnownPullAttackAnimIndex)
    , lockOnMoveRightAnimIndex_(kKnownMoveAnimIndex)
    , lockOnMoveLeftAnimIndex_(kKnownMoveAnimIndex)
    , lockOnMoveForwardAnimIndex_(kKnownMoveAnimIndex)
    , lockOnMoveBackAnimIndex_(kKnownMoveAnimIndex)
    , launchAttackAnimIndex_(kKnownAttackAnimIndex)
{
}

void PlayerAnimation::Initialize()
{
    // 参照アニメーション番号と再生状態を既定値へ戻す
    useWalkAnimation_ = false;
    attackAnimIndex_ = kKnownAttackAnimIndex;
    walkAnimIndex_ = kKnownMoveAnimIndex;
    idleAnimIndex_ = kKnownIdleAnimIndex;
    jumpAnimIndex_ = kKnownJumpAnimIndex;
    dodgeNeutralAnimIndex_ = kKnownDodgeNeutralAnimIndex;
    dodgeForwardAnimIndex_ = kKnownDodgeForwardAnimIndex;
    dodgeLockOnRightAnimIndex_ = kKnownDodgeLockOnRightAnimIndex;
    dodgeLockOnLeftAnimIndex_ = kKnownDodgeForwardAnimIndex;
    dashAttackAnimIndex_ = kKnownDashAttackAnimIndex;
    strongAttackAnimIndex_ = kKnownStrongAttackAnimIndex;
    dodgeAttackAnimIndex_ = kKnownDodgeAttackAnimIndex;
    pullAttackAnimIndex_ = kKnownPullAttackAnimIndex;
    lockOnMoveRightAnimIndex_ = kKnownMoveAnimIndex;
    lockOnMoveLeftAnimIndex_ = kKnownMoveAnimIndex;
    lockOnMoveForwardAnimIndex_ = kKnownMoveAnimIndex;
    lockOnMoveBackAnimIndex_ = kKnownMoveAnimIndex;
    launchAttackAnimIndex_ = kKnownAttackAnimIndex;
    animationController_.Initialize(-1);
}

bool PlayerAnimation::BindModel(int modelHandle)
{
    // 各アニメーション番号がモデル内に存在するか確認する
    const int animCount = MV1GetAnimNum(modelHandle);
    auto isValidIndex = [animCount](int index) { return index >= 0 && index < animCount; };

    // 必須のアニメーション番号を確認する
    if (!isValidIndex(kKnownAttackAnimIndex)
        || !isValidIndex(kKnownMoveAnimIndex)
        || !isValidIndex(kKnownIdleAnimIndex)
        || !isValidIndex(kKnownJumpAnimIndex)
        || !isValidIndex(kKnownDodgeAttackAnimIndex)
        || !isValidIndex(kKnownDodgeNeutralAnimIndex)
        || !isValidIndex(kKnownDodgeForwardAnimIndex)
        || !isValidIndex(kKnownDodgeLockOnRightAnimIndex)
        || !isValidIndex(kKnownDashAttackAnimIndex)
        || !isValidIndex(kKnownLaunchAttackAnimIndex))
    {
        return false;
    }

    attackAnimIndex_ = kKnownAttackAnimIndex;
    walkAnimIndex_ = kKnownMoveAnimIndex;
    idleAnimIndex_ = kKnownIdleAnimIndex;
    jumpAnimIndex_ = kKnownJumpAnimIndex;
    dodgeNeutralAnimIndex_ = kKnownDodgeNeutralAnimIndex;
    dodgeForwardAnimIndex_ = kKnownDodgeForwardAnimIndex;
    dodgeLockOnRightAnimIndex_ = kKnownDodgeLockOnRightAnimIndex;
    dodgeLockOnLeftAnimIndex_ = isValidIndex(kKnownDodgeLockOnLeftAnimIndex) ? kKnownDodgeLockOnLeftAnimIndex : dodgeLockOnRightAnimIndex_;
    dashAttackAnimIndex_ = kKnownDashAttackAnimIndex;
    strongAttackAnimIndex_ = isValidIndex(kKnownStrongAttackAnimIndex) ? kKnownStrongAttackAnimIndex : attackAnimIndex_;
    dodgeAttackAnimIndex_ = kKnownDodgeAttackAnimIndex;
    pullAttackAnimIndex_ = isValidIndex(kKnownPullAttackAnimIndex) ? kKnownPullAttackAnimIndex : attackAnimIndex_;

    // ロックオン移動アニメ番号を新しい対応へ更新する
    lockOnMoveRightAnimIndex_ = isValidIndex(kKnownLockOnMoveRightAnimIndex) ? kKnownLockOnMoveRightAnimIndex : walkAnimIndex_;
    lockOnMoveLeftAnimIndex_ = isValidIndex(kKnownLockOnMoveLeftAnimIndex) ? kKnownLockOnMoveLeftAnimIndex : walkAnimIndex_;
    lockOnMoveForwardAnimIndex_ = walkAnimIndex_;
    lockOnMoveBackAnimIndex_ = isValidIndex(kKnownLockOnMoveBackAnimIndex) ? kKnownLockOnMoveBackAnimIndex : walkAnimIndex_;

    launchAttackAnimIndex_ = kKnownLaunchAttackAnimIndex;

    animationController_.Initialize(modelHandle);
    return true;
}

void PlayerAnimation::Finalize()
{
    animationController_.Finalize();
}

void PlayerAnimation::Update()
{
    animationController_.Update();
}

void PlayerAnimation::SwitchAnimation(bool useWalkAnimation, bool modelLoaded)
{
    if (!modelLoaded)
    {
        return;
    }

    // ループ再生中は同一アニメの再アタッチを避ける
    if (useWalkAnimation_ == useWalkAnimation && animationController_.IsPlaying())
    {
        return;
    }

    useWalkAnimation_ = useWalkAnimation;

    const int animIndex = useWalkAnimation_ ? walkAnimIndex_ : idleAnimIndex_;
    const float targetDuration = useWalkAnimation_ ? 1.5f : 4.0f;
    animationController_.PlayLoop(animIndex, targetDuration);
}

void PlayerAnimation::SwitchMovementAnimation(bool modelLoaded, bool isLockOnActive, bool moveForward, bool moveBack, bool moveLeft, bool moveRight, bool isMoving)
{
    if (!modelLoaded)
    {
        return;
    }

    // ロックオン時は入力方向ごとに専用移動アニメを使い、通常時は既存の移動/待機を使う
    if (!isLockOnActive)
    {
        SwitchAnimation(isMoving, modelLoaded);
        return;
    }

    int targetAnimIndex = idleAnimIndex_;
    float targetDuration = 4.0f;
    bool useWalkState = false;

    if (moveRight)
    {
        targetAnimIndex = lockOnMoveRightAnimIndex_;
        targetDuration = 1.5f;
        useWalkState = true;
    }
    else if (moveLeft)
    {
        targetAnimIndex = lockOnMoveLeftAnimIndex_;
        targetDuration = 1.5f;
        useWalkState = true;
    }
    else if (moveBack)
    {
        targetAnimIndex = lockOnMoveBackAnimIndex_;
        targetDuration = 1.5f;
        useWalkState = true;
    }
    else if (moveForward || isMoving)
    {
        targetAnimIndex = lockOnMoveForwardAnimIndex_;
        targetDuration = 1.5f;
        useWalkState = true;
    }

    if (animationController_.IsPlaying() && animationController_.GetCurrentAnimIndex() == targetAnimIndex && useWalkAnimation_ == useWalkState)
    {
        return;
    }

    useWalkAnimation_ = useWalkState;
    animationController_.PlayLoop(targetAnimIndex, targetDuration);
}

void PlayerAnimation::PlayActionAnimation(int animIndex, float duration)
{
    animationController_.PlayOneShot(animIndex, duration);
}

void PlayerAnimation::PlayDashAttack()
{
    // ダッシュ攻撃は専用番号で再生する
    const float duration = 1.05f * kDashAttackSlowScale;
    animationController_.PlayOneShot(dashAttackAnimIndex_, duration);
}

// 右クリック強攻撃（三日月斬撃）のアニメーションを再生する
void PlayerAnimation::PlayHeavyAttack()
{
    // Attack::ExecuteHeavyAttack() の kHeavyAttackDuration と必ず同じ値にすること
    // この数値を大きくするほど、強攻撃アニメの再生がゆっくりになる
    const float duration = 2.0f;
    animationController_.PlayOneShot(strongAttackAnimIndex_, duration);
}

void PlayerAnimation::PlayDodgeAttack()
{
    // 回避攻撃は指定のアニメーション番号1で再生する
    const float duration = 1.05f * kDashAttackSlowScale;
    animationController_.PlayOneShot(dodgeAttackAnimIndex_, duration);
}

void PlayerAnimation::PlayPullAttack()
{
    const float duration = 0.85f;
    animationController_.PlayOneShot(pullAttackAnimIndex_, duration);
}

void PlayerAnimation::PlayLaunchAttack()
{
    // 打ち上げ攻撃は新規アニメーション番号14で再生する
    const float duration = 0.75f;
    animationController_.PlayOneShot(launchAttackAnimIndex_, duration);
}

void PlayerAnimation::PlayComboSegment(int step,
    bool isGrounded,
    const VECTOR& position,
    bool& isAirAttackLocked,
    VECTOR& airAttackLockPosition,
    int& comboStep,
    Attack& attack)
{
    // 空中コンボ時は現在位置を固定
    if (!isGrounded)
    {
        isAirAttackLocked = true;
        airAttackLockPosition = position;
    }
    else
    {
        isAirAttackLocked = false;
    }

    float start = 0.0f;
    float end = 0.0f;
    float targetDuration = 0.5f;

    if (step == 0)
    {
        start = 0.0f;
        end = 35.0f;
        targetDuration = 0.5f;
    }
    else if (step == 1)
    {
        start = 35.0f;
        end = 45.0f;
        targetDuration = 0.25f;
    }
    else if (step == 2)
    {
        start = 45.0f;
        end = 105.0f;
        targetDuration = 0.7f;
    }

    animationController_.PlaySegment(attackAnimIndex_, start, end, targetDuration, false);
    comboStep = step + 1;
    attack.ExecuteWeakAttack();
}

void PlayerAnimation::UpdateAttackAnimation(bool modelLoaded,
    int modelHandle,
    VECTOR& position,
    bool isGrounded,
    bool& isFallingAnimActive,
    bool& isAirAttackLocked,
    VECTOR& airAttackLockPosition,
    int& comboStep,
    bool& pendingCombo,
    Attack& attack)
{
    if (!modelLoaded || comboStep == 0)
    {
        return;
    }

    if (animationController_.IsPlaying())
    {
        return;
    }

    // コンボ入力予約があるなら次の段を再生する
    if (pendingCombo && comboStep < 3)
    {
        pendingCombo = false;
        PlayComboSegment(comboStep, isGrounded, position, isAirAttackLocked, airAttackLockPosition, comboStep, attack);
        return;
    }

    // コンボ終了時の状態を戻す
    if (modelHandle >= 0)
    {
        position = MV1GetPosition(modelHandle);
    }

    comboStep = 0;
    pendingCombo = false;
    attack.CancelAttack();
    isAirAttackLocked = false;

    if (isGrounded)
    {
        isFallingAnimActive = false;
        SwitchAnimation(false, modelLoaded);
    }
    else
    {
        // 空中でコンボが途中で終了した場合でも、段数に関わらず落下モーションへ切り替える
        isFallingAnimActive = true;
        PlayJumpFallHalf();
    }
}

float PlayerAnimation::GetAnimTotalTime(int animIndex) const
{
    return animationController_.GetAnimTotalTime(animIndex);
}

bool PlayerAnimation::PlaySegment(int animIndex, float startTime, float endTime, float duration, bool loop)
{
    return animationController_.PlaySegment(animIndex, startTime, endTime, duration, loop);
}

bool PlayerAnimation::IsPlaying() const
{
    return animationController_.IsPlaying();
}

int PlayerAnimation::GetCurrentAnimIndex() const
{
    return animationController_.GetCurrentAnimIndex();
}

void PlayerAnimation::SetCurrentTime(float time)
{
    animationController_.SetCurrentTime(time);
}

float PlayerAnimation::GetRenderRotationY(float baseRotationY, bool isLockOnActive, bool isDodging, bool forceLockOnFlip) const
{
    float renderRotationY = baseRotationY;

    // ロックオン移動時は180度反転を維持し、背中側が画面に来る向きを保つ
    // さらに横移動アニメ時は追加ヨー補正を加えて、体の正面を敵方向へ寄せる
    // 行動遷移直後だけは補助的に反転を1フレーム維持して、見た目の瞬断を抑える
    if (!isDodging && isLockOnActive && (ShouldFlipRenderFacing() || forceLockOnFlip))
    {
        // Player 側と同じ基準値 PI を使って向きを反転させる
        constexpr float kHalfTurn = 3.14159f;
        renderRotationY += kHalfTurn;

        // 横移動補正の向きを反転し、マイナス方向へ寄せる
        renderRotationY -= GetLockOnStrafeRenderYawOffset();
    }

    return renderRotationY;
}

bool PlayerAnimation::ShouldFlipRenderFacing() const
{
    // ロックオン移動のうち、前方移動だけは反転しない
    // （前方移動が逆向きに見えるため、以前の挙動へ戻す）
    const int currentAnim = animationController_.GetCurrentAnimIndex();
    return currentAnim == lockOnMoveRightAnimIndex_
        || currentAnim == lockOnMoveLeftAnimIndex_
        || currentAnim == lockOnMoveBackAnimIndex_;
}

float PlayerAnimation::GetLockOnStrafeRenderYawOffset() const
{
    // ロックオン横移動アニメ時だけ、半身になりやすい見た目を追加補正する
    // 右移動と左移動で逆方向に同量補正して、胸の向きを敵正面へ寄せる
    const int currentAnim = animationController_.GetCurrentAnimIndex();
    if (lockOnMoveRightAnimIndex_ == lockOnMoveLeftAnimIndex_)
    {
        return 0.0f;
    }

    if (currentAnim == lockOnMoveRightAnimIndex_)
    {
        return -kLockOnStrafeRenderYawOffset;
    }

    if (currentAnim == lockOnMoveLeftAnimIndex_)
    {
        return kLockOnStrafeRenderYawOffset;
    }

    return 0.0f;
}

int PlayerAnimation::GetJumpAnimIndex() const
{
    return jumpAnimIndex_;
}

int PlayerAnimation::GetDodgeNeutralAnimIndex() const
{
    return dodgeNeutralAnimIndex_;
}

int PlayerAnimation::GetDodgeForwardAnimIndex() const
{
    return dodgeForwardAnimIndex_;
}

int PlayerAnimation::GetDodgeLockOnRightAnimIndex() const
{
    return dodgeLockOnRightAnimIndex_;
}

int PlayerAnimation::GetDodgeLockOnLeftAnimIndex() const
{
    return dodgeLockOnLeftAnimIndex_;
}

void PlayerAnimation::PlayJumpRise()
{
    // ジャンプアニメ前半を固定時間で再生し、上昇モーションを安定させる
    const float jumpTotal = GetAnimTotalTime(jumpAnimIndex_);
    const float jumpHalf = (jumpTotal > 0.0f) ? (jumpTotal * 0.5f) : 0.0f;
    PlaySegment(jumpAnimIndex_, 0.0f, jumpHalf, kJumpRiseAnimDuration, false);
}

bool PlayerAnimation::PlayJumpFallHalf()
{
    // ジャンプアニメ後半を指定区間で再生し、落下中の見た目を統一する
    const float jumpTotal = GetAnimTotalTime(jumpAnimIndex_);
    if (jumpTotal <= 0.0f)
    {
        return false;
    }

    const float jumpHalf = jumpTotal * 0.5f;
    float fallStop = kJumpFallHoldFrame;
    if (fallStop < jumpHalf)
    {
        fallStop = jumpHalf;
    }
    if (fallStop > jumpTotal)
    {
        fallStop = jumpTotal;
    }

    return PlaySegment(jumpAnimIndex_, jumpHalf, fallStop, kJumpFallAnimDuration, false);
}

bool PlayerAnimation::PlayJumpLandingFromHold()
{
    // 落下保持フレームから終端までを短時間再生して着地動作へつなぐ
    const float jumpTotal = GetAnimTotalTime(jumpAnimIndex_);
    const float landingStart = (kJumpFallHoldFrame < jumpTotal) ? kJumpFallHoldFrame : jumpTotal;
    const float landingLength = jumpTotal - landingStart;
    if (landingLength <= 0.0f)
    {
        return false;
    }

    return PlaySegment(jumpAnimIndex_, landingStart, jumpTotal, kJumpLandingAnimDuration, false);
}

void PlayerAnimation::HoldJumpFallFrame()
{
    // 落下保持フレームで再生位置を固定し、空中停止時の見た目を安定させる
    SetCurrentTime(kJumpFallHoldFrame);
}
