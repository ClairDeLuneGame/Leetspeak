#pragma once

namespace Leet
{
    enum class Level
    {
        Off,
        Light,
        Full
    };

    // What to leave alone in the text.
    enum class Markup
    {
        None,  // plain text
        Html,  // <tags> and &entities;
        Book   // the above plus the [pagebreak] markers books use
    };

    Level ParseLevel(std::string_view name, Level fallback);

    std::string_view ToString(Level level);

    // Substitutes in place, one character for one character, so the text keeps
    // its length. Returns true when something changed.
    bool Apply(wchar_t* text, std::size_t length, Level level, Markup markup);

    // Narrow. Only ASCII is touched, which holds whether the text is UTF-8 or a
    // single byte code page, but accented letters stay as they are.
    bool Apply(char* text, std::size_t length, Level level, Markup markup);
}
