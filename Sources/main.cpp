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
    static u32 g_BlackScreenDelaySeconds = 0;
    static bool g_RequireRButtonForBlackScreen = true;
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

    void BackupOriginalValues(void)
    {
        if (backupDone) return;
        if (Process::CheckAddress(0x0061A2F8)) Process::Read32(0x0061A2F8, orig_61A2F8);
        if (Process::CheckAddress(0x0075DFD0)) Process::Read32(0x0075DFD0, orig_75DFD0);
        if (Process::CheckAddress(0x006E63F4)) Process::Read32(0x006E63F4, orig_6E63F4);
        backupDone = true;
    }

    void RestoreOriginalValues(void)
    {
        if (patchesInstalled)
            DisablePretendoAndAntiCrash();
        if (!backupDone) return;
        if (orig_61A2F8 != 0 && Process::CheckAddress(0x0061A2F8)) Process::Write32(0x0061A2F8, orig_61A2F8);
        if (orig_75DFD0 != 0 && Process::CheckAddress(0x0075DFD0)) Process::Write32(0x0075DFD0, orig_75DFD0);
        if (orig_6E63F4 != 0 && Process::CheckAddress(0x006E63F4)) Process::Write32(0x006E63F4, orig_6E63F4);
        if (Process::CheckAddress(0x005B3BA0) && Process::CheckAddress(0x005B3BBC) && Process::CheckAddress(0x005B5E90))
        {
            Process::Write32(0x005B3BA0, 0x0A00000D);
            Process::Write32(0x005B3BBC, 0x0A000026);
            Process::Write32(0x005B5E90, 0xE3A00000);
        }
    }

    void CameraControl(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !IsGameReady() || !Process::CheckAddress(0x32018440)) return;
        if (Controller::IsKeyDown(Key::R) || Controller::IsKeyDown(Key::Start)) return;
        if (Controller::IsKeyDown(Key::A)) Process::Write32(0x32018440, 0);
        else if (Controller::IsKeyDown(Key::B)) Process::Write32(0x32018440, 1);
        else if (Controller::IsKeyDown(Key::X)) Process::Write32(0x32018440, 2);
        else if (Controller::IsKeyDown(Key::Y)) Process::Write32(0x32018440, 3);
    }

    void GoToIsland(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !IsGameReady()) return;
        if (Controller::IsKeyDown(Key::R) && !Controller::IsKeyDown(Key::B) && Process::CheckAddress(0x32007978) && Process::CheckAddress(0x0061A2F8))
        {
            Process::Write32(0x32007978, 5);
            Process::Write32(0x0061A2F8, 0xE1A00000);
        }
    }

    void ReturnToTown(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !IsGameReady()) return;
        if (Controller::IsKeyDown(Key::L) && Process::CheckAddress(0x32007978) && Process::CheckAddress(0x0075DFD0))
        {
            Process::Write32(0x32007978, 7);
            Process::Write32(0x0075DFD0, 0xE3A00001);
        }
    }

    void NPCDisappear(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !IsGameReady() || !Process::CheckAddress(0x006E63F4)) return;
        if (Controller::IsKeyDown(Key::DPadUp)) Process::Write32(0x006E63F4, 0xE3A0101B);
        else if (Controller::IsKeyDown(Key::DPadDown)) Process::Write32(0x006E63F4, 0xE3A0104C);
    }

    void CoordinateModifierCirclePad(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !IsGameReady()) return;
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
        if (!entry->IsActivated() || !IsGameReady() || !Process::CheckAddress(0x005B3BA0) || !Process::CheckAddress(0x005B3BBC) || !Process::CheckAddress(0x005B5E90)) return;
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
            "即時 (0秒)",
            "5秒",
            "15秒",
            "30秒",
            "1分 (60秒)",
            "5分 (300秒)",
            "10分 (600秒)",
            "発動キー切替 (現在: R+B / B単独)"
        };

        const std::vector<u32> delays = {
            0, 5, 15, 30, 60, 300, 600
        };

        Keyboard kb("ブラックアウト設定を選択してください :");
        kb.Populate(options);

        int choice = kb.Open();
        if (choice >= 0 && choice < static_cast<int>(delays.size()))
        {
            g_BlackScreenDelaySeconds = delays[choice];
            OSD::Notify("設定完了 : " + options[choice]);
        }
        else if (choice == 7)
        {
            g_RequireRButtonForBlackScreen = !g_RequireRButtonForBlackScreen;
            OSD::Notify(g_RequireRButtonForBlackScreen ? "発動キー: R + B (カメラ競合防止)" : "発動キー: B 単独");
        }
    }

    void BlackScreenDiveCheat(MenuEntry *entry)
    {
        static Clock timer;
        static bool isBlackScreenActive = false;
        static bool keyWasPressed = false;

        if (!entry->IsActivated() || !IsGameReady())
        {
            isBlackScreenActive = false;
            keyWasPressed = false;
            return;
        }

        const u32 baseAddr = 0x33000000;
        const u32 stateAddr = baseAddr + 0x00099F84;
        const u32 screenAddr = baseAddr + 0x0009A70C;

        if (!Process::CheckAddress(stateAddr) || !Process::CheckAddress(screenAddr))
            return;

        u32 playerState = 0;
        if (!Process::Read32(stateAddr, playerState))
            return;

        if (Controller::IsKeysDown(Key::Start | Key::B))
        {
            if (isBlackScreenActive)
            {
                isBlackScreenActive = false;
                OSD::Notify("ブラックアウトを解除しました");
            }
            return;
        }

        bool cameraActive = (g_CameraEntry != nullptr && g_CameraEntry->IsActivated());
        bool triggerPressed = (g_RequireRButtonForBlackScreen || cameraActive)
            ? Controller::IsKeysDown(Key::R | Key::B)
            : Controller::IsKeyDown(Key::B);

        if (playerState != 0xFFFFFFFF && playerState != 0)
        {
            if (triggerPressed && !keyWasPressed)
            {
                keyWasPressed = true;
                if (g_BlackScreenDelaySeconds > 0)
                {
                    timer.Restart();
                    isBlackScreenActive = true;
                }
                else
                {
                    Process::Write32(screenAddr, 0x00017233);
                }
            }
            else if (!triggerPressed)
            {
                keyWasPressed = false;
            }

            if (g_BlackScreenDelaySeconds > 0 && isBlackScreenActive)
            {
                if (!timer.HasTimePassed(Seconds(static_cast<float>(g_BlackScreenDelaySeconds))))
                {
                    Process::Write32(screenAddr, 0x00017233);
                }
                else
                {
                    isBlackScreenActive = false;
                }
            }
        }
        else
        {
            isBlackScreenActive = false;
            keyWasPressed = false;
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
            "素潜りブラックアウト 屋内/屋外 (R+B / Start+B解除)",
            BlackScreenDiveCheat,
            SetBlackScreenDelay,
            "R+B (またはB) : 発動 (屋内・屋外対応)\nStart + B : 強制解除\n設定アイコン : 持続時間・キー切替"
        );
    }

    int main(void)
    {
        PluginMenu *menu = new PluginMenu("セッション V1", 1, 0, 0, "");
menu->SynchronizeWithFrame(true);
menu->Callback(OnProcessStart);
InitMenu(*menu);
menu->Run();
RestoreOriginalValues();
delete menu;
return 0;
}
}
