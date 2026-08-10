#include "Translator.h"

namespace Translator
{
    namespace
    {
        using TranslateInfo = RE::GFxTranslator::TranslateInfo;
        using TranslateFn = void (*)(RE::GFxTranslator*, TranslateInfo*);

        constexpr std::size_t kTranslateIndex = 0x2;

        struct Patched
        {
            std::uintptr_t vtable;
            TranslateFn    original;
        };

        // A vanilla setup has one translator class. A translation plugin adds
        // its own, and may hand a menu either of them, so the hook can be
        // dispatching between several at once.
        std::array<Patched, 8>   g_patched{};
        std::atomic<std::size_t> g_count{ 0 };

        Leet::Level g_level = Leet::Level::Off;

        // Some menus feed the text they display back into the game: RaceMenu
        // looks up a preset by the name shown in the list, the console reads
        // the line you typed. Rewriting those breaks them, so the substitution
        // stops while they are open.
        std::vector<std::string> g_skipMenus;
        std::atomic<bool>        g_suppressed{ false };

        // Every menu name is logged the first time it opens, so the ones to put
        // in SkipMenus can be read off the log instead of guessed.
        std::vector<std::string> g_seenMenus;

        TranslateFn FindOriginal(std::uintptr_t a_vtable)
        {
            const auto count = g_count.load(std::memory_order_acquire);
            for (std::size_t i = 0; i < count; ++i) {
                if (g_patched[i].vtable == a_vtable) {
                    return g_patched[i].original;
                }
            }

            return nullptr;
        }

        void Translate(RE::GFxTranslator* a_this, TranslateInfo* a_info)
        {
            // Chained rather than replaced, so every other translation plugin
            // still gets to do its work first.
            if (const auto original = FindOriginal(*reinterpret_cast<std::uintptr_t*>(a_this))) {
                original(a_this, a_info);
            }

            if (!a_info || g_level == Leet::Level::Off || g_suppressed.load(std::memory_order_relaxed)) {
                return;
            }

            // Once translated, the result buffer is ours to edit, and one
            // character always becomes one character, so the pass happens in
            // place. SetResult would copy the same bytes back.
            if (a_info->flags.any(TranslateInfo::Flag::kTranslated) && a_info->result) {
                Leet::Apply(a_info->result->data(), a_info->result->size(), g_level,
                            a_info->flags.any(TranslateInfo::Flag::kResultHTML) ? Leet::Markup::Html
                                                                                : Leet::Markup::None);
                return;
            }

            // Nothing was found, so what shows on screen is the key, and the
            // key is const.
            const auto* key = a_info->GetKey();
            if (!key || !*key) {
                return;
            }

            // Reused, so a menu full of labels does not allocate per line.
            thread_local std::wstring text;
            text.assign(key);

            const bool html = a_info->IsKeyHTML();
            if (!Leet::Apply(text.data(), text.size(), g_level,
                             html ? Leet::Markup::Html : Leet::Markup::None)) {
                return;
            }

            if (html) {
                a_info->SetResultHTML(text.c_str(), text.size());
            } else {
                a_info->SetResult(text.c_str(), text.size());
            }
        }

        void Patch(std::uintptr_t a_vtable)
        {
            const auto count = g_count.load(std::memory_order_relaxed);

            if (!a_vtable || count == g_patched.size()) {
                return;
            }

            for (std::size_t i = 0; i < count; ++i) {
                if (g_patched[i].vtable == a_vtable) {
                    return;
                }
            }

            const auto slot = a_vtable + kTranslateIndex * sizeof(std::uintptr_t);

            // Published before the slot is redirected, so a call landing on the
            // hook always finds the address to chain to.
            g_patched[count] = { a_vtable, *reinterpret_cast<TranslateFn*>(slot) };
            g_count.store(count + 1, std::memory_order_release);

            REL::safe_write(slot, reinterpret_cast<std::uintptr_t>(&Translate));

            logger::info("Patched translator at 0x{:X}", a_vtable);
        }

        void PatchStateOf(const RE::GFxStateBag* a_bag)
        {
            if (!a_bag) {
                return;
            }

            if (const auto state = a_bag->GetState<RE::GFxTranslator>(RE::GFxState::StateType::kTranslator)) {
                Patch(*reinterpret_cast<std::uintptr_t*>(state.get()));
            }
        }

        // A menu can be handed a translator of its own long after we install.
        // ScaleformTranslationPP does this to the journal, which is why the
        // class is patched above and not just the instance we found.
        class MenuWatch : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
        {
        public:
            static MenuWatch* GetSingleton()
            {
                static MenuWatch instance;
                return &instance;
            }

            RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event,
                                                  RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
            {
                auto* ui = RE::UI::GetSingleton();
                if (!a_event || !ui) {
                    return RE::BSEventNotifyControl::kContinue;
                }

                // Asked of the UI rather than counted, so an opening we never
                // saw cannot leave the flag stuck.
                g_suppressed.store(std::ranges::any_of(g_skipMenus,
                                                       [ui](const auto& name) { return ui->IsMenuOpen(name); }),
                                   std::memory_order_relaxed);

                if (a_event->opening) {
                    const std::string_view name = a_event->menuName;
                    if (std::ranges::find(g_seenMenus, name) == g_seenMenus.end()) {
                        g_seenMenus.emplace_back(name);
                        logger::info("Menu: {}", name);
                    }

                    if (const auto menu = ui->GetMenu(a_event->menuName)) {
                        PatchStateOf(menu->uiMovie.get());
                    }
                }

                return RE::BSEventNotifyControl::kContinue;
            }

        private:
            MenuWatch() = default;
        };
    }

    void Install(Leet::Level level, std::vector<std::string> skipMenus)
    {
        if (level == Leet::Level::Off) {
            return;
        }

        g_level = level;
        g_skipMenus = std::move(skipMenus);

        // The vanilla class, wherever the game uses it.
        Patch(REL::Relocation<std::uintptr_t>{ RE::VTABLE_BSScaleformTranslator[0] }.address());

        // Whatever sits on the loader: the same class on a vanilla setup,
        // another plugin's otherwise.
        if (const auto* manager = RE::BSScaleformManager::GetSingleton()) {
            PatchStateOf(manager->loader);
        }

        if (auto* ui = RE::UI::GetSingleton()) {
            ui->AddEventSink<RE::MenuOpenCloseEvent>(MenuWatch::GetSingleton());
        }
    }
}
