#include "Prologue.h"

namespace Prologue
{
    namespace
    {
        constexpr std::size_t  kBranchSize = 5;
        constexpr std::uint8_t kRelativeJump = 0xE9;

#pragma pack(push, 1)
        // jmp qword ptr [rip + 0], destination stored right behind it.
        struct AbsoluteJump
        {
            std::uint8_t  opcode{ 0xFF };
            std::uint8_t  modrm{ 0x25 };
            std::int32_t  displacement{ 0 };
            std::uint64_t destination{ 0 };
        };
#pragma pack(pop)

        static_assert(sizeof(AbsoluteJump) == 0xE);
    }

    std::uintptr_t Hook(std::uintptr_t a_target, std::uintptr_t a_detour)
    {
        if (*reinterpret_cast<const std::uint8_t*>(a_target) == kRelativeJump) {
            return 0;
        }

        auto& trampoline = SKSE::GetTrampoline();

        AbsoluteJump resume{};
        resume.destination = a_target + kBranchSize;

        auto* stub = static_cast<std::uint8_t*>(trampoline.allocate(kBranchSize + sizeof(resume)));
        std::memcpy(stub, reinterpret_cast<const void*>(a_target), kBranchSize);
        std::memcpy(stub + kBranchSize, &resume, sizeof(resume));

        trampoline.write_branch<kBranchSize>(a_target, a_detour);
        return reinterpret_cast<std::uintptr_t>(stub);
    }
}
