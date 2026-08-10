#include "Messages.h"

#include "Prologue.h"

namespace Messages
{
    namespace
    {
        Leet::Level g_level = Leet::Level::Off;

        using QueueMessageFn = void (*)(RE::MessageBoxData*);
        QueueMessageFn g_original = nullptr;

        void Rewrite(RE::BSString& a_text)
        {
            // Length is preserved, so this writes into the existing buffer.
            auto* text = const_cast<char*>(a_text.c_str());
            Leet::Apply(text, std::strlen(text), g_level, Leet::Markup::Html);
        }

        // Message boxes build their text in C++ and hand it to the menu, so the
        // translator never sees it. This is where it is still one place.
        void QueueMessage(RE::MessageBoxData* a_this)
        {
            if (a_this) {
                Rewrite(a_this->bodyText);
                for (auto& button : a_this->buttonText) {
                    Rewrite(button);
                }
            }

            g_original(a_this);
        }
    }

    void Install(Leet::Level level)
    {
        if (level == Leet::Level::Off) {
            return;
        }

        const REL::Relocation<std::uintptr_t> queueMessage{ RELOCATION_ID(51422, 52271) };

        const auto previous = Prologue::Hook(queueMessage.address(), reinterpret_cast<std::uintptr_t>(&QueueMessage));
        if (!previous) {
            logger::info("Message box already hooked, leaving it alone");
            return;
        }

        g_level = level;
        g_original = reinterpret_cast<QueueMessageFn>(previous);
    }
}
