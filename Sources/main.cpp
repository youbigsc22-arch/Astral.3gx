#include <3ds.h>
#include "csvc.h"
#include <CTRPluginFramework.hpp>

namespace CTRPluginFramework
{
    static float g_CoordSpeed = 8.0f;

    void CameraControl(MenuEntry *entry)
    {
        if (!Process::CheckAddress(0x32018440))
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
        if (!Process::CheckAddress(0x006E63F4))
            return;

        if (Controller::IsKeyDown(Key::DPadUp))
            Process::Write32(0x006E63F4, 0xE3A0101B);
        else if (Controller::IsKeyDown(Key::DPadDown))
            Process::Write32(0x006E63F4, 0xE3A0104C);
    }

    void CoordinateModifierCirclePad(MenuEntry *entry)
    {
        u32 ptr = 0;

        if (!Process::Read32(0x00AA7994, ptr) || !Process::CheckAddress(ptr))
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
        Keyboard kb("Entrez la vitesse de deplacement\n(Defaut : 8.0)");
        float input = g_CoordSpeed;

        if (kb.Open(input) == 0)
        {
            if (input > 0.0f)
                g_CoordSpeed = input;
        }
    }

    void InitMenu(PluginMenu &menu)
    {
        menu += new MenuEntry("Camera Hijack (A/B/X/Y)", CameraControl);
        menu += new MenuEntry("Aller a l'Ile (Maintenir R)", GoToIsland);
        menu += new MenuEntry("Retour au Village (Maintenir L)", ReturnToTown);
        menu += new MenuEntry("NPC disparait (Haut/Bas)", NPCDisappear);
        menu += new MenuEntry("Deplacement Coordonnees (Stick)", CoordinateModifierCirclePad, SetCoordSpeed);
    }

    int main(void)
    {
        PluginMenu *menu = new PluginMenu("{\xE3\x82\xBB\xE3\x83\x83\xE3\x82\xB7\xE3\x83\xA7\xE3\x83\xB3 V - | 1 | 0 | 0 }", 0, 0, 0);
        menu->SynchronizeWithFrame(true);

        InitMenu(*menu);
        menu->Run();

        delete menu;
        return 0;
    }
}
