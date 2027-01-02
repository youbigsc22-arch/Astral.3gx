#include <3ds.h>
#include "csvc.h"
#include <CTRPluginFramework.hpp>

namespace CTRPluginFramework
{
    void InstallPretendoAndAntiCrash(void);
    void DisablePretendoAndAntiCrash(void);
    void LightSwitchJPN(MenuEntry *entry);
    void LightSwitchSettingsJPN(MenuEntry *entry);

    static float g_CoordSpeed = 8.0f;
    static u32 orig_61A2F8 = 0, orig_75DFD0 = 0, orig_6E63F4 = 0;
    static bool backupDone = false;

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
        if (!entry->IsActivated() || !Process::CheckAddress(0x32018440)) return;
        if (Controller::IsKeyDown(Key::A)) Process::Write32(0x32018440, 0);
        else if (Controller::IsKeyDown(Key::B)) Process::Write32(0x32018440, 1);
        else if (Controller::IsKeyDown(Key::X)) Process::Write32(0x32018440, 2);
        else if (Controller::IsKeyDown(Key::Y)) Process::Write32(0x32018440, 3);
    }

    void GoToIsland(MenuEntry *entry)
    {
        if (!entry->IsActivated()) return;
        if (Controller::IsKeyDown(Key::R) && Process::CheckAddress(0x32007978) && Process::CheckAddress(0x0061A2F8))
        {
            Process::Write32(0x32007978, 5);
            Process::Write32(0x0061A2F8, 0xE1A00000);
        }
    }

    void ReturnToTown(MenuEntry *entry)
    {
        if (!entry->IsActivated()) return;
        if (Controller::IsKeyDown(Key::L) && Process::CheckAddress(0x32007978) && Process::CheckAddress(0x0075DFD0))
        {
            Process::Write32(0x32007978, 7);
            Process::Write32(0x0075DFD0, 0xE3A00001);
        }
    }

    void NPCDisappear(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !Process::CheckAddress(0x006E63F4)) return;
        if (Controller::IsKeyDown(Key::DPadUp)) Process::Write32(0x006E63F4, 0xE3A0101B);
        else if (Controller::IsKeyDown(Key::DPadDown)) Process::Write32(0x006E63F4, 0xE3A0104C);
    }

    void CoordinateModifierCirclePad(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !Process::CheckAddress(0x00AA7994)) return;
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
        if (!entry->IsActivated() || !Process::CheckAddress(0x005B3BA0) || !Process::CheckAddress(0x005B3BBC) || !Process::CheckAddress(0x005B5E90)) return;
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

    void InitMenu(PluginMenu &menu)
    {
        menu += new MenuEntry("カメラ操作 (A/B/X/Y)", CameraControl);
        menu += new MenuEntry("南の島へ移動 (R長押し)", GoToIsland);
        menu += new MenuEntry("村へ戻る (L長押し)", ReturnToTown);
        menu += new MenuEntry("NPC消去 (十字キー上下)", NPCDisappear);
        menu += new MenuEntry("座標移動 (スライドパッド)", CoordinateModifierCirclePad, SetCoordSpeed);
        menu += new MenuEntry("特殊パッチ JPN (Start+上 / Y)", CustomPatchJPN);
        menu += new MenuEntry("照明RGBカラー切替 JPN (L+左 / Y)", LightSwitchJPN, LightSwitchSettingsJPN);
    }

    int main(void)
    {
        PluginMenu *menu = new PluginMenu("セッション V1", 1, 0, 0, "");
        menu->SynchronizeWithFrame(true);
        BackupOriginalValues();
        InstallPretendoAndAntiCrash();
        InitMenu(*menu);
        menu->Run();
        RestoreOriginalValues();
        return 0;
    }
}
