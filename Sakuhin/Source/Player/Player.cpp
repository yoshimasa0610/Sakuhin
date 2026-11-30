#include "Player.h"

#include <cmath>
#include <tchar.h>

namespace
{
    // ダッシュ攻撃だけ再生と判定を少しゆっくりにする
    constexpr float kDashAttackSlowScale = 1.8f;

    // モデル表示と向きの基準
    // FBX の単位スケール変更後は等倍だと極端に小さいため、ゲーム内表示用に拡大して使う
    constexpr float kModelScale = 125.0f;
    constexpr float kDefaultRotationY = 3.14159f;

    // 接地判定と床範囲
    constexpr float kGroundY = 0.0f;
    constexpr float kFloorMinX = -3000.0f;
    constexpr float kFloorMaxX = 3000.0f;
    constexpr float kFloorMinZ = -3000.0f;
    constexpr float kFloorMaxZ = 3000.0f;

    // 空中挙動
    constexpr float kFallingGravityScale = 0.30f;

    // 行動中の微移動量
    constexpr float kDodgeMoveScale = 1.32f;
    constexpr float kAttackMoveScale = 0.18f;
    // Shiftダッシュ時の移動倍率
    constexpr float kDashMoveScale = 2.0f;
    // ダッシュ攻撃の前進量と有効時間
    constexpr float kDashAttackMoveSpeed = 12.0f;
    constexpr float kDashAttackMoveDuration = 0.25f * kDashAttackSlowScale;
    // 回避攻撃の再生時間
    constexpr float kDodgeAttackAnimDuration = 1.05f * kDashAttackSlowScale;
    // 回避アニメの再生時間
    constexpr float kDodgeAnimDuration = 0.5f;

    // 回避後の回避攻撃受付時間
    constexpr float kDodgeAttackGraceDuration = 1.0f;

    // 攻撃後隙
    constexpr float kNormalAttackRecoveryDuration = 0.18f;
    constexpr float kDodgeAttackRecoveryDuration = 0.50f;

    // 三段目コンボの当たり判定遅延（3段目再生中に確実に当たり判定が出る値）
    constexpr float kThirdComboHitDelay = 0.50f;

    // ダッシュ攻撃の当たり判定有効区間
    constexpr float kDashAttackHitStart = 0.50f * kDashAttackSlowScale;
    constexpr float kDashAttackHitEnd = 0.75f * kDashAttackSlowScale;

    // 左クリック長押しでエリアル始動攻撃を出す閾値
    constexpr float kAerialStarterHoldThreshold = 0.30f;

    // 空中攻撃時のふわふわ挙動
    constexpr float kAirAttackRiseGravityScale = 0.68f;
    constexpr float kAirAttackFallGravityScale = 0.24f;
    constexpr float kAirAttackLiftVelocity = 82.0f;

    // 右クリック強攻撃（三日月斬撃）関連
    constexpr float kHeavyAttackRecoveryDuration = 0.35f;
    // 斬撃を発射するタイミング（アニメ経過時間・秒）
    // 腕を振った瞬間（アニメ中盤）に発生させたいので、この数値を変えることで
    // 発生タイミングを前後にずらせる（PlayerAttack.cpp の kHeavyAttackDuration が基準）
    constexpr float kSlashSpawnTime = 0.6f;
    // 斬撃の飛行速度・寿命・当たり半径
    constexpr float kSlashSpeed = 24.0f;
    constexpr float kSlashLifeTime = 0.8f;
    constexpr float kSlashHitRadius = 48.0f;
    // 斬撃の見た目サイズ（三日月の幅と厚み）
    constexpr float kSlashWidth = 70.0f;
    constexpr float kSlashHeight = 90.0f;

    // プレイヤーの攻撃判定を描画する
    void DrawAttackHitboxes(const VECTOR& position, const VECTOR& facingDirection, AttackType currentAttack, int comboStep, float attackElapsedTime)
    {
        VECTOR attackDir = VGet(facingDirection.x, 0.0f, facingDirection.z);
        const float dirLen = std::sqrt(attackDir.x * attackDir.x + attackDir.z * attackDir.z);
        if (dirLen > 0.0001f)
        {
            attackDir.x /= dirLen;
            attackDir.z /= dirLen;
        }
        else
        {
            attackDir = VGet(0.0f, 0.0f, 1.0f);
        }

        const VECTOR rightDir = VGet(attackDir.z, 0.0f, -attackDir.x);

        // ダッシュ攻撃は前方と右側に広めの判定を出す
        if (currentAttack == AttackType::StrongAttack && comboStep == 0)
        {
            const bool isActive = attackElapsedTime >= kDashAttackHitStart && attackElapsedTime <= kDashAttackHitEnd;
            if (!isActive)
            {
                return;
            }

            const VECTOR swordCenter = VGet(
                position.x + attackDir.x * 92.0f + rightDir.x * 48.0f,
                position.y + 94.0f,
                position.z + attackDir.z * 92.0f + rightDir.z * 48.0f);

            const VECTOR frontCenter = VGet(
                position.x + attackDir.x * 62.0f,
                position.y + 90.0f,
                position.z + attackDir.z * 62.0f);

            const int swordColor = GetColor(80, 200, 255);
            const int frontColor = GetColor(255, 160, 80);
            DrawSphere3D(swordCenter, 52.0f, 12, swordColor, swordColor, FALSE);
            DrawSphere3D(frontCenter, 36.0f, 12, frontColor, frontColor, FALSE);
            return;
        }

        // 回避攻撃は1番アニメを使い、前方に少し大きめの判定を出す
        if (currentAttack == AttackType::DodgeAttack)
        {
            const VECTOR dodgeCenter = VGet(
                position.x + attackDir.x * 86.0f,
                position.y + 92.0f,
                position.z + attackDir.z * 86.0f);

            const int dodgeColor = GetColor(255, 120, 220);
            DrawSphere3D(dodgeCenter, 42.0f, 12, dodgeColor, dodgeColor, FALSE);
            return;
        }

        // 通常コンボは段ごとに少し位置を変えて判定を出す
        if (comboStep > 0)
        {
            if (comboStep == 3 && attackElapsedTime < kThirdComboHitDelay)
            {
                return;
            }

            const float forward = (comboStep == 1) ? 78.0f : ((comboStep == 2) ? 84.0f : 92.0f);
            const float radius = (comboStep == 1) ? 34.0f : ((comboStep == 2) ? 38.0f : 44.0f);
            const VECTOR center = VGet(
                position.x + attackDir.x * forward,
                position.y + 90.0f,
                position.z + attackDir.z * forward);

            const int comboColor = GetColor(255, 220, 40);
            DrawSphere3D(center, radius, 12, comboColor, comboColor, FALSE);
        }
    }
}

