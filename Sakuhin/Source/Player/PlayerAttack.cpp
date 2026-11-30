#include "PlayerAttack.h"

namespace
{
    // ダッシュ攻撃だけ見た目の再生速度低下に合わせて少し長く保持する
    constexpr float kDashAttackSlowScale = 1.8f;

    // 強攻撃（三日月斬撃）の持続時間（秒）
    // この数値を大きくするほど、強攻撃アニメの再生がゆっくりになる
    // PlayerAnimation::PlayHeavyAttack() の duration と必ず同じ値にすること
    constexpr float kHeavyAttackDuration = 2.0f;
}

// コンストラクタ
Attack::Attack()
    : currentAttack_(AttackType::None)
    , attackTimer_(0.0f)
    , attackDuration_(0.0f)
{
}

// 初期化
void Attack::Initialize()
{
    currentAttack_ = AttackType::None;
    attackTimer_ = 0.0f;
    attackDuration_ = 0.0f;
}

// 攻撃タイマー更新
void Attack::Update()
{
    if (currentAttack_ != AttackType::None)
    {
        attackTimer_ += 1.0f / 60.0f;

        if (attackTimer_ >= attackDuration_)
        {
            currentAttack_ = AttackType::None;
            attackTimer_ = 0.0f;
        }
    }
}

// 現在は描画なし
void Attack::Draw() const
{
}

// 終了処理
void Attack::Finalize()
{
}

// 弱攻撃開始
void Attack::ExecuteWeakAttack()
{
    currentAttack_ = AttackType::WeakAttack;
    attackTimer_ = 0.0f;
    attackDuration_ = 0.5f;
}

// 強攻撃開始
void Attack::ExecuteStrongAttack()
{
    currentAttack_ = AttackType::StrongAttack;
    attackTimer_ = 0.0f;
    attackDuration_ = 1.0f * kDashAttackSlowScale;
}

void Attack::ExecutePullAttack()
{
    currentAttack_ = AttackType::PullAttack;
    attackTimer_ = 0.0f;
    attackDuration_ = 0.85f;
}

void Attack::ExecuteDodgeAttack()
{
    currentAttack_ = AttackType::DodgeAttack;
    attackTimer_ = 0.0f;
    attackDuration_ = 1.05f * kDashAttackSlowScale;
}

// 右クリックで出す強攻撃（三日月斬撃を飛ばす）開始
void Attack::ExecuteHeavyAttack()
{
    currentAttack_ = AttackType::HeavyAttack;
    attackTimer_ = 0.0f;
    attackDuration_ = kHeavyAttackDuration;
}

// 攻撃キャンセル
void Attack::CancelAttack()
{
    currentAttack_ = AttackType::None;
    attackTimer_ = 0.0f;
}

// 現在攻撃種別
AttackType Attack::GetCurrentAttack() const
{
    return currentAttack_;
}

// 攻撃中判定
bool Attack::IsAttacking() const
{
    return currentAttack_ != AttackType::None;
}

// 経過時間取得
float Attack::GetAttackDuration() const
{
    return attackTimer_;
}
