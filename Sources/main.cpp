#include <3ds.h>
#include "csvc.h"
#include <CTRPluginFramework.hpp>

namespace CTRPluginFramework
{
    static float g_CoordSpeed = 8.0f;

    static u32 orig_61A2F8 = 0;
    static u32 orig_75DFD0 = 0;
    static u32 orig_6E63F4 = 0;
    static bool backupDone = false;

    static u8 g_RoomID = 0;
    static int g_LightColor = 0; // 0: Rouge, 1: Vert, 2: Bleu, 3: Noir

    void BackupOriginalValues(void)
    {
        if (backupDone)
            return;

        if (Process::CheckAddress(0x0061A2F8))
            Process::Read32(0x0061A2F8, orig_61A2F8);
        if (Process::CheckAddress(0x0075DFD0))
            Process::Read32(0x0075DFD0, orig_75DFD0);
        if (Process::CheckAddress(0x006E63F4))
            Process::Read32(0x006E63F4, orig_6E63F4);

        backupDone = true;
    }

    void RestoreOriginalValues(void)
    {
        if (!backupDone)
            return;

        if (orig_61A2F8 != 0 && Process::CheckAddress(0x0061A2F8))
            Process::Write32(0x0061A2F8, orig_61A2F8);
        if (orig_75DFD0 != 0 && Process::CheckAddress(0x0075DFD0))
            Process::Write32(0x0075DFD0, orig_75DFD0);
        if (orig_6E63F4 != 0 && Process::CheckAddress(0x006E63F4))
            Process::Write32(0x006E63F4, orig_6E63F4);

        if (Process::CheckAddress(0x005B3BA0) && Process::CheckAddress(0x005B3BBC) && Process::CheckAddress(0x005B5E90))
        {
            Process::Write32(0x005B3BA0, 0x0A00000D);
            Process::Write32(0x005B3BBC, 0x0A000026);
            Process::Write32(0x005B5E90, 0xE3A00000);
        }
    }

    void CameraControl(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !Process::CheckAddress(0x32018440))
            return;