// コンストラクタ：初期値設定
Player::Player()
    : position_(VGet(0.0f, 0.0f, 0.0f))
    , moveSpeed_(4.0f)
    , modelRotationY_(kDefaultRotationY)
    , modelHandle_(-1)
    , modelLoaded_(false)
    , previousMouseInput_(0)
    , comboStep_(0)
    , pendingCombo_(false)
    , isJumping_(false)
    , isDodging_(false)
    , isFallingAnimActive_(false)
    , actionTimer_(0.0f)
    , jumpHeight_(0.0f)
    , verticalVelocity_(0.0f)
    , gravity_(-650.0f)
    , jumpStartVelocity_(620.0f)
    , isGrounded_(true)
    , isAirAttackLocked_(false)
    , airAttackLockPosition_(VGet(0.0f, 0.0f, 0.0f))
    , canDodgeAttack_(false)
    , dodgeAttackGraceTimer_(0.0f)
    , attackRecoveryTimer_(0.0f)
    , pendingDodgeAttackRecovery_(false)
    , pendingHeavyAttackRecovery_(false)
    , queuedDodgeAttack_(false)
    , attackHoldTimer_(0.0f)
    , wasAttackHeld_(false)
    , longPressAttackTriggered_(false)
    , isAerialStarterAttack_(false)
    , isFollowingAerialTarget_(false)
    , aerialTargetY_(0.0f)
    , comboStepElapsedTime_(0.0f)
    , prevComboStepForHitbox_(0)
    , prevComboStepForAirFloat_(0)
    , previousKeyInput_(0)
    , isDodgeMirrorActive_(false)
    , isBackDodgeFlipActive_(false)
    , isDodgeAttackMotionActive_(false)
{
}

// プレイヤー状態の初期化
void Player::Initialize()
{
    position_ = VGet(0.0f, 0.0f, 0.0f);
    modelRotationY_ = kDefaultRotationY;
    attack_.Initialize();
    playerAnimation_.Initialize();
    comboStep_ = 0;
    pendingCombo_ = false;
    isJumping_ = false;
    isDodging_ = false;
    isFallingAnimActive_ = false;
    actionTimer_ = 0.0f;
    jumpHeight_ = 0.0f;
    verticalVelocity_ = 0.0f;
    gravity_ = -650.0f;
    jumpStartVelocity_ = 620.0f;
    isGrounded_ = true;
    isAirAttackLocked_ = false;
    airAttackLockPosition_ = VGet(0.0f, 0.0f, 0.0f);
    canDodgeAttack_ = false;
    dodgeAttackGraceTimer_ = 0.0f;
    attackRecoveryTimer_ = 0.0f;
    pendingDodgeAttackRecovery_ = false;
    pendingHeavyAttackRecovery_ = false;
    queuedDodgeAttack_ = false;
    attackHoldTimer_ = 0.0f;
    wasAttackHeld_ = false;
    longPressAttackTriggered_ = false;
    isAerialStarterAttack_ = false;
    isFollowingAerialTarget_ = false;
    aerialTargetY_ = 0.0f;
    comboStepElapsedTime_ = 0.0f;
    prevComboStepForHitbox_ = 0;
    prevComboStepForAirFloat_ = 0;
    previousMouseInput_ = 0;
    previousKeyInput_ = 0;
    isDodgeMirrorActive_ = false;
    isBackDodgeFlipActive_ = false;
    isDodgeAttackMotionActive_ = false;

    for (auto& slash : slashProjectiles_)
    {
        slash = SlashProjectile();
    }
    heavyAttackSlashSpawned_ = false;
}

// モデル読み込み
bool Player::LoadModel(const TCHAR* modelPath)
{
    Finalize();

    modelHandle_ = MV1LoadModel(modelPath);
    if (modelHandle_ < 0)
    {
        modelLoaded_ = false;
        return false;
    }

    if (!playerAnimation_.BindModel(modelHandle_))
    {
        MV1DeleteModel(modelHandle_);
        modelHandle_ = -1;
        modelLoaded_ = false;
        return false;
    }

    MV1SetScale(modelHandle_, VGet(kModelScale, kModelScale, kModelScale));
    MV1SetPosition(modelHandle_, position_);
    MV1SetRotationXYZ(modelHandle_, VGet(0.0f, modelRotationY_, 0.0f));

    // ヘルメット貫通対策：頭部に関連するフレームを非表示化する
    // ※ 立方体/白板はゲーム内で使うため、ここでは非表示にしない
    {
        const TCHAR* hiddenHeadFrameCandidates[] =
        {
            _T("mixamorig_Head"),
            _T("mixamorig_Neck"),
            _T("mixamorig_LeftEye"),
            _T("mixamorig_RightEye"),
            _T("mixamorig_HeadTop_End"),
            _T("Head"),
            _T("head")
        };

        for (const auto& frameName : hiddenHeadFrameCandidates)
        {
            const int frameIndex = MV1SearchFrame(modelHandle_, frameName);
            if (frameIndex >= 0)
            {
                MV1SetFrameVisible(modelHandle_, frameIndex, FALSE);
            }
        }
    }

    modelLoaded_ = true;
    playerAnimation_.SwitchAnimation(false, modelLoaded_);
    return true;
}

