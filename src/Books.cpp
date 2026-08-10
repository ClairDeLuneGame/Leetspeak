#include "Books.h"

#include "Prologue.h"

namespace Books
{
    namespace
    {
        Leet::Level g_level = Leet::Level::Off;

        using OpenBookFn = void (*)(const RE::BSString&, const RE::ExtraDataList*, RE::TESObjectREFR*,
                                    RE::TESObjectBOOK*, const RE::NiPoint3&, const RE::NiMatrix3&, float, bool);
        OpenBookFn g_original = nullptr;

        // Book text never reaches the Scaleform translator, so it is taken here,
        // where the menu receives it whole.
        void OpenBookMenu(const RE::BSString& a_description, const RE::ExtraDataList* a_extraList,
                          RE::TESObjectREFR* a_ref, RE::TESObjectBOOK* a_book, const RE::NiPoint3& a_pos,
                          const RE::NiMatrix3& a_rot, float a_scale, bool a_useDefaultPos)
        {
            // Length is preserved, so this writes into the caller's buffer.
            // strlen rather than size(), a uint16 that would truncate on a long
            // book.
            auto* text = const_cast<char*>(a_description.c_str());
            Leet::Apply(text, std::strlen(text), g_level, Leet::Markup::Book);

            g_original(a_description, a_extraList, a_ref, a_book, a_pos, a_rot, a_scale, a_useDefaultPos);
        }
    }

    void Install(Leet::Level level)
    {
        if (level == Leet::Level::Off) {
            return;
        }

        const REL::Relocation<std::uintptr_t> openBook{ RELOCATION_ID(50122, 51053) };

        const auto previous = Prologue::Hook(openBook.address(), reinterpret_cast<std::uintptr_t>(&OpenBookMenu));
        if (!previous) {
            logger::info("Book menu already hooked, leaving books alone");
            return;
        }

        g_level = level;
        g_original = reinterpret_cast<OpenBookFn>(previous);
    }
}
