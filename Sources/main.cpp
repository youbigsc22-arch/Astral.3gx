#include <3ds.h>
#include "csvc.h"
#include <CTRPluginFramework.hpp>
#include <vector>
#include <string>

namespace CTRPluginFramework
{
    void InstallPretendoAndAntiCrash(void);
    void DisablePretendoAndAntiCrash(void);
    void LightSwitchJPN(MenuEntry *entry);
    void LightSwitchSettingsJPN(MenuEntry *entry);

    static float g_CoordSpeed = 8.0f;
    static u32 orig_61A2F8 = 0, orig_75DFD0 = 0, orig_6E63F4 = 0;
    static bool backupDone = false;
    static bool patchesInstalled = false;
    static u32 g_BlackScreenDelaySeconds = 2;
    static bool g_RequireRButtonForBlackScreen = true;
    static bool g_IsBlackScreenActive = false;
    static MenuEntry *g_CameraEntry = nullptr;

    bool IsGameReady(void)
    {
        if (!Process::CheckAddress(0x00AA7994))
            return false;

        u32 ptr = 0;
        if (!Process::Read32(0x00AA7994, ptr))
            return false;

        return (ptr >= 0x08000000 && ptr < 0x40000000 && Process::CheckAddress(ptr));
    }

    bool DrawBlackScreenOverlay(const Screen &screen)
    {
        if (!g_IsBlackScreenActive)
            return false;

        if (screen.IsTop)
            screen.DrawRect(0, 0, 400, 240, Color::Black, true);
        else
            screen.DrawRect(0, 0, 320, 240, Color::Black, true);

        return true;
    }

    void BackupOriginalValues(void)
    {
        if (backupDone) return;
        if (Process::CheckAddress(0x0061A2F8)) Process::Read32(0x0061A2F8, orig_61A2F8);
        if (Process::CheckAddress(0x0075DFD0)) Process::Read32(0x0075DFD0, orig_75DFD0);
        if (Process::CheckAddress(0x006E63F4)) Process::Read32(0x006E63F4, orig_6E63F4);
        backupDone = true;
    }

    void SafeCleanupOnExit(void)
    {
        g_IsBlackScreenActive = false;
        OSD::Stop(DrawBlackScreenOverlay);
        g_CameraEntry = nullptr;
        patchesInstalled = false;
        backupDone = false;
    }

    void CameraControl(MenuEntry *entry)
    {
        if (!entry || !entry->IsActivated() || !IsGameReady() || !Process::CheckAddress(0x32018440)) return;
        if (Controller::IsKeyDown(Key::R) || Controller::IsKeyDown(Key::Start)) return;
        if (Controller::IsKeyDown(Key::A)) Process::Write32(0x32018440, 0);
        else if (Controller::IsKeyDown(Key::B)) Process::Write32(0x32018440, 1);
        else if (Controller::IsKeyDown(Key::X)) Process::Write32(0x32018440, 2);
        else if (Controller::IsKeyDown(Key::Y)) Process::Write32(0x32018440, 3);
    }

    void GoToIsland(MenuEntry *entry)
    {
        if (!entry || !entry->IsActivated() || !IsGameReady()) return;
        if (Controller::IsKeyDown(Key::R) && !Controller::IsKeyDown(Key::B) && Process::CheckAddress(0x32007978) && Process::CheckAddress(0x0061A2F8))
        {
            Process::Write32(0x32007978, 5);
            Process::Write32(0x0061A2F8, 0xE1A00000);
        }
    }

    void ReturnToTown(MenuEntry *entry)
    {
        if (!entry || !entry->IsActivated() || !IsGameReady()) return;
        if (Controller::IsKeyDown(Key::L) && Process::CheckAddress(0x32007978) && Process::CheckAddress(0x0075DFD0))
        {
            Process::Write32(0x32007978, 7);
            Process::Write32(0x0075DFD0, 0xE3A00001);
        }
    }

    void NPCDisappear(MenuEntry *entry)
    {
        if (!entry || !entry->IsActivated() || !IsGameReady() || !Process::CheckAddress(0x006E63F4)) return;
        if (Controller::IsKeyDown(Key::DPadUp)) Process::Write32(0x006E63F4, 0xE3A0101B);
        else if (Controller::IsKeyDown(Key::DPadDown)) Process::Write32(0x006E63F4, 0xE3A0104C);
    }