// 毎フレーム更新（入力・物理・アニメ・モデル同期）
void Player::Update(float cameraYaw, bool isLockOnActive)
{
    const float deltaTime = 1.0f / 60.0f;
    bool animationUpdatedInAction = false;
    bool airPhysicsApplied = false;
    bool landedThisFrame = false;
    // 回避攻撃後隙をこのフレームで確定したかどうかを保持する
    bool appliedDodgeAttackRecoveryThisFrame = false;
    const bool wasAttackingAtFrameStart = attack_.IsAttacking() || comboStep_ > 0;
    // ロックオン中の向き再同期に使うため、フレーム開始時の行動中状態を保持する
    const bool wasInActionAtFrameStart = isDodging_ || isJumping_ || wasAttackingAtFrameStart;
    // 行動遷移直後の1フレームだけ反転を保持するためのフラグ
    bool forceLockOnFlipThisFrame = false;
    // StrongAttack は通常強攻撃ではなくダッシュ攻撃として使う
    const bool isDashAttackActiveAtFrameStart = attack_.GetCurrentAttack() == AttackType::StrongAttack && comboStep_ == 0;

    // ロックオン移動アニメ中だけ、見た目の向きを180度反転して表示補正する
    // ロックオン向き補正を含む描画ヨー角はアニメ管理側へ委譲する
    auto GetRenderRotationY = [this, isLockOnActive, &forceLockOnFlipThisFrame]()
    {
        return playerAnimation_.GetRenderRotationY(
            modelRotationY_,
            isLockOnActive,
            isDodging_,
            forceLockOnFlipThisFrame);
    };

    // コンボ段ごとの経過時間を更新（段が変わったら0に戻す）
    if (comboStep_ > 0)
    {
        if (prevComboStepForHitbox_ != comboStep_)
        {
            prevComboStepForHitbox_ = comboStep_;
            comboStepElapsedTime_ = 0.0f;
        }
        else
        {
            comboStepElapsedTime_ += deltaTime;
        }
    }
    else
    {
        prevComboStepForHitbox_ = 0;
        comboStepElapsedTime_ = 0.0f;
    }

    // 空中コンボ段が進むたびに少し浮き上がる
    if (!isGrounded_ && comboStep_ > 0)
    {
        if (prevComboStepForAirFloat_ != comboStep_)
        {
            verticalVelocity_ = kAirAttackLiftVelocity;
            prevComboStepForAirFloat_ = comboStep_;
        }
    }
    else
    {
        prevComboStepForAirFloat_ = 0;
    }

    if (attackRecoveryTimer_ > 0.0f)
    {
        attackRecoveryTimer_ -= deltaTime;
        if (attackRecoveryTimer_ < 0.0f)
        {
            attackRecoveryTimer_ = 0.0f;
        }
    }

    if (canDodgeAttack_)
    {
        dodgeAttackGraceTimer_ -= deltaTime;
        if (dodgeAttackGraceTimer_ <= 0.0f)
        {
            canDodgeAttack_ = false;
            dodgeAttackGraceTimer_ = 0.0f;
            queuedDodgeAttack_ = false;
        }
    }

    // カメラ向きに合わせてプレイヤーの向きを更新（回避中とダッシュ攻撃中は維持）
    if (!isDodging_ && !isDashAttackActiveAtFrameStart)
    {
        modelRotationY_ = cameraYaw + kDefaultRotationY;
    }

    // 接地判定と着地イベント更新
    auto ClampToGround = [this, &landedThisFrame]()
    {
        const bool onFloorArea = (position_.x >= kFloorMinX && position_.x <= kFloorMaxX
            && position_.z >= kFloorMinZ && position_.z <= kFloorMaxZ);

        const bool wasGrounded = isGrounded_;
        if (onFloorArea && position_.y <= kGroundY)
        {
            position_.y = kGroundY;
            verticalVelocity_ = 0.0f;
            isGrounded_ = true;
            jumpHeight_ = 0.0f;
            isJumping_ = false;
            if (!wasGrounded)
            {
                landedThisFrame = true;
            }
        }
        else
        {
            isGrounded_ = false;
            jumpHeight_ = (position_.y > kGroundY) ? (position_.y - kGroundY) : 0.0f;
        }
    };

    // 空中物理（上昇/落下）
    auto ApplyAirPhysics = [this, deltaTime]()
    {
        const float gravityScale = (verticalVelocity_ < 0.0f) ? kFallingGravityScale : 1.0f;
        verticalVelocity_ += gravity_ * gravityScale * deltaTime;
        position_.y += verticalVelocity_ * deltaTime;
    };

    // 床範囲外なら落下開始
    if (isGrounded_)
    {
        const bool onFloorArea = (position_.x >= kFloorMinX && position_.x <= kFloorMaxX
            && position_.z >= kFloorMinZ && position_.z <= kFloorMaxZ);
        if (!onFloorArea)
        {
            isGrounded_ = false;
        }
    }

    // ジャンプ中・回避中のアクション処理
    if (isJumping_ || isDodging_)
    {
        actionTimer_ += deltaTime;

        if (isJumping_)
        {
            // 空中攻撃中は水平位置を固定しつつ、ふわふわ落下させる
            if (isAirAttackLocked_)
            {
                position_.x = airAttackLockPosition_.x;
                position_.z = airAttackLockPosition_.z;

                const float gravityScale = (verticalVelocity_ < 0.0f)
                    ? kAirAttackFallGravityScale
                    : kAirAttackRiseGravityScale;
                verticalVelocity_ += gravity_ * gravityScale * deltaTime;
                position_.y += verticalVelocity_ * deltaTime;

                ClampToGround();
                if (isGrounded_)
                {
                    isAirAttackLocked_ = false;
                }
                else
                {
                    airAttackLockPosition_.y = position_.y;
                }

                airPhysicsApplied = true;
            }
            else
            {
                ApplyAirPhysics();
                airPhysicsApplied = true;

                // エリアル追従ジャンプ中は目標高度まで到達したら上昇を止める
                if (isFollowingAerialTarget_ && position_.y >= aerialTargetY_)
                {
                    position_.y = aerialTargetY_;
                    verticalVelocity_ = 0.0f;
                    isFollowingAerialTarget_ = false;
                }

                ClampToGround();

                if (isGrounded_)
                {
                    actionTimer_ = 0.0f;
                    isFollowingAerialTarget_ = false;
                }
            }
        }
        else if (isDodging_)
        {
            // 回避攻撃中は回避アニメより長く維持する
            const float animDuration = (attack_.GetCurrentAttack() == AttackType::DodgeAttack)
                ? kDodgeAttackAnimDuration
                : kDodgeAnimDuration;

            if (modelHandle_ >= 0)
            {
                position_ = MV1GetPosition(modelHandle_);
                ClampToGround();
            }

            // 回避状態はアニメ再生時間を基準に必ず終了させる
            // （攻撃状態フラグに依存すると、遷移が詰まって上書き/停止に見えることがあるため）
            if (actionTimer_ >= animDuration)
            {
                // 回避終了前に状態を保持し、回避攻撃時だけ専用の後隙開始処理を行う
                const bool wasDodgeAttackMotion = isDodgeAttackMotionActive_;

                isDodging_ = false;
                isDodgeMirrorActive_ = false;
                isBackDodgeFlipActive_ = false;
                actionTimer_ = 0.0f;

                if (wasDodgeAttackMotion)
                {
                    // 回避攻撃はモーションが完全終了してから0.5秒の後隙を開始する
                    attackRecoveryTimer_ = kDodgeAttackRecoveryDuration;
                    appliedDodgeAttackRecoveryThisFrame = true;
                    isDodgeAttackMotionActive_ = false;
                }

                if (isGrounded_)
                {
                    // 回避終了時点の入力を使って、移動/待機アニメへ即時復帰する
                    const bool moveForwardInputNow = CheckHitKey(KEY_INPUT_W) != 0;
                    const bool moveBackInputNow = CheckHitKey(KEY_INPUT_S) != 0;
                    const bool moveLeftInputNow = CheckHitKey(KEY_INPUT_A) != 0;
                    const bool moveRightInputNow = CheckHitKey(KEY_INPUT_D) != 0;
                    const bool isMovingNow = moveForwardInputNow || moveBackInputNow || moveLeftInputNow || moveRightInputNow;
                    playerAnimation_.SwitchMovementAnimation(
                        modelLoaded_,
                        isLockOnActive,
                        moveForwardInputNow,
                        moveBackInputNow,
                        moveLeftInputNow,
                        moveRightInputNow,
                        isMovingNow);
                }
            }
        }

        playerAnimation_.Update();
        animationUpdatedInAction = true;

        // モデル位置の設定
        if (modelHandle_ >= 0)
        {
            // 左回避だけ右回避アニメを左右反転して使う
            const float dodgeScaleX = (isDodging_ && isDodgeMirrorActive_) ? -kModelScale : kModelScale;
            MV1SetScale(modelHandle_, VGet(dodgeScaleX, kModelScale, kModelScale));

            if (isJumping_)
            {
                MV1SetPosition(modelHandle_, position_);
                MV1SetRotationXYZ(modelHandle_, VGet(0.0f, GetRenderRotationY(), 0.0f));
            }
            else if (isDodging_)
            {
                MV1SetRotationXYZ(modelHandle_, VGet(0.0f, GetRenderRotationY(), 0.0f));
            }
        }
    }

    // 通常移動入力（カメラ基準）
    VECTOR move = VGet(0.0f, 0.0f, 0.0f);
    // Shift はダッシュ用に使う
    const bool isShiftPressed = CheckHitKey(KEY_INPUT_LSHIFT) || CheckHitKey(KEY_INPUT_RSHIFT);

    const VECTOR cameraForward = VGet(std::sin(cameraYaw), 0.0f, std::cos(cameraYaw));
    const VECTOR cameraRight = VGet(std::cos(cameraYaw), 0.0f, -std::sin(cameraYaw));

    if (CheckHitKey(KEY_INPUT_W))
    {
        move.x += cameraForward.x;
        move.z += cameraForward.z;
    }
    if (CheckHitKey(KEY_INPUT_S))
    {
        move.x -= cameraForward.x;
        move.z -= cameraForward.z;
    }
    if (CheckHitKey(KEY_INPUT_A))
    {
        move.x -= cameraRight.x;
        move.z -= cameraRight.z;
    }
    if (CheckHitKey(KEY_INPUT_D))
    {
        move.x += cameraRight.x;
        move.z += cameraRight.z;
    }

    const float length = std::sqrt(move.x * move.x + move.z * move.z);
    const bool isMoving = (length > 0.0f);

    // ジャンプ入力
    int currentKeyInput = 0;
    if (CheckHitKey(KEY_INPUT_SPACE)) currentKeyInput |= 1;
    if (CheckHitKey(KEY_INPUT_W)) currentKeyInput |= 2;
    if (CheckHitKey(KEY_INPUT_S)) currentKeyInput |= 4;
    if (CheckHitKey(KEY_INPUT_A)) currentKeyInput |= 8;
    if (CheckHitKey(KEY_INPUT_D)) currentKeyInput |= 16;
    // 回避は左Ctrlで受け付ける
    if (CheckHitKey(KEY_INPUT_LCONTROL)) currentKeyInput |= 32;
    if (CheckHitKey(KEY_INPUT_Q)) currentKeyInput |= 64;

    const bool spacePressed = (currentKeyInput & 1) && !(previousKeyInput_ & 1);
    const bool hasMoveKeyInput = (currentKeyInput & (2 | 4 | 8 | 16)) != 0;
    const bool ctrlPressed = (currentKeyInput & 32) && !(previousKeyInput_ & 32);
    const bool qPressed = (currentKeyInput & 64) && !(previousKeyInput_ & 64);

    // ロックオン移動アニメを方向別に切り替えるための入力状態
    const bool moveForwardInput = (currentKeyInput & 2) != 0;
    const bool moveBackInput = (currentKeyInput & 4) != 0;
    const bool moveLeftInput = (currentKeyInput & 8) != 0;
    const bool moveRightInput = (currentKeyInput & 16) != 0;

    int currentAttackInput = 0;
    if ((GetMouseInput() & MOUSE_INPUT_LEFT) != 0)
    {
        currentAttackInput |= 1;
    }
    if ((GetMouseInput() & MOUSE_INPUT_RIGHT) != 0)
    {
        currentAttackInput |= 2;
    }
    const bool attackPressed = (currentAttackInput & 1) && !(previousMouseInput_ & 1);
    const bool attackHeld = (currentAttackInput & 1) != 0;
    const bool attackReleased = !(currentAttackInput & 1) && (previousMouseInput_ & 1);

    // 右クリックで強攻撃（三日月斬撃）を発動する
    const bool heavyAttackPressed = (currentAttackInput & 2) && !(previousMouseInput_ & 2);

    // Shift を押しながら移動入力がある間だけダッシュ扱いにする
    const bool isDashing = isShiftPressed
        && isMoving
        && !isDodging_
        && !isJumping_
        && isGrounded_
        && attackRecoveryTimer_ <= 0.0f
        && !attack_.IsAttacking()
        && comboStep_ == 0;

    // 左クリック長押し時間を計測（エリアル始動判定に使用）
    if (attackHeld)
    {
        if (!wasAttackHeld_)
        {
            attackHoldTimer_ = 0.0f;
            longPressAttackTriggered_ = false;
        }
        attackHoldTimer_ += deltaTime;
    }

    // 回避中に攻撃を押したら、回避攻撃をバッファしておく
    if (isDodging_ && attackPressed)
    {
        queuedDodgeAttack_ = true;
        canDodgeAttack_ = true;
        dodgeAttackGraceTimer_ = kDodgeAttackGraceDuration;
    }

    // ダッシュ攻撃はShiftダッシュ中の攻撃入力時だけ発動する
    const bool shouldTriggerDodgeAttack =
        isDashing
        && attackPressed
        && !isDodging_
        && !attack_.IsAttacking()
        && comboStep_ == 0
        && !isJumping_;

    // 回避中に攻撃を押した場合も回避攻撃を出す
    const bool shouldTriggerDodgeAttackDuringDodge =
        isDodging_
        && canDodgeAttack_
        && attackPressed;

    // バッファされた回避攻撃を回避終了後に発動する
    const bool shouldTriggerBufferedDodgeAttack =
        queuedDodgeAttack_
        && canDodgeAttack_
        && !isDodging_
        && !attack_.IsAttacking()
        && comboStep_ == 0
        && isGrounded_
        && attackRecoveryTimer_ <= 0.0f;

    // 長押しエリアル始動攻撃（1段目のみ）"
    const bool canStartAerialStarter =
        attackHeld
        && !longPressAttackTriggered_
        && attackHoldTimer_ >= kAerialStarterHoldThreshold
        && !isDodging_
        && !attack_.IsAttacking()
        && comboStep_ == 0
        && isGrounded_
        && attackRecoveryTimer_ <= 0.0f;

    // 右クリック強攻撃（三日月斬撃）: 地上で行動中でなければ発動できる
    const bool shouldTriggerHeavyAttack =
        heavyAttackPressed
        && !isDodging_
        && !attack_.IsAttacking()
        && comboStep_ == 0
        && isGrounded_
        && attackRecoveryTimer_ <= 0.0f;

    // 短押し（閾値未満で離した）で通常1段目を開始
    const bool shouldStartNormalComboFromShortClick =
        attackReleased
        && !longPressAttackTriggered_
        && attackHoldTimer_ > 0.0f
        && attackHoldTimer_ < kAerialStarterHoldThreshold
        && !isDodging_
        && !attack_.IsAttacking()
        && comboStep_ == 0
        && attackRecoveryTimer_ <= 0.0f;

    // 攻撃入力とコンボ予約
    if (shouldTriggerDodgeAttack)
    {
        queuedDodgeAttack_ = false;
        canDodgeAttack_ = false;
        dodgeAttackGraceTimer_ = 0.0f;
        pendingCombo_ = false;
        comboStep_ = 0;
        isAirAttackLocked_ = false;
        pendingDodgeAttackRecovery_ = true;
        isAerialStarterAttack_ = false;

        // ダッシュ中に攻撃を出した瞬間の移動方向へ向きを固定する
        // これにより、ダッシュ攻撃がプレイヤーの向いている方向へ素直に出る
        if (length > 0.0f)
        {
            const float moveX = move.x / length;
            const float moveZ = move.z / length;
            modelRotationY_ = static_cast<float>(std::atan2(moveX, moveZ)) + kDefaultRotationY;
        }

        attack_.ExecuteStrongAttack();
        playerAnimation_.PlayDashAttack();
    }
    else if (shouldTriggerDodgeAttackDuringDodge || shouldTriggerBufferedDodgeAttack)
    {
        queuedDodgeAttack_ = false;
        canDodgeAttack_ = false;
        dodgeAttackGraceTimer_ = 0.0f;
        pendingCombo_ = false;
        comboStep_ = 0;
        isAirAttackLocked_ = false;
        pendingDodgeAttackRecovery_ = true;
        isAerialStarterAttack_ = false;
        // 回避攻撃専用の移動禁止状態を開始する
        isDodgeAttackMotionActive_ = true;

        // 回避中の向きをそのまま使って回避攻撃を出す
        attack_.ExecuteDodgeAttack();
        playerAnimation_.PlayDodgeAttack();
    }
    else if (shouldTriggerHeavyAttack)
    {
        queuedDodgeAttack_ = false;
        canDodgeAttack_ = false;
        dodgeAttackGraceTimer_ = 0.0f;
        pendingCombo_ = false;
        isAirAttackLocked_ = false;
        isAerialStarterAttack_ = false;
        pendingDodgeAttackRecovery_ = false;
        pendingHeavyAttackRecovery_ = true;

        // 入力中の移動方向があればその方向へ、無ければ現在の向きのまま出す
        if (length > 0.0f)
        {
            const float moveX = move.x / length;
            const float moveZ = move.z / length;
            modelRotationY_ = static_cast<float>(std::atan2(moveX, moveZ)) + kDefaultRotationY;
        }

        attack_.ExecuteHeavyAttack();
        playerAnimation_.PlayHeavyAttack();
        heavyAttackSlashSpawned_ = false;
    }
    else if (qPressed
        && attackRecoveryTimer_ <= 0
        && !isDodging_
        && !attack_.IsAttacking()
        && comboStep_ == 0
        && isGrounded_)
    {
        queuedDodgeAttack_ = false;
        canDodgeAttack_ = false;
        dodgeAttackGraceTimer_ = 0.0f;
        pendingCombo_ = false;
        isAirAttackLocked_ = false;
        isAerialStarterAttack_ = false;
        pendingDodgeAttackRecovery_ = false;

        attack_.ExecutePullAttack();
        playerAnimation_.PlayPullAttack();
    }
    else if (canStartAerialStarter)
    {
        // 左クリック長押し: 打ち上げ攻撃アニメを再生してエリアル始動を行う
        pendingDodgeAttackRecovery_ = false;
        isAerialStarterAttack_ = true;
        longPressAttackTriggered_ = true;
        pendingCombo_ = false;

        // 既存の攻撃状態管理と当たり判定を維持するため、1段目相当として扱う
        comboStep_ = 1;
        attack_.ExecuteWeakAttack();
        playerAnimation_.PlayLaunchAttack();

        if (!isGrounded_)
        {
            verticalVelocity_ = kAirAttackLiftVelocity;
        }
    }
    else if (attackPressed && attackRecoveryTimer_ <= 0.0f)
    {
        if (comboStep_ > 0 && comboStep_ <= 2)
        {
            pendingCombo_ = true;
        }
    }
    else if (shouldStartNormalComboFromShortClick)
    {
        pendingDodgeAttackRecovery_ = false;
        isAerialStarterAttack_ = false;
        attack_.ExecuteWeakAttack();
        playerAnimation_.PlayComboSegment(0, isGrounded_, position_, isAirAttackLocked_, airAttackLockPosition_, comboStep_, attack_);

        if (!isGrounded_)
        {
            verticalVelocity_ = kAirAttackLiftVelocity;
        }
    }

    if (!attackHeld)
    {
        attackHoldTimer_ = 0.0f;
        longPressAttackTriggered_ = false;
    }

    wasAttackHeld_ = attackHeld;

    // 今フレームで攻撃中かどうかをまとめて判定
    const bool isAttackAnimating = attack_.IsAttacking() || comboStep_ > 0 || attackPressed;
    const bool isDashAttackAnimating = attack_.GetCurrentAttack() == AttackType::StrongAttack && comboStep_ == 0;

    // ダッシュ攻撃中は向いている前方へ自動で踏み込ませる
    if (isDashAttackAnimating && attack_.GetAttackDuration() <= kDashAttackMoveDuration)
    {
        const VECTOR forward = GetFacingDirection();
        position_.x += forward.x * kDashAttackMoveSpeed;
        position_.z += forward.z * kDashAttackMoveSpeed;
    }

    // 空中・行動中の微移動
    {
        // アクション中でも違和感が出ない範囲で少しだけ移動を許可
        // ただしダッシュ攻撃中は踏み込み方向を固定したいので手動移動は止める
        // また回避攻撃モーション中は完全に移動禁止にする
        if (isMoving
            && !isJumping_
            && !isAirAttackLocked_
            && (isDodging_ || isAttackAnimating)
            && !isDashAttackAnimating
            && !isDodgeAttackMotionActive_)
        {
            move.x /= length;
            move.z /= length;

            const float actionMoveScale = isDodging_ ? kDodgeMoveScale : kAttackMoveScale;
            position_.x += move.x * moveSpeed_ * actionMoveScale;
            position_.z += move.z * moveSpeed_ * actionMoveScale;
        }
    }

    // 左Ctrl単体でニュートラル回避、WASD入力+左Ctrlで前方回避
    if (ctrlPressed && !isDodging_ && !attack_.IsAttacking() && comboStep_ == 0 && isGrounded_ && attackRecoveryTimer_ <= 0.0f)
    {
        queuedDodgeAttack_ = false;
        canDodgeAttack_ = true;
        dodgeAttackGraceTimer_ = kDodgeAttackGraceDuration;

        if (hasMoveKeyInput)
        {
            isDodging_ = true;
            actionTimer_ = 0.0f;
            isDodgeMirrorActive_ = false;
            isBackDodgeFlipActive_ = false;

            // ロックオン中はニュートラル/右/前方/後方の判定に使う
            const bool moveRightHeld = CheckHitKey(KEY_INPUT_D) != 0;
            const bool moveLeftHeld = CheckHitKey(KEY_INPUT_A) != 0;
            const bool moveForwardHeld = CheckHitKey(KEY_INPUT_W) != 0;
            const bool moveBackHeld = CheckHitKey(KEY_INPUT_S) != 0;

            // 入力方向(カメラ基準)へ向きを合わせてから回避する
            // ロックオン中の左右・後方回避は向きを回し過ぎると崩れるため、正面向きを維持する
            if (length > 0.0f && !(isLockOnActive && (moveRightHeld || moveLeftHeld || moveBackHeld)))
            {
                const float moveX = move.x / length;
                const float moveZ = move.z / length;
                modelRotationY_ = static_cast<float>(std::atan2(moveX, moveZ)) + kDefaultRotationY;
            }

            // ロックオン中はニュートラル/右/前方を明示し、左は左回避専用アニメを使う
            int dodgeAnimIndex = playerAnimation_.GetDodgeForwardAnimIndex();
            if (isLockOnActive)
            {
                if (moveRightHeld && !moveLeftHeld)
                {
                    dodgeAnimIndex = playerAnimation_.GetDodgeLockOnRightAnimIndex();
                }
                else if (moveLeftHeld && !moveRightHeld)
                {
                    // 左回避は新規の左回避アニメを使う
                    dodgeAnimIndex = playerAnimation_.GetDodgeLockOnLeftAnimIndex();
                }
                else if (moveBackHeld)
                {
                    // S後方回避はニュートラル回避アニメを使い、見た目の前後を補正する
                    dodgeAnimIndex = playerAnimation_.GetDodgeNeutralAnimIndex();
                    isBackDodgeFlipActive_ = true;
                }
                else if (moveForwardHeld)
                {
                    dodgeAnimIndex = playerAnimation_.GetDodgeForwardAnimIndex();
                }
            }

            if (modelHandle_ >= 0)
            {
                MV1SetScale(modelHandle_, VGet(kModelScale, kModelScale, kModelScale));
                MV1SetPosition(modelHandle_, position_);
                MV1SetRotationXYZ(modelHandle_, VGet(0.0f, GetRenderRotationY(), 0.0f));
            }

            // 回避開始直後の一歩を入れて、ラグ感を減らす
            if (isMoving)
            {
                const float moveX = move.x / length;
                const float moveZ = move.z / length;
                position_.x += moveX * moveSpeed_ * (kDodgeMoveScale * 1.2f);
                position_.z += moveZ * moveSpeed_ * (kDodgeMoveScale * 1.2f);
            }

            playerAnimation_.PlayActionAnimation(dodgeAnimIndex, kDodgeAnimDuration);

            previousKeyInput_ = currentKeyInput;
            return;
        }
        else
        {
            isDodging_ = true;
            isDodgeMirrorActive_ = false;
            isBackDodgeFlipActive_ = false;
            actionTimer_ = 0.0f;

            if (modelHandle_ >= 0)
            {
                MV1SetScale(modelHandle_, VGet(kModelScale, kModelScale, kModelScale));
                MV1SetPosition(modelHandle_, position_);
                MV1SetRotationXYZ(modelHandle_, VGet(0.0f, GetRenderRotationY(), 0.0f));
            }

            playerAnimation_.PlayActionAnimation(playerAnimation_.GetDodgeNeutralAnimIndex(), kDodgeAnimDuration);

            previousKeyInput_ = currentKeyInput;
            return;
        }
    }

    // ジャンプ開始処理
    if (spacePressed && !attack_.IsAttacking() && comboStep_ == 0 && isGrounded_ && attackRecoveryTimer_ <= 0.0f)
    {
        isJumping_ = true;
        isGrounded_ = false;
        isFallingAnimActive_ = false;
        actionTimer_ = 0.0f;
        verticalVelocity_ = jumpStartVelocity_;
        jumpHeight_ = 0.0f;

        // ジャンプ上昇区間の再生はアニメ管理側に委譲する
        playerAnimation_.PlayJumpRise();

        previousKeyInput_ = currentKeyInput;
    }

    // 地上・空中移動
    if (isMoving && !isDodging_ && !isAttackAnimating)
    {
        move.x /= length;
        move.z /= length;

        // 攻撃後隙中は移動量の加算のみ止めて、位置が進まないようにする
        if (attackRecoveryTimer_ <= 0.0f)
        {
            // Shift中は歩きモーションのまま速度だけ上げてダッシュする
            const float moveScale = (isShiftPressed && isGrounded_) ? kDashMoveScale : 1.0f;
            position_.x += move.x * moveSpeed_ * moveScale;
            position_.z += move.z * moveSpeed_ * moveScale;
        }

        // 左右移動の見た目を以前の挙動に戻すため、向き更新は後隙中も含めて常時行う
        // （ここを後隙でスキップすると、攻撃終了直後の数フレームだけ向き補正が途切れて見える）
        modelRotationY_ = static_cast<float>(std::atan2(move.x, move.z)) + kDefaultRotationY;
    }

    // 非攻撃時の空中アニメ維持 / 地上アニメ復帰
    // 回避中は回避アニメを維持したいので、このブロックで移動/待機へ切り替えない
    if (!attack_.IsAttacking() && comboStep_ == 0 && !isDodging_)
    {
        const int jumpAnimIndex = playerAnimation_.GetJumpAnimIndex();
        if (!isGrounded_ && !isDodging_)
        {
            if (isFallingAnimActive_
                && !playerAnimation_.IsPlaying()
                && playerAnimation_.GetCurrentAnimIndex() == jumpAnimIndex
                && modelHandle_ >= 0)
            {
                // 落下保持フレーム設定はアニメ管理側に委譲する
                playerAnimation_.HoldJumpFallFrame();
            }
        }
        else
        {
            if (isFallingAnimActive_)
            {
                if (playerAnimation_.PlayJumpLandingFromHold())
                {
                    isFallingAnimActive_ = false;
                }
                else
                {
                    isFallingAnimActive_ = false;
                    // 着地後はロックオン状態に応じて待機/移動アニメを選び直す
                    playerAnimation_.SwitchMovementAnimation(modelLoaded_, isLockOnActive, moveForwardInput, moveBackInput, moveLeftInput, moveRightInput, isMoving);
                }
            }
            else if (!(playerAnimation_.GetCurrentAnimIndex() == jumpAnimIndex && playerAnimation_.IsPlaying()))
            {
                // 通常待機/移動とロックオン移動をここで統一的に切り替える
                playerAnimation_.SwitchMovementAnimation(modelLoaded_, isLockOnActive, moveForwardInput, moveBackInput, moveLeftInput, moveRightInput, isMoving);
            }
        }
    }

    // 入力履歴更新
    previousMouseInput_ = currentAttackInput;
    previousKeyInput_ = currentKeyInput;

    // サブシステム更新
    attack_.Update();
    playerAnimation_.UpdateAttackAnimation(modelLoaded_, modelHandle_, position_, isGrounded_, isFallingAnimActive_, isAirAttackLocked_, airAttackLockPosition_, comboStep_, pendingCombo_, attack_);
    if (!animationUpdatedInAction)
    {
        playerAnimation_.Update();
    }

    // 強攻撃（三日月斬撃）のアニメ経過が一定に達したら、1回だけ斬撃を発射する
    if (attack_.GetCurrentAttack() == AttackType::HeavyAttack
        && !heavyAttackSlashSpawned_
        && attack_.GetAttackDuration() >= kSlashSpawnTime)
    {
        SpawnSlashProjectile();
        heavyAttackSlashSpawned_ = true;
    }

    // 斬撃の飛行・寿命管理
    UpdateSlashProjectiles(deltaTime);

    // ロックオン中に攻撃や回避などの行動が終わった直後は、向きを敵方向へ再同期する
    // これにより、行動遷移後に反転が途切れて見えたり移動方向が乱れる状態を抑える
    // サブシステム更新（comboStep_ の確定）後に判定することで、行動終了フレームを取りこぼさないようにする
    const bool isInActionNow = isDodging_ || isJumping_ || attack_.IsAttacking() || comboStep_ > 0;
    if (isLockOnActive && wasInActionAtFrameStart && !isInActionNow)
    {
        modelRotationY_ = cameraYaw + kDefaultRotationY;

        // 行動終了直後の1フレームだけ反転維持フラグを立てて、切り替えの瞬間を目立たなくする
        forceLockOnFlipThisFrame = true;
    }

    // 何らかの遷移競合で地上のループ再生が止まった場合はここで復旧する
    if (modelLoaded_
        && isGrounded_
        && !isJumping_
        && !isDodging_
        && !attack_.IsAttacking()
        && comboStep_ == 0
        && !playerAnimation_.IsPlaying())
    {
        playerAnimation_.SwitchMovementAnimation(modelLoaded_, isLockOnActive, moveForwardInput, moveBackInput, moveLeftInput, moveRightInput, isMoving);
    }

    // エリアル始動フラグは1段目中のみ保持する
    if (isAerialStarterAttack_ && comboStep_ != 1)
    {
        isAerialStarterAttack_ = false;
    }

    // 攻撃後隙タイマー更新
    const bool isAttackingAfterUpdate = attack_.IsAttacking() || comboStep_ > 0;
    if (wasAttackingAtFrameStart && !isAttackingAfterUpdate)
    {
        // 回避攻撃中はモーション終了時に後隙を開始するため、ここでは上書きしない
        if (!isDodgeAttackMotionActive_ && !appliedDodgeAttackRecoveryThisFrame)
        {
            if (pendingHeavyAttackRecovery_)
            {
                attackRecoveryTimer_ = kHeavyAttackRecoveryDuration;
            }
            else
            {
                attackRecoveryTimer_ = pendingDodgeAttackRecovery_ ? kDodgeAttackRecoveryDuration : kNormalAttackRecoveryDuration;
            }
        }
        pendingDodgeAttackRecovery_ = false;
        pendingHeavyAttackRecovery_ = false;
    }

    // アクション外での空中物理
    if (!isGrounded_ && !airPhysicsApplied)
    {
        if (!isAirAttackLocked_)
        {
            ApplyAirPhysics();
            ClampToGround();
        }
        else
        {
            position_.x = airAttackLockPosition_.x;
            position_.z = airAttackLockPosition_.z;

            const float gravityScale = (verticalVelocity_ < 0.0f)
                ? kAirAttackFallGravityScale
                : kAirAttackRiseGravityScale;
            verticalVelocity_ += gravity_ * gravityScale * deltaTime;
            position_.y += verticalVelocity_ * deltaTime;

            ClampToGround();
            if (isGrounded_)
            {
                isAirAttackLocked_ = false;
            }
            else
            {
                airAttackLockPosition_.y = position_.y;
            }
        }
    }

    // 着地イベント時のアニメ遷移
    if (landedThisFrame && !attack_.IsAttacking() && comboStep_ == 0 && !isDodging_)
    {
        if (isFallingAnimActive_)
        {
            if (playerAnimation_.PlayJumpLandingFromHold())
            {
                isFallingAnimActive_ = false;
            }
            else
            {
                isFallingAnimActive_ = false;
                // 着地後はロックオン状態に応じて待機/移動アニメを選び直す
                playerAnimation_.SwitchMovementAnimation(modelLoaded_, isLockOnActive, moveForwardInput, moveBackInput, moveLeftInput, moveRightInput, isMoving);
            }
        }
    }

    // 着地モーション完了後に通常アニメへ復帰
    if (isGrounded_
        && !isFallingAnimActive_
        && !isJumping_
        && !isDodging_
        && !attack_.IsAttacking() && comboStep_ == 0)
    {
        const int jumpAnimIndex = playerAnimation_.GetJumpAnimIndex();
        if (playerAnimation_.GetCurrentAnimIndex() == jumpAnimIndex
            && !playerAnimation_.IsPlaying())
        {
            // ジャンプアニメ終了後の復帰先もロックオン移動を考慮する
            playerAnimation_.SwitchMovementAnimation(modelLoaded_, isLockOnActive, moveForwardInput, moveBackInput, moveLeftInput, moveRightInput, isMoving);
        }
    }

    // ルートモーションと物理座標の同期
    if (modelHandle_ >= 0)
    {
        if (isAttackAnimating)
        {
            if (isAirAttackLocked_)
            {
                position_.x = airAttackLockPosition_.x;
                position_.z = airAttackLockPosition_.z;
                airAttackLockPosition_.y = position_.y;
                MV1SetPosition(modelHandle_, position_);
            }
            else
            {
                if (isGrounded_)
                {
                    ClampToGround();
                }

                MV1SetPosition(modelHandle_, position_);
            }
        }
        else
        {
            MV1SetPosition(modelHandle_, position_);
        }

        // スケールは既定値で固定する
        MV1SetScale(modelHandle_, VGet(kModelScale, kModelScale, kModelScale));
        MV1SetRotationXYZ(modelHandle_, VGet(0.0f, GetRenderRotationY(), 0.0f));
    }
}

