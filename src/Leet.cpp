#include "Leet.h"

#include <cctype>
#include <type_traits>

namespace Leet
{
    namespace
    {
        // Latin-1 Supplement and Latin Extended-A folded to a base letter, so
        // accented text still gets substituted. A dot means no equivalent.
        constexpr wchar_t kNoFold = L'.';
        constexpr wchar_t kFoldFirst = 0x00C0;
        constexpr wchar_t kFoldLast = 0x017F;

        constexpr std::wstring_view kFold =
            L"AAAAAAACEEEEIIII"
            L"DNOOOOO.OUUUUY.."
            L"aaaaaaaceeeeiiii"
            L"dnooooo.ouuuuy.y"
            L"AaAaAaCcCcCcCcDd"
            L"DdEeEeEeEeEeGgGg"
            L"GgGgHhHhIiIiIiIi"
            L"IiIiJjKkkLlLlLlL"
            L"lLlNnNnNnnNnOoOo"
            L"OoOoRrRrRrSsSsSs"
            L"SsTtTtTtUuUuUuUu"
            L"UuUuWwYyYZzZzZzs";

        static_assert(kFold.size() == kFoldLast - kFoldFirst + 1);

        wchar_t Fold(wchar_t c)
        {
            if (c < kFoldFirst || c > kFoldLast) {
                return c;
            }

            const auto base = kFold[c - kFoldFirst];
            return base == kNoFold ? c : base;
        }

        // No replacement is a character that is itself replaced, so a second
        // pass changes nothing. None is < or &, which would turn plain text
        // into markup on the way to a Flash text field.
        wchar_t Substitute(wchar_t c, Level level)
        {
            if (level == Level::Full) {
                switch (c) {
                case L'b': case L'B': return L'8';
                case L'c': case L'C': return L'(';
                case L'g': case L'G': return L'9';
                case L'i': case L'I': return L'1';
                case L'l': case L'L': return L'1';
                case L'q': case L'Q': return L'9';
                case L's': case L'S': return L'5';
                case L't': case L'T': return L'7';
                case L'x': case L'X': return L'%';
                case L'z': case L'Z': return L'2';
                default:              break;
                }
            }

            switch (c) {
            case L'a': case L'A': return L'4';
            case L'e': case L'E': return L'3';
            case L'o': case L'O': return L'0';
            default:              return c;
            }
        }

        // Index of the closing character, or the last one when the markup runs
        // off the end and the rest of the text is markup anyway.
        template <class C>
        std::size_t SkipTo(const C* text, std::size_t length, std::size_t start, C close)
        {
            for (auto i = start + 1; i < length; ++i) {
                if (text[i] == close) {
                    return i;
                }
            }

            return length - 1;
        }

        // Index of the closing semicolon, or start when this ampersand does not
        // begin an entity. Bounded, so a stray & does not swallow a sentence.
        template <class C>
        std::size_t SkipEntity(const C* text, std::size_t length, std::size_t start)
        {
            const auto end = std::min(length, start + 12);

            for (auto i = start + 1; i < end; ++i) {
                const auto c = static_cast<wchar_t>(text[i]);
                if (c == L';') {
                    return i;
                }

                const bool name = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
                                  (c >= L'0' && c <= L'9') || c == L'#';
                if (!name) {
                    break;
                }
            }

            return start;
        }

        template <class C>
        bool Rewrite(C* text, std::size_t length, Level level, Markup markup)
        {
            bool changed = false;

            for (std::size_t i = 0; i < length; ++i) {
                const auto c = text[i];

                if (markup != Markup::None) {
                    if (c == static_cast<C>('<')) {
                        i = SkipTo(text, length, i, static_cast<C>('>'));
                        continue;
                    }
                    if (c == static_cast<C>('&')) {
                        if (const auto end = SkipEntity(text, length, i); end != i) {
                            i = end;
                            continue;
                        }
                    }
                    if (markup == Markup::Book && c == static_cast<C>('[')) {
                        i = SkipTo(text, length, i, static_cast<C>(']'));
                        continue;
                    }
                }

                C base = c;

                if constexpr (std::is_same_v<C, wchar_t>) {
                    base = Fold(c);
                } else if (static_cast<unsigned char>(c) >= 0x80) {
                    // A lead or continuation byte, left alone so the string
                    // stays valid whatever the encoding turns out to be.
                    continue;
                }

                const auto leet = static_cast<C>(Substitute(static_cast<wchar_t>(base), level));
                if (leet != base) {
                    text[i] = leet;
                    changed = true;
                }
            }

            return changed;
        }
    }

    Level ParseLevel(std::string_view name, Level fallback)
    {
        // Compared against lower case names, so Off and off both work.
        const auto matches = [name](std::string_view other) {
            return std::ranges::equal(name, other, [](char a, char b) {
                return std::tolower(static_cast<unsigned char>(a)) == b;
            });
        };

        if (matches("off")) {
            return Level::Off;
        }
        if (matches("light")) {
            return Level::Light;
        }
        if (matches("full")) {
            return Level::Full;
        }

        return fallback;
    }

    std::string_view ToString(Level level)
    {
        switch (level) {
        case Level::Light: return "Light";
        case Level::Full:  return "Full";
        default:           return "Off";
        }
    }

    bool Apply(wchar_t* text, std::size_t length, Level level, Markup markup)
    {
        // A leading $ is a translation id the lookup did not resolve. Rewriting
        // it would only make the missing entry harder to recognise.
        if (level == Level::Off || !text || length == 0 || text[0] == L'$') {
            return false;
        }

        return Rewrite(text, length, level, markup);
    }

    bool Apply(char* text, std::size_t length, Level level, Markup markup)
    {
        if (level == Level::Off || !text || length == 0 || text[0] == '$') {
            return false;
        }

        return Rewrite(text, length, level, markup);
    }
}
