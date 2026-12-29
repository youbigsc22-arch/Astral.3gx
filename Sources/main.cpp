#include <CTRPluginFramework.hpp>

namespace CTRPluginFramework
{
    void PatchProcess(FwkSettings &settings)
    {
        settings.WaitTimeToBoot = Seconds(0);
    }

    int main(void)
    {
        PluginMenu *menu = new PluginMenu("AutoPatch", 1, 0, 0);
        menu->SynchronizeWithFrame(true);

        menu->Callback([]()
        {
            u32 chatInput = 0;
            bool hasChat = Process::Read32(0x32E208F0, chatInput);

            if (Controller::IsKeyDown(Key::B) || (hasChat && chatInput == 0x31))
                Process::Write32(0x32018440, 0);
            else if (Controller::IsKeyDown(Key::A) || (hasChat && chatInput == 0x32))
                Process::Write32(0x32018440, 1);
            else if (Controller::IsKeyDown(Key::X) || (hasChat && chatInput == 0x33))
                Process::Write32(0x32018440, 2);
            else if (Controller::IsKeyDown(Key::Y) || (hasChat && chatInput == 0x34))
                Process::Write32(0x32018440, 3);
        });

        menu->ShowWelcomeMessage(false);
        menu->Run();
        delete menu;
        return 0;
    }
}