// 描画
void Player::Draw() const
{
    if (modelLoaded_ && modelHandle_ >= 0)
    {
        MV1DrawModel(modelHandle_);
    }
    else
    {
        DrawSphere3D(position_, 20.0f, 16, GetColor(220, 80, 80), GetColor(255, 255, 255), TRUE);
    }

    // 攻撃判定を可視化する
    DrawAttackHitboxes(position_, GetFacingDirection(), attack_.GetCurrentAttack(), comboStep_, attack_.GetAttackDuration());

    // 三日月斬撃を描画する
    DrawSlashProjectiles();

    attack_.Draw();
}

// 終了処理
void Player::Finalize()
{
    playerAnimation_.Finalize();

    if (modelHandle_ >= 0)
    {
        MV1DeleteModel(modelHandle_);
        modelHandle_ = -1;
    }

    modelLoaded_ = false;
    attack_.Finalize();
}

// 位置取得
VECTOR Player::GetPosition() const
{
    return position_;
}

// 見た目の向き取得（水平前方向）
VECTOR Player::GetFacingDirection() const
{
    // modelRotationY_ は描画都合で +PI オフセットしているため戻して使う
    const float worldYaw = modelRotationY_ - kDefaultRotationY;
    return VGet(std::sin(worldYaw), 0.0f, std::cos(worldYaw));
}

