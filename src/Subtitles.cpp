#include "Subtitles.h"

namespace Subtitles
{
    namespace
    {
        Leet::Level g_level = Leet::Level::Off;

        // The singleton address never moves, so the address library lookup
        // inside GetSingleton happens once instead of every frame.
        RE::SubtitleManager* g_manager = nullptr;

        using AdvanceMovieFn = void (*)(RE::IMenu*, float, std::uint32_t);
        AdvanceMovieFn g_advanceMovie = nullptr;

        // Subtitles live in the manager's array, which both the HUD and any
        // plugin drawing its own reads from. Rewriting them there covers
        // everyone without touching a shared function.
        void AdvanceMovie(RE::IMenu* a_this, float a_interval, std::uint32_t a_currentTime)
        {
            g_advanceMovie(a_this, a_interval, a_currentTime);

            if (!g_manager) {
                g_manager = RE::SubtitleManager::GetSingleton();
                if (!g_manager) {
                    return;
                }
            }

            if (g_manager->subtitles.empty()) {
                return;
            }

            RE::BSSpinLockGuard guard(g_manager->lock);

            // Length is preserved, so this writes into the existing buffer. A
            // line already rewritten comes out identical and is not touched.
            // c_str() rather than data(), whose non const overload does not
            // compile in CommonLibSSE 3.6.0.
            for (auto& info : g_manager->subtitles) {
                Leet::Apply(const_cast<char*>(info.subtitle.c_str()), info.subtitle.size(), g_level,
                            Leet::Markup::None);
            }
        }
    }

    void Install(Leet::Level level)
    {
        if (level == Leet::Level::Off) {
            return;
        }

        g_level = level;

        // A vtable slot, so any number of plugins can stack here in any order.
        REL::Relocation<std::uintptr_t> hud{ RE::VTABLE_HUDMenu[0] };
        g_advanceMovie = reinterpret_cast<AdvanceMovieFn>(hud.write_vfunc(0x5, &AdvanceMovie));
    }
}
