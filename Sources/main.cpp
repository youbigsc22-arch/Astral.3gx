#include <3ds.h>
#include "csvc.h"
#include <CTRPluginFramework.hpp>
#include <vector>
#include <cstring>

namespace CTRPluginFramework
{
    static float g_CoordSpeed = 8.0f;
    static u32 orig_61A2F8 = 0, orig_75DFD0 = 0, orig_6E63F4 = 0, orig_190EA8 = 0, orig_1E7AD8 = 0;
    static bool backupDone = false;
    static u8 g_RoomID = 0;
    static int g_LightColor = 0;
    static Hook g_Packet81Hook;
    static bool g_HookInstalled = false;
    static std::vector<u32> g_ServerIDAddrs;

    bool IsACNLTitleID(u64 titleID)
    {
        return (titleID == 0x0004000000086200ULL || titleID == 0x0004000000198D00ULL ||
                titleID == 0x0004000000086300ULL || titleID == 0x0004000000198E00ULL ||
                titleID == 0x0004000000086400ULL || titleID == 0x0004000000198F00ULL ||
                titleID == 0x0004000000086500ULL || titleID == 0x0004000000199000ULL ||
                titleID == 0x00040000004C5400ULL);
    }

    void Packet0x81HandlerHook(u8 arg0, void *buffer, u32 size, u32 arg3, u32 arg4)
        void Packet0x81HandlerHook(u8 arg0, void *buffer, u32 size, u32 arg3, u32 arg4)
    {
        if (size > 0x1AC)
        {
            OSD::Notify("Detected attempt of ACNL exploit");
            size = 0x1AC;
        }
        ((void(*)(u8, void*, u32, u32, u32))g_Packet81Hook.callCode)(arg0, buffer, size, arg3, arg4);
    }

    u32 SearchPattern(u32 startAddr, u32 size, const u8 *pattern, size_t patSize)
    {
        if (size < patSize) return 0;
        u8 *mem = reinterpret_cast<u8 *>(startAddr);
        for (u32 i = 0; i <= size - patSize; i += 4)
        {
            if (std::memcmp(mem + i, pattern, patSize) == 0) return startAddr + i;
        }
        return 0;
    }

    void InstallPretendoAndAntiCrash(void)
    {
        if (!IsACNLTitleID(Process::GetTitleID())) return;
        u32 textStart = 0x00100000;
        u32 textSize = Process::GetTextSize();
        if (textSize == 0) textSize = 0x00900000;

        const u8 packet81Pat[] = { 0xF0, 0x40, 0x2D, 0xE9, 0x6B, 0xDF, 0x4D, 0xE2 };
        u32 handlerAddr = SearchPattern(textStart, textSize, packet81Pat, sizeof(packet81Pat));
        if (handlerAddr != 0 && Process::CheckAddress(handlerAddr))
        {
            g_Packet81Hook.Initialize(handlerAddr, (u32)Packet0x81HandlerHook);
            g_Packet81Hook.Enable();
            g_HookInstalled = true;
        }

        u32 endAddr = textStart + textSize;
        for (u32 addr = textStart; addr < endAddr; addr += 4)
        {
            if (!Process::CheckAddress(addr)) break;
            u32 val = 0;
            if (Process::Read32(addr, val) && val == 0x00086201)
            {
                if (Process::Write32(addr, 0x00086202)) g_ServerIDAddrs.push_back(addr);
            }
        }
    }

    void DisablePretendoAndAntiCrash(void)
    {
        if (g_HookInstalled)
        {
            g_Packet81Hook.Disable();
            g_HookInstalled = false;
        }
        for (u32 addr : g_ServerIDAddrs)
        {
            if (Process::CheckAddress(addr)) Process::Write32(addr, 0x00086201);
        }
        g_ServerIDAddrs.clear();
    }

    void BackupOriginalValues(void)
    {
        if (backupDone) return;
        if (Process::CheckAddress(0x0061A2F8)) Process::Read32(0x0061A2F8, orig_61A2F8);
        if (Process::CheckAddress(0x0075DFD0)) Process::Read32(0x0075DFD0, orig_75DFD0);
        if (Process::CheckAddress(0x006E63F4)) Process::Read32(0x006E63F4, orig_6E63F4);
        if (Process::CheckAddress(0x00190EA8)) Process::Read32(0x00190EA8, orig_190EA8);
        if (Process::CheckAddress(0x001E7AD8)) Process::Read32(0x001E7AD8, orig_1E7AD8);
        backupDone = true;
    }

    void RestoreOriginalValues(void)
    {
        DisablePretendoAndAntiCrash();
        if (!backupDone) return;
        if (orig_61A2F8 != 0 && Process::CheckAddress(0x0061A2F8)) Process::Write32(0x0061A2F8, orig_61A2F8);
        if (orig_75DFD0 != 0 && Process::CheckAddress(0x0075DFD0)) Process::Write32(0x0075DFD0, orig_75DFD0);
        if (orig_6E63F4 != 0 && Process::CheckAddress(0x006E63F4)) Process::Write32(0x006E63F4, orig_6E63F4);
        if (orig_190EA8 != 0 && Process::CheckAddress(0x00190EA8)) Process::Write32(0x00190EA8, orig_190EA8);
        if (orig_1E7AD8 != 0 && Process::CheckAddress(0x001E7AD8)) Process::Write32(0x001E7AD8, orig_1E7AD8);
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
    void ApplyLightRGB(u32 param_1, u32 r, u32 g, u32 b)
    {
        if (!Process::CheckAddress(param_1 + 0x18)) return;
        *(u32 *)(param_1 + 8) = r;
        *(u32 *)(param_1 + 0xC) = g;
        u32 subPtr = *(u32 *)(param_1 + 0x18);
        if (subPtr != 0 && Process::CheckAddress(subPtr + 0x10)) *(u32 *)(subPtr + 0x10) = b;
    }

    void LightSwitchSetColor(bool ON, int colorMode)
    {
        u32 switchData = 0;
        if (!Process::Read32(0x00951030, switchData) || switchData == 0 || !Process::CheckAddress(switchData + 0x488)) return;
        auto data1 = (void(*)(u32, u32, u32, u32))0x00569118;
        auto data2 = (void(*)(u32))0x005696F8;
        auto data3 = (void(*)(u32, u32, u32, u32))0x0056946C;
        u32 r = 0, g = 0, b = 0;
        if (ON)
        {
            if (colorMode == 0) r = 0x3F800000;
            else if (colorMode == 1) g = 0x3F800000;
            else if (colorMode == 2) b = 0x3F800000;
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
        Keyboard kb("照明設定を選択してください", {"カラー変更 (赤 / 緑 / 青 / 黒)", "部屋ID設定 (0-255)"});
        int choice = kb.Open();
        if (choice == 0)
        {
            Keyboard colorKb("照明カラーを選択 (最大輝度)", {"赤", "緑", "青", "黒"});
            int c = colorKb.Open();
            if (c >= 0 && c <= 3) g_LightColor = c;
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
        if (!Process::CheckAddress(TargetAddress) || !Process::CheckAddress(PatchAddress)) return;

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
            if (lightState && g_LightColor != 3) LightSwitchONColor(g_RoomID, g_LightColor);
            else LightSwitchOFFColor(g_RoomID);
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
        InstallPretendoAndAntiCrash();
        InitMenu(*menu);
        menu->Run();
        RestoreOriginalValues();
        return 0;
    }
}