// 攻撃状態取得
AttackType Player::GetCurrentAttack() const
{
    return attack_.GetCurrentAttack();
}

// 現在コンボ段取得
int Player::GetComboStep() const
{
    return comboStep_;
}

// 攻撃判定有効タイミング判定
bool Player::IsAttackHitboxActive() const
{
    // ダッシュ攻撃はコンボ段を使わないため、経過時間で判定する
    if (attack_.GetCurrentAttack() == AttackType::StrongAttack && comboStep_ == 0)
    {
        const float elapsed = attack_.GetAttackDuration();
        return elapsed >= kDashAttackHitStart && elapsed <= kDashAttackHitEnd;
    }

    // 回避攻撃もコンボ段を使わないため、経過時間で判定する
    if (attack_.GetCurrentAttack() == AttackType::DodgeAttack && comboStep_ == 0)
    {
        const float elapsed = attack_.GetAttackDuration();
        return elapsed >= 0.18f && elapsed <= 0.92f * kDashAttackSlowScale;
    }

    // コンボ段が無いときは判定無し
    if (comboStep_ <= 0)
    {
        return false;
    }

    // 三段目だけ少し遅れて判定を有効化する
    if (comboStep_ == 3 && comboStepElapsedTime_ < kThirdComboHitDelay)
    {
        return false;
    }

    return true;
}

