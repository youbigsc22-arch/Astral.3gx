#include <3ds.h>
#include "csvc.h"
#include <CTRPluginFramework.hpp>

namespace CTRPluginFramework
{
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

    void InitMenu(PluginMenu &menu)
    {
        menu += new MenuEntry("Camera Hijack (A/B/X/Y)", CameraControl);
        menu += new MenuEntry("Aller a l'Ile (Maintenir R)", GoToIsland);
        menu += new MenuEntry("Retour au Village (Maintenir L)", ReturnToTown);
        menu += new MenuEntry("NPC disparaît (Haut/Bas)", NPCDisappear);
    }

    int main(void)
    {
        PluginMenu *menu = new PluginMenu("ACNL Plugin", 1, 0, 0);
        menu->SynchronizeWithFrame(true);

        InitMenu(*menu);
        menu->Run();

        delete menu;
        return 0;
    }
}
