#include <3ds.h>
#include "csvc.h"
#include <CTRPluginFramework.hpp>
#include <cstring>

namespace CTRPluginFramework
{
    void InstallPretendoAndAntiCrash(void);
    void DisablePretendoAndAntiCrash(void);

    static float g_CoordSpeed = 8.0f;
    static u32 orig_61A2F8 = 0, orig_75DFD0 = 0, orig_6E63F4 = 0;
    static bool backupDone = false;

    static int g_LightColor = 0;
    static u32 g_SwitchDataPtr = 0;
    static u32 g_FuncData1 = 0;
    static u32 g_FuncData2 = 0;
    static u32 g_FuncData3 = 0;
    static bool g_RGBScanned = false;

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

    void FindJPNLightAddresses(void)
    {
        if (g_RGBScanned) return;
        g_RGBScanned = true;

        for (u32 addr = 0x0094E000; addr < 0x00953000; addr += 4)
        {
            if (!Process::CheckAddress(addr)) continue;
            u32 ptr = 0;
            if (Process::Read32(addr, ptr) && ptr >= 0x30000000 && ptr <= 0x38000000)
            {
                if (Process::CheckAddress(ptr + 0x488))
                {
                    u32 check = 0;
                    if (Process::Read32(ptr + 0x3F4 + 0x18, check) && check >= 0x30000000 && check <= 0x38000000)
                    {
                        g_SwitchDataPtr = addr;
                        break;
                    }
                }
            }
        }

        for (int offset = -0x2000; offset <= 0x2000; offset += 4)
        {
            u32 f1 = 0x00569118 + offset;
            u32 f2 = 0x005696F8 + offset;
            u32 f3 = 0x0056946C + offset;
            if (Process::CheckAddress(f1) && Process::CheckAddress(f2) && Process::CheckAddress(f3))
            {
                u32 op1 = 0, op2 = 0, op3 = 0;
                Process::Read32(f1, op1);
                Process::Read32(f2, op2);
                Process::Read32(f3, op3);
                if ((op1 & 0xFFFF0000) == 0xE92D0000 && (op2 & 0xFFFF0000) == 0xE92D0000 && (op3 & 0xFFFF0000) == 0xE92D0000)
                {
                    g_FuncData1 = f1;
                    g_FuncData2 = f2;
                    g_FuncData3 = f3;
                    break;
                }
            }
        }
    }

    void ApplyLightRGB(u32 param_1, u32 r, u32 g, u32 b)
    {
        if (!Process::CheckAddress(param_1 + 0x18)) return;
        Process::Write32(param_1 + 0x08, r);
        Process::Write32(param_1 + 0x0C, g);
        u32 subPtr = 0;
        if (Process::Read32(param_1 + 0x18, subPtr) && subPtr != 0 && Process::CheckAddress(subPtr + 0x10))
            Process::Write32(subPtr + 0x10, b);
    }

    void ApplyJPNRGBColor(int colorMode)
    {
        FindJPNLightAddresses();

        u32 r = 0, g = 0, b = 0;
        if (colorMode == 0) r = 0x3F800000;
        else if (colorMode == 1) g = 0x3F800000;
        else if (colorMode == 2) b = 0x3F800000;

        if (g_SwitchDataPtr != 0 && Process::CheckAddress(g_SwitchDataPtr))
        {
            u32 switchData = 0;
            if (Process::Read32(g_SwitchDataPtr, switchData) && switchData != 0 && Process::CheckAddress(switchData + 0x488))
            {
                ApplyLightRGB(switchData + 0x3F4, r, g, b);
                if (g_FuncData1 != 0 && g_FuncData2 != 0 && g_FuncData3 != 0)
                {
                    u32 arg3 = 0;
                    Process::Read32(switchData + 0x488, arg3);
                    auto data1 = (void(*)(u32, u32, u32, u32))g_FuncData1;
                    auto data2 = (void(*)(u32))g_FuncData2;
                    auto data3 = (void(*)(u32, u32, u32, u32))g_FuncData3;
                    data1(switchData + 0x38, switchData + 0x3F4, arg3, 0);
                    ApplyLightRGB(switchData + 0x3F4, r, g, b);
                    data2(switchData + 0x38);
                    data3(switchData + 0x38, switchData + 0x3F4, arg3, 0);
                }
            }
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

    void LightSwitchSettingsJPN(MenuEntry *entry)
    {
        Keyboard kb("照明RGBカラーを選択 (最大輝度)", {"赤", "緑", "青", "黒"});
        int c = kb.Open();
        if (c >= 0 && c <= 3) g_LightColor = c;
    }

    void LightSwitchJPN(MenuEntry *entry)
    {
        static bool lightState = false;
        if (!entry->IsActivated()) return;

        if (Controller::IsKeysPressed(Key::L | Key::DPadLeft))
        {
            lightState = !lightState;
            if (lightState)
            {
                if (Process::CheckAddress(0x005B3BA0) && Process::CheckAddress(0x005B3BBC) && Process::CheckAddress(0x005B5E90))
                {
                    Process::Write32(0x005B3BA0, 0xE1A00000);
                    Process::Write32(0x005B3BBC, 0xEA000026);
                    Process::Write32(0x005B5E90, 0xE3A0000A);
                }
                ApplyJPNRGBColor(g_LightColor);
            }
            else
            {
                if (Process::CheckAddress(0x005B3BA0) && Process::CheckAddress(0x005B3BBC) && Process::CheckAddress(0x005B5E90))
                {
                    Process::Write32(0x005B3BA0, 0x0A00000D);
                    Process::Write32(0x005B3BBC, 0x0A000026);
                    Process::Write32(0x005B5E90, 0xE3A00000);
                }
                ApplyJPNRGBColor(3);
            }
        }
        else if (Controller::IsKeyDown(Key::Y))
        {
            lightState = false;
            if (Process::CheckAddress(0x005B3BA0) && Process::CheckAddress(0x005B3BBC) && Process::CheckAddress(0x005B5E90))
            {
                Process::Write32(0x005B3BA0, 0x0A00000D);
                Process::Write32(0x005B3BBC, 0x0A000026);
                Process::Write32(0x005B5E90, 0xE3A00000);
            }
        }
    }

    void InitMenu(PluginMenu &menu)
    {
        menu += new MenuEntry("カメラ操作 (A/B/X/Y)", CameraControl);
        menu += new MenuEntry("南の島へ移動 (R長押し)", GoToIsland);
        menu += new MenuEntry("村へ戻る (L長押し)", ReturnToTown);
        menu += new MenuEntry("NPC消去 (十字キー上下)", NPCDisappear);
        menu += new MenuEntry("座標移動 (スライドパッド)", CoordinateModifierCirclePad, SetCoordSpeed);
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