// エリアル始動攻撃中判定
bool Player::IsAerialStarterAttackActive() const
{
    return isAerialStarterAttack_ && comboStep_ == 1 && attack_.IsAttacking();
}

// 敵打ち上げ後の高度へ追従ジャンプ開始
void Player::StartAerialFollowJump(float targetY)
{
    if (targetY <= position_.y + 1.0f)
    {
        return;
    }

    // 打ち上げ始動攻撃がヒットしたら、その攻撃判定はここで終了して通常ジャンプへ切替える
    if (isAerialStarterAttack_)
    {
        attack_.CancelAttack();
        comboStep_ = 0;
        pendingCombo_ = false;
        isAerialStarterAttack_ = false;
        isAirAttackLocked_ = false;
        comboStepElapsedTime_ = 0.0f;
        prevComboStepForHitbox_ = 0;
        prevComboStepForAirFloat_ = 0;
    }

    // ジャンプ上昇モーションを開始
    isJumping_ = true;
    isGrounded_ = false;
    isFallingAnimActive_ = false;
    actionTimer_ = 0.0f;

    // 目標高度まで届く上昇速度を計算（v^2 = 2gh）
    const float riseDistance = targetY - position_.y;
    const float g = -gravity_;
    float launchVelocity = (g > 0.0f) ? std::sqrt(2.0f * g * riseDistance) : jumpStartVelocity_;
    if (launchVelocity < jumpStartVelocity_)
    {
        launchVelocity = jumpStartVelocity_;
    }

    verticalVelocity_ = launchVelocity;
    isFollowingAerialTarget_ = true;
    aerialTargetY_ = targetY;

    // ジャンプ上昇区間の再生はアニメ管理側に委譲する
    playerAnimation_.PlayJumpRise();
}