        if (Controller::IsKeyDown(Key::A))
            Process::Write32(0x32018440, 0);
        else if (Controller::IsKeyDown(Key::B))
            Process::Write32(0x32018440, 1);
        else if (Controller::IsKeyDown(Key::X))
            Process::Write32(0x32018440, 2);
        else if (Controller::IsKeyDown(Key::Y))
            Process::Write32(0x32018440, 3);
    }

    void GoToIsland(MenuEntry *entry)
    {
        if (!entry->IsActivated())
            return;

        if (Controller::IsKeyDown(Key::R))
        {
            if (Process::CheckAddress(0x32007978) && Process::CheckAddress(0x0061A2F8))
            {
                Process::Write32(0x32007978, 5);
                Process::Write32(0x0061A2F8, 0xE1A00000);
            }
        }
    }

    void ReturnToTown(MenuEntry *entry)
    {
        if (!entry->IsActivated())
            return;

        if (Controller::IsKeyDown(Key::L))
        {
            if (Process::CheckAddress(0x32007978) && Process::CheckAddress(0x0075DFD0))
            {
                Process::Write32(0x32007978, 7);
                Process::Write32(0x0075DFD0, 0xE3A00001);
            }
        }
    }

    void NPCDisappear(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !Process::CheckAddress(0x006E63F4))
            return;

        if (Controller::IsKeyDown(Key::DPadUp))
            Process::Write32(0x006E63F4, 0xE3A0101B);
        else if (Controller::IsKeyDown(Key::DPadDown))
            Process::Write32(0x006E63F4, 0xE3A0104C);
    }

    void CoordinateModifierCirclePad(MenuEntry *entry)
    {
        if (!entry->IsActivated() || !Process::CheckAddress(0x00AA7994))
            return;

        u32 ptr = 0;

        if (!Process::Read32(0x00AA7994, ptr) || ptr < 0x08000000 || ptr > 0x40000000)
            return;

        if (!Process::CheckAddress(ptr + 0x1C))
            return;

        float val = 0.0f;

        if (Controller::IsKeyDown(Key::CPadRight))
        {
            if (Process::ReadFloat(ptr + 0x14, val))
                Process::WriteFloat(ptr + 0x14, val + g_CoordSpeed);
        }
        if (Controller::IsKeyDown(Key::CPadLeft))
        {
            if (Process::ReadFloat(ptr + 0x14, val))
                Process::WriteFloat(ptr + 0x14, val - g_CoordSpeed);
        }
        if (Controller::IsKeyDown(Key::CPadUp))
        {
            if (Process::ReadFloat(ptr + 0x1C, val))
                Process::WriteFloat(ptr + 0x1C, val - g_CoordSpeed);
        }
        if (Controller::IsKeyDown(Key::CPadDown))
        {
            if (Process::ReadFloat(ptr + 0x1C, val))
                Process::WriteFloat(ptr + 0x1C, val + g_CoordSpeed);
        }
    }

    void SetCoordSpeed(MenuEntry *entry)
    {
        Keyboard kb("移動速度を入力してください\n(デフォルト: 8.0)");
        float input = g_CoordSpeed;

        if (kb.Open(input) == 0)
        {
            if (input > 0.0f)
                g_CoordSpeed = input;
        }
    }

    void CustomPatchJPN(MenuEntry *entry)
    {
        if (!entry->IsActivated())
            return;

        if (!Process::CheckAddress(0x005B3BA0) || !Process::CheckAddress(0x005B3BBC) || !Process::CheckAddress(0x005B5E90))
            return;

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

    void ApplyLightRGB(u32 param_1, u32 r, u32 g, u32 b)
    {
        if (!Process::CheckAddress(param_1 + 0x18))
            return;

        *(u32 *)(param_1 + 8) = r;
        *(u32 *)(param_1 + 0xC) = g;

        u32 subPtr = *(u32 *)(param_1 + 0x18);
        if (subPtr != 0 && Process::CheckAddress(subPtr + 0x10))
            *(u32 *)(subPtr + 0x10) = b;
    }

    void LightSwitchSetColor(bool ON, int colorMode)
    {
        u32 switchData = 0;
        if (!Process::Read32(0x00951030, switchData) || switchData == 0)
            return;

        if (!Process::CheckAddress(switchData + 0x488))
            return;

        auto data1 = (void(*)(u32, u32, u32, u32))0x00569118;
        auto data2 = (void(*)(u32))0x005696F8;
        auto data3 = (void(*)(u32, u32, u32, u32))0x0056946C;

        u32 r = 0, g = 0, b = 0;

        if (ON)
        {
            if (colorMode == 0)      // Rouge (1.0f)
                r = 0x3F800000;
            else if (colorMode == 1) // Vert (1.0f)
                g = 0x3F800000;
            else if (colorMode == 2) // Bleu (1.0f)
                b = 0x3F800000;
            // colorMode == 3 reste à (0, 0, 0) = Noir
        }

        u32 arg3 = *(u32 *)(switchData + 0x488);
        data1(switchData + 0x38, switchData + 0x3F4, arg3, 0);
        ApplyLightRGB(switchData + 0x3F4, r, g, b);
        data2(switchData + 0x38);
        data3(switchData + 0x38, switchData + 0x3F4, arg3, 0);
    }

    void LightSwitchONColor(u8 roomID, int colorMode)
    {
        auto lightON = (void(*)(u32, u8))0x001E6844;
        lightON(0, roomID);
        LightSwitchSetColor(true, colorMode);
    }

    void LightSwitchOFFColor(u8 roomID)
    {
        auto lightOFF = (void(*)(u32, u8))0x001E7514;
        lightOFF(0, roomID);
        LightSwitchSetColor(false, 3);
    }

    void LightSwitchSettings(MenuEntry *entry)
    {
        Keyboard kb("照明設定を選択してください", {
            "カラー変更 (赤 / 緑 / 青 / 黒)",
            "部屋ID設定 (0-255)"
        });

        int choice = kb.Open();
        if (choice == 0)
        {
            Keyboard colorKb("照明カラーを選択 (最大輝度)", {
                "赤 (Rouge)",
                "緑 (Vert)",
                "青 (Bleu)",
                "黒 (Noir)"
            });
            int c = colorKb.Open();
            if (c >= 0 && c <= 3)
                g_LightColor = c;
        }
        else if (choice == 1)
        {
            Keyboard roomKb("部屋IDを入力 (0〜255)");
            roomKb.IsHexadecimal(true);
            roomKb.Open(g_RoomID, g_RoomID);
        }
    }

    void LightSwitchControl(MenuEntry *entry)
    {
        const u32 TargetAddress = 0x00190EA8;
        const u32 PatchAddress = 0x001E7AD8;
        static bool lightState = false;

        if (!Process::CheckAddress(TargetAddress) || !Process::CheckAddress(PatchAddress))
            return;

        if (entry->WasJustActivated())
        {
            u32 val = 0;
            Process::Read32(TargetAddress, val);
            Process::Write32(TargetAddress, val + 0x146);
            Process::Write32(PatchAddress, 0xE3A00000);
        }

        if (Controller::IsKeysPressed(Key::L | Key::DPadLeft))
        {
            lightState = !lightState;
            if (lightState && g_LightColor != 3)
                LightSwitchONColor(g_RoomID, g_LightColor);
            else
                LightSwitchOFFColor(g_RoomID);
        }

        if (!entry->IsActivated())
        {
            lightState = false;
            u32 val = 0;
            Process::Read32(TargetAddress, val);
            Process::Write32(TargetAddress, val - 0x146);
            Process::Write32(PatchAddress, 0x05960028);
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
        menu += new MenuEntry("照明RGBカラー切替 (L+左)", LightSwitchControl, LightSwitchSettings);
    }

    int main(void)
    {
        PluginMenu *menu = new PluginMenu("セッション V1", 1, 0, 0, "");
        menu->SynchronizeWithFrame(true);

        BackupOriginalValues();

        InitMenu(*menu);
        menu->Run();

        RestoreOriginalValues();
        return 0;
    }
}
