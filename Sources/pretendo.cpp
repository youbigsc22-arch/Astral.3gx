#include <3ds.h>
#include <CTRPluginFramework.hpp>
#include <vector>
#include <cstring>

namespace CTRPluginFramework
{
    static u32 orig_Packet81Addr = 0;
    static u32 orig_Packet81Val = 0;
    static std::vector<u32> g_ServerIDAddrs;

    static bool IsACNLTitleID(u64 titleID)
    {
        return (
            titleID == 0x0004000000086200ULL ||
            titleID == 0x0004000000198D00ULL ||
            titleID == 0x0004000000086300ULL ||
            titleID == 0x0004000000198E00ULL ||
            titleID == 0x0004000000086400ULL ||
            titleID == 0x0004000000198F00ULL ||
            titleID == 0x0004000000086500ULL ||
            titleID == 0x0004000000199000ULL ||
            titleID == 0x00040000004C5400ULL
        );
    }

    static u32 SearchPattern(u32 startAddr, u32 size, const u8 *pattern, size_t patSize)
    {
        if (size < patSize)
            return 0;

        u8 *mem = reinterpret_cast<u8 *>(startAddr);
        for (u32 i = 0; i <= size - patSize; i += 4)
        {
            if (std::memcmp(mem + i, pattern, patSize) == 0)
                return startAddr + i;
        }
        return 0;
    }

    void InstallPretendoAndAntiCrash(void)
    {
        if (!IsACNLTitleID(Process::GetTitleID()))
            return;

        u32 textStart = 0x00100000;
        u32 textSize = Process::GetTextSize();
        if (textSize == 0)
            textSize = 0x00900000;

        const u8 packet81Pat[] = { 0xF0, 0x40, 0x2D, 0xE9, 0x6B, 0xDF, 0x4D, 0xE2 };
        u32 handlerAddr = SearchPattern(textStart, textSize, packet81Pat, sizeof(packet81Pat));
        if (handlerAddr != 0 && Process::CheckAddress(handlerAddr))
        {
            orig_Packet81Addr = handlerAddr;
            Process::Read32(handlerAddr, orig_Packet81Val);
            Process::Write32(handlerAddr, 0xE12FFF1E);
        }

        u32 endAddr = textStart + textSize;
        for (u32 addr = textStart; addr < endAddr; addr += 4)
        {
            if (!Process::CheckAddress(addr))
                break;

            u32 val = 0;
            if (Process::Read32(addr, val) && val == 0x00086201)
            {
                if (Process::Write32(addr, 0x00086202))
                    g_ServerIDAddrs.push_back(addr);
            }
        }
    }

    void DisablePretendoAndAntiCrash(void)
    {
        if (orig_Packet81Addr != 0 && Process::CheckAddress(orig_Packet81Addr))
        {
            Process::Write32(orig_Packet81Addr, orig_Packet81Val);
            orig_Packet81Addr = 0;
        }

        for (u32 addr : g_ServerIDAddrs)
        {
            if (Process::CheckAddress(addr))
                Process::Write32(addr, 0x00086201);
        }
        g_ServerIDAddrs.clear();
    }
}
