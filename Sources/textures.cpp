#include <CTRPluginFramework.hpp>
#include <vector>
#include <string>

namespace CTRPluginFramework
{
    static u32 g_BlackScreenDelaySeconds = 0;

    void SetBlackScreenDelay(MenuEntry *entry)
    {
        const std::vector<std::string> options = {
            "Instantané (0 sec)",
            "5 secondes",
            "15 secondes",
            "30 secondes",
            "1 minute (60 sec)",
            "5 minutes (300 sec)",
            "10 minutes (600 sec)"
        };

        const std::vector<u32> delays = {
            0, 5, 15, 30, 60, 300, 600
        };

        Keyboard kb("Délai de l'écran noir :");
        kb.Populate(options);

        int choice = kb.Open();
        if (choice >= 0 && choice < static_cast<int>(delays.size()))
        {
            g_BlackScreenDelaySeconds = delays[choice];
            OSD::Notify("Délai : " + options[choice]);
        }
    }

    void BlackScreenDiveCheat(MenuEntry *entry)
    {
        static Clock timer;
        static bool isBlackScreenActive = false;

        if (!entry->IsActivated())
        {
            isBlackScreenActive = false;
            return;
        }

        const u32 baseAddr = 0x33000000;
        const u32 stateAddr = baseAddr + 0x00099F84;
        const u32 actionAddr = baseAddr + 0x12C + 0x00099FE4;
        const u32 screenAddr = baseAddr + 0x0009A70C;

        if (!Process::CheckAddress(stateAddr) || !Process::CheckAddress(actionAddr) || !Process::CheckAddress(screenAddr))
            return;

        u32 playerState = 0;
        if (!Process::Read32(stateAddr, playerState))
            return;

        if (Controller::IsKeysDown(Key::Start | Key::B))
        {
            if (isBlackScreenActive)
            {
                isBlackScreenActive = false;
                OSD::Notify("Écran noir annulé.");
            }
            return;
        }

        if (playerState != 0xFFFFFFFF && playerState != 0)
        {
            if (Controller::IsKeyDown(Key::B))
            {
                Process::Write32(actionAddr, 0x06212100);

                if (g_BlackScreenDelaySeconds > 0 && !isBlackScreenActive)
                {
                    timer.Restart();
                    isBlackScreenActive = true;
                }
            }

            if (g_BlackScreenDelaySeconds == 0)
            {
                Process::Write32(screenAddr, 0x00017233);
            }
            else if (isBlackScreenActive)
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
        }
    }

    void InitMenu(PluginMenu &menu)
    {
        MenuFolder *folder = new MenuFolder("ACNL 1.5 JPN - Plongée");

        MenuEntry *blackScreenEntry = new MenuEntry(
            "Écran noir après plongée (Int/Ext)",
            BlackScreenDiveCheat,
            SetBlackScreenDelay,
            "B : Activer (Intérieur/Extérieur)\nStart + B : Annuler l'écran noir en cours\nIcône paramètres : Régler le délai"
        );

        *folder += blackScreenEntry;
        menu += folder;
    }

    int main(void)
    {
        PluginMenu *menu = new PluginMenu("ACNL 1.5 JPN CTRPF", 1, 0, 0, "Plugin ACNL 1.5 JPN");
        menu->SynchronizeWithFrame(true);
        InitMenu(*menu);
        menu->Run();

        delete menu;
        return 0;
    }
}