// 攻撃経過時間取得
float Player::GetAttackElapsedTime() const
{
    return attack_.GetAttackDuration();
}

// 攻撃中判定
bool Player::IsAttacking() const
{
    return attack_.IsAttacking();
}

// 現在飛行中の斬撃の本数取得
int Player::GetActiveSlashCount() const
{
    int count = 0;
    for (const auto& slash : slashProjectiles_)
    {
        if (slash.active)
        {
            ++count;
        }
    }
    return count;
}

// 斬撃の固定配列の最大本数を取得する
int Player::GetMaxSlashCount() const
{
    return kMaxSlashProjectiles;
}

// 指定インデックス（固定配列上）の斬撃の当たり判定情報を取得する
bool Player::GetSlashHitInfo(int index, VECTOR& outCenter, float& outRadius) const
{
    if (index < 0 || index >= kMaxSlashProjectiles)
    {
        return false;
    }

    const SlashProjectile& slash = slashProjectiles_[index];
    if (!slash.active)
    {
        return false;
    }

    outCenter = slash.position;
    outRadius = kSlashHitRadius;
    return true;
}

// 指定インデックス（固定配列上）の斬撃を消費する
// 複数の敵にヒットしてよいため、非アクティブ化はせずヒット済みフラグのみ立てる
void Player::ConsumeSlash(int index)
{
    if (index < 0 || index >= kMaxSlashProjectiles)
    {
        return;
    }

    slashProjectiles_[index].hit = true;
}

