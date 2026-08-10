#pragma once

namespace Prologue
{
    // Writes a branch over the first five bytes of a function and returns an
    // address that runs what was there before.
    //
    // Returns 0 when another plugin is already on the prologue. Its branch is
    // relative and would point elsewhere once moved into our trampoline, so we
    // stay out rather than break it.
    //
    // Needs about 35 bytes of trampoline per hook, allocated by the caller.
    // AllocTrampoline must not be called again afterwards: it frees the block
    // the earlier hooks are living in.
    std::uintptr_t Hook(std::uintptr_t target, std::uintptr_t detour);
}