    void CoordinateModifierCirclePad(MenuEntry *entry)
    {
        if (!entry || !entry->IsActivated() || !IsGameReady()) return;
        u32 ptr = 0;
        if (!Process::Read32(0x00AA7994, ptr) || ptr < 0x08000000 || ptr > 0x40000000 || !Process::CheckAddress(ptr + 0x1C)) return;
        float val = 0.0f;
        if (Controller::IsKeyDown(Key::CPadRight) && Process::ReadFloat(ptr + 0x14, val)) Process::WriteFloat(ptr + 0x14, val + g_CoordSpeed);
        if (Controller::IsKeyDown(Key::CPadLeft) && Process::ReadFloat(ptr + 0x14, val)) Process::WriteFloat(ptr + 0x14, val - g_CoordSpeed);
        if (Controller::IsKeyDown(Key::CPadUp) && Process::ReadFloat(ptr + 0x1C, val)) Process::WriteFloat(ptr + 0x1C, val - g_CoordSpeed);
        if (Controller::IsKeyDown(Key::CPadDown) && Process::ReadFloat(ptr + 0x1C, val)) Process::WriteFloat(ptr + 0x1C, val + g_CoordSpeed);
    }

    void SetCoordSpeed(MenuEntry *entry)
    {
        Keyboard kb("移動速度を入力してください\n(デフォルト: 8.0)");
        float input = g_CoordSpeed;
        if (kb.Open(input) == 0 && input > 0.0f) g_CoordSpeed = input;
    }

    void CustomPatchJPN(MenuEntry *entry)
    {
        if (!entry || !entry->IsActivated() || !IsGameReady() || !Process::CheckAddress(0x005B3BA0) || !Process::CheckAddress(0x005B3BBC) || !Process::CheckAddress(0x005B5E90)) return;
        if (Controller::IsKeysDown(Key::Start | Key::DPadUp))
        {
            Process::Write32(0x005B3BA0, 0xE1A00000);
            Process::Write32(0x005B3BBC, 0xEA000026);
            Process::Write32(0x005B5E90, 0xE3A0000A);
        }
        else if (Controller::IsKeyDown(Key::Y))
        {
            Process::Write32(0x005B3BA0, 0x0A00000D);
            Process::Write32(0x005B3BBC, 0x0A000026);
            Process::Write32(0x005B5E90, 0xE3A00000);
        }
    }

    void SetBlackScreenDelay(MenuEntry *entry)
    {
        const std::vector<std::string> options = {
            "2秒 (デフォルト)",
            "15秒",
            "30秒",
            "1分 (60秒)",
            "5分 (300秒)",
            "10分 (600秒)",
            "15分 (900秒)",
            "20分 (1200秒)",
            "25分 (1500秒 - 最大)",
            "カスタム入力 (1〜25分)",
            "発動キー切替 (R+B / B単独)"
        };

        const std::vector<u32> delays = {
            2, 15, 30, 60, 300, 600, 900, 1200, 1500
        };

        Keyboard kb("ブラックアウト時間を選択 (最大25分) :");
        kb.Populate(options);

        int choice = kb.Open();
        if (choice >= 0 && choice < static_cast<int>(delays.size()))
        {
            g_BlackScreenDelaySeconds = delays[choice];
            OSD::Notify("設定完了 : " + options[choice]);
        }
        else if (choice == 9)
        {
            Keyboard numKb("分数を入力してください (1〜25) :");
            u32 mins = 1;
            if (numKb.Open(mins) == 0 && mins >= 1 && mins <= 25)
            {
                g_BlackScreenDelaySeconds = mins * 60;
                OSD::Notify("設定完了 : " + std::to_string(mins) + "分");
            }
            else
            {
                OSD::Notify("1〜25の間で入力してください");
            }
        }
        else if (choice == 10)
        {
            g_RequireRButtonForBlackScreen = !g_RequireRButtonForBlackScreen;
            OSD::Notify(g_RequireRButtonForBlackScreen ? "発動キー: R + B" : "発動キー: B 単独");
        }
    }