// 強攻撃の発射タイミングで三日月斬撃を1体生成する
void Player::SpawnSlashProjectile()
{
    const VECTOR forward = GetFacingDirection();

    for (auto& slash : slashProjectiles_)
    {
        if (slash.active)
        {
            continue;
        }

        slash.active = true;
        slash.hit = false;
        slash.direction = forward;
        slash.rotationY = modelRotationY_;
        slash.elapsedTime = 0.0f;
        slash.position = VGet(
            position_.x + forward.x * 90.0f,
            position_.y + 95.0f,
            position_.z + forward.z * 90.0f);
        return;
    }
}

// 斬撃の飛行・寿命を更新する
void Player::UpdateSlashProjectiles(float deltaTime)
{
    for (auto& slash : slashProjectiles_)
    {
        if (!slash.active)
        {
            continue;
        }

        slash.position.x += slash.direction.x * kSlashSpeed;
        slash.position.z += slash.direction.z * kSlashSpeed;
        slash.elapsedTime += deltaTime;

        if (slash.elapsedTime >= kSlashLifeTime)
        {
            slash.active = false;
        }
    }
}

// 三日月型の斬撃を描画する
void Player::DrawSlashProjectiles() const
{
    const int slashColor = GetColor(170, 220, 255);

    for (const auto& slash : slashProjectiles_)
    {
        if (!slash.active)
        {
            continue;
        }

        const VECTOR rightDir = VGet(slash.direction.z, 0.0f, -slash.direction.x);
        const VECTOR up = VGet(0.0f, 1.0f, 0.0f);

        // 三日月を簡易的に2枚の三角形（外側カーブ風）で表現する
        const VECTOR top = VAdd(slash.position, VScale(up, kSlashHeight * 0.5f));
        const VECTOR bottom = VAdd(slash.position, VScale(up, -kSlashHeight * 0.5f));
        const VECTOR outer = VAdd(slash.position, VScale(rightDir, kSlashWidth * 0.5f));
        const VECTOR outerFront = VAdd(outer, VScale(slash.direction, kSlashWidth * 0.3f));

        DrawTriangle3D(top, bottom, outerFront, slashColor, TRUE);
        DrawTriangle3D(top, outerFront, outer, slashColor, TRUE);

        DrawSphere3D(slash.position, kSlashHitRadius, 8, slashColor, slashColor, FALSE);
    }
}