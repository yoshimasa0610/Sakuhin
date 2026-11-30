#include "PlayerManager.h"

#include <Windows.h>
#include <io.h>
#include <tchar.h>

namespace
{
    // ファイル存在確認
    bool FileExists(const TCHAR* path)
    {
        return _taccess(path, 0) == 0;
    }
}

// プレイヤーとモデル読み込みの初期化
void PlayerManager::Initialize()
{
    player_.Initialize();

    modelLoaded_ = false;
    _tcscpy_s(loadedModelPath_, _T("Load Failed"));

    // 相対パス候補を順に試す
    // 新規Xファイルを優先して読み込む
    const TCHAR* relativeCandidates[] =
    {
        _T("Source/Images/Player/Player.x"),
        _T("../Source/Images/Player/Player.x"),
        _T("../../Source/Images/Player/Player.x")
    };

    for (const auto& path : relativeCandidates)
    {
        if (!FileExists(path))
        {
            continue;
        }

        if (player_.LoadModel(path))
        {
            modelLoaded_ = true;
            _tcscpy_s(loadedModelPath_, path);
            return;
        }
    }

    // 実行ファイル位置から絶対パスで再試行
    TCHAR exePath[MAX_PATH] = { 0 };
    GetModuleFileName(NULL, exePath, MAX_PATH);

    TCHAR* lastSlash = _tcsrchr(exePath, _T('\\'));
    if (lastSlash != nullptr)
    {
        *lastSlash = _T('\0');
    }

    TCHAR absolutePath[MAX_PATH] = { 0 };
    _stprintf_s(absolutePath, _T("%s\\..\\..\\Source\\Images\\Player\\Player.x"), exePath);

    if (!FileExists(absolutePath))
    {
        return;
    }

    if (player_.LoadModel(absolutePath))
    {
        modelLoaded_ = true;
        _tcscpy_s(loadedModelPath_, absolutePath);
        return;
    }
}

// プレイヤー更新
void PlayerManager::Update(float cameraYaw, bool isLockOnActive)
{
    // ロックオン状態を渡して、プレイヤー側で移動アニメの分岐に使う
    player_.Update(cameraYaw, isLockOnActive);
}

// プレイヤー描画
void PlayerManager::Draw() const
{
    player_.Draw();
}

// 終了処理
void PlayerManager::Finalize()
{
    player_.Finalize();
}

// プレイヤー位置取得
VECTOR PlayerManager::GetPlayerPosition() const
{
    return player_.GetPosition();
}

// プレイヤー前方向取得
VECTOR PlayerManager::GetPlayerFacingDirection() const
{
    return player_.GetFacingDirection();
}

// 攻撃種別取得
AttackType PlayerManager::GetPlayerCurrentAttack() const
{
    return player_.GetCurrentAttack();
}

// コンボ段取得
int PlayerManager::GetPlayerComboStep() const
{
    return player_.GetComboStep();
}

// 攻撃判定有効状態取得
bool PlayerManager::IsPlayerAttackHitboxActive() const
{
    return player_.IsAttackHitboxActive();
}

// エリアル始動攻撃中判定取得
bool PlayerManager::IsPlayerAerialStarterAttackActive() const
{
    return player_.IsAerialStarterAttackActive();
}

// 攻撃経過時間取得
float PlayerManager::GetPlayerAttackElapsedTime() const
{
    return player_.GetAttackElapsedTime();
}

// 攻撃中判定
bool PlayerManager::IsPlayerAttacking() const
{
    return player_.IsAttacking();
}

// 敵打ち上げ後の追従ジャンプ適用
void PlayerManager::ApplyAerialFollowJump(float targetY)
{
    player_.StartAerialFollowJump(targetY);
}

// 斬撃本数取得
int PlayerManager::GetPlayerActiveSlashCount() const
{
    return player_.GetActiveSlashCount();
}

// 斬撃の固定配列サイズ取得
int PlayerManager::GetPlayerMaxSlashCount() const
{
    return player_.GetMaxSlashCount();
}

// 斬撃の当たり判定情報取得
bool PlayerManager::GetPlayerSlashHitInfo(int index, VECTOR& outCenter, float& outRadius) const
{
    return player_.GetSlashHitInfo(index, outCenter, outRadius);
}

// 斬撃の消費
void PlayerManager::ConsumePlayerSlash(int index)
{
    player_.ConsumeSlash(index);
}

// モデル読み込み成否
bool PlayerManager::IsPlayerModelLoaded() const
{
    return modelLoaded_;
}

// 読み込んだモデルパス取得
const TCHAR* PlayerManager::GetLoadedModelPath() const
{
    return loadedModelPath_;
}