    void BlackScreenDiveCheat(MenuEntry *entry)
    {
        static Clock timer;

        if (!entry || !entry->IsActivated() || !IsGameReady())
        {
            if (g_IsBlackScreenActive)
            {
                g_IsBlackScreenActive = false;
                OSD::Stop(DrawBlackScreenOverlay);
            }
            return;
        }

        u32 playerPtr = 0;
        if (!Process::Read32(0x00AA7994, playerPtr) || playerPtr < 0x30000000 || playerPtr > 0x38000000)
        {
            if (g_IsBlackScreenActive)
            {
                g_IsBlackScreenActive = false;
                OSD::Stop(DrawBlackScreenOverlay);
            }
            return;
        }

        const u32 animIdAddr = playerPtr + 0x1A4;
        const u32 subAnimAddr = playerPtr + 0x8CC;
        const u32 networkSyncAddr = playerPtr + 0x1A8;
        const u32 soloScreenAddr = 0x3309A70C;

        if (!Process::CheckAddress(animIdAddr) || !Process::CheckAddress(subAnimAddr) || !Process::CheckAddress(networkSyncAddr))
        {
            if (g_IsBlackScreenActive)
            {
                g_IsBlackScreenActive = false;
                OSD::Stop(DrawBlackScreenOverlay);
            }
            return;
        }

        if (Controller::IsKeysDown(Key::Start | Key::B))
        {
            if (g_IsBlackScreenActive)
            {
                g_IsBlackScreenActive = false;
                OSD::Stop(DrawBlackScreenOverlay);
                Process::Write16(animIdAddr, 0x0000);
                Process::Write16(subAnimAddr, 0x0000);
                OSD::Notify("ブラックアウトを解除しました");
            }
            return;
        }

        bool cameraActive = (g_CameraEntry != nullptr && g_CameraEntry->IsActivated());
        bool triggerPressed = (g_RequireRButtonForBlackScreen || cameraActive)
            ? Controller::IsKeysDown(Key::R | Key::B)
            : Controller::IsKeyDown(Key::B);

        if (triggerPressed && !g_IsBlackScreenActive)
        {
            timer.Restart();
            g_IsBlackScreenActive = true;
            OSD::Run(DrawBlackScreenOverlay);
            OSD::Notify("ブラックアウト開始 (ソロ・マルチ対応)");
        }

        if (g_IsBlackScreenActive)
        {
            if (!timer.HasTimePassed(Seconds(static_cast<float>(g_BlackScreenDelaySeconds))))
            {
                Process::Write16(animIdAddr, 0x2100);
                Process::Write16(subAnimAddr, 0x7233);
                Process::Write8(networkSyncAddr, 0x06);
                if (Process::CheckAddress(soloScreenAddr))
                    Process::Write32(soloScreenAddr, 0x00017233);
            }
            else
            {
                g_IsBlackScreenActive = false;
                OSD::Stop(DrawBlackScreenOverlay);
                Process::Write16(animIdAddr, 0x0000);
                Process::Write16(subAnimAddr, 0x0000);
                OSD::Notify("ブラックアウト終了");
            }
        }
    }

    void OnProcessStart(void)
    {
        if (!patchesInstalled && IsGameReady())
{
BackupOriginalValues();
InstallPretendoAndAntiCrash();
patchesInstalled = true;
}
}
void InitMenu(PluginMenu &menu)
{
g_CameraEntry = new MenuEntry("カメラ操作 (A/B/X/Y)", CameraControl);
menu += g_CameraEntry;
menu += new MenuEntry("南の島へ移動 (R長押し)", GoToIsland);
menu += new MenuEntry("村へ戻る (L長押し)", ReturnToTown);
menu += new MenuEntry("NPC消去 (十字キー上下)", NPCDisappear);
menu += new MenuEntry("座標移動 (スライドパッド)", CoordinateModifierCirclePad, SetCoordSpeed);
menu += new MenuEntry("特殊パッチ JPN (Start+上 / Y)", CustomPatchJPN);
menu += new MenuEntry("照明RGBカラー切替 JPN (L+左 / Y)", LightSwitchJPN, LightSwitchSettingsJPN);
menu += new MenuEntry(
"ブラックアウト 屋内/屋外/ソロ/マルチ (R+B / Start+B解除)",
BlackScreenDiveCheat,
SetBlackScreenDelay,
"R+B (またはB) : 発動 (ソロ・マルチ・屋内・屋外対応)\nStart + B : 強制解除\n設定アイコン : 時間設定 (2秒〜最大25分)・キー切替"
);
}
int main(void)
{
PluginMenu *menu = new PluginMenu("セッション V1", 1, 0, 0, "");
menu->SynchronizeWithFrame(true);
menu->Callback(OnProcessStart);
InitMenu(*menu);
menu->Run();
SafeCleanupOnExit();
return 0;
}
}
