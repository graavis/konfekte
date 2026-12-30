// Break loops and the Chaos knob: neither moves a hit of the groove's kick, so the pulse stays where the groove puts it.
#include "Library.h"

namespace
{
constexpr int step = 24, bar = 384;                                      // ticks in a sixteenth and in a bar
struct Loop { const char* name; const char* kick[2]; const char* snare[2]; const char* hats[2]; const char* open; };      // two bars each; o quiet, x normal, X loud
const Loop loops[numLoops] = {
    { "Groove's own", {}, {}, {}, {} },
    { "None", {}, {}, {}, {} },
    { "Sprinkles", { "X.x.......xx....", "X.x.......x.x..." }, { "....X..o.o..X..o", "....X..o.o..X.oo" }, { "x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.x.x." }, "..............x." },
    { "Skippy",    { "X..x....X..x....", "X..x....X..x..x." }, { "....X..o....X.o.", "....X..o....X..x" }, { "x.xxx.xxx.xxx.xx", "x.xxx.xxx.xxx.x." }, "..............x." },
    { "Stompy",    { "X...x...X...x...", "X...x...X...x.x." }, { "....X.......X...", "....X.......X.oo" }, { "x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.xxxx" }, "..x...x...x...x." },
    { "Crumbs",    { "X.....x.X.......", "X.....x.X..x...." }, { "....X.......X..o", "....X..o....X..o" }, { "xoxoxoxoxoxoxoxo", "xoxoxoxoxoxoxoxo" }, "................" },
    { "Shaky",     { "................", "................" }, { ".......o.o.....o", ".......o.o....oo" }, { "xoxxoxxoxoxxoxxo", "xoxxoxxoxoxxoxxo" }, "................" },
    { "Slow-mo",   { "X.....x...x.....", "X.....x...x..x.." }, { "........X.....o.", "........X..o..o." }, { "x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.x.x." }, "......x........." } };
constexpr float velocity (char c) { return c == 'X' ? 1.f : c == 'x' ? .78f : .32f; }

float chance (int seed, int what, int where)                             // the same answer every time, from 0 to 1
{
    auto h = (juce::uint32) seed * 0x9e3779b1u ^ (juce::uint32) what * 0x85ebca6bu ^ (juce::uint32) where * 0xc2b2ae35u;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
    return (float) (h >> 8) / 16777216.f;
}
bool isBreak (int n) { return n >= nBreakKick && n <= nBreakOpen; }
bool isSnare (int n) { return n == nSnare || n == nSnareHigh; }
}

juce::String loopName (int l) { return loops[l].name; }

Block remix (const Block& from, int loop, float chaos, int seed)
{
    Block b = from; auto& n = b.notes; if (n.empty() || (loop == 0 && chaos <= 0)) return b;
    const int last = n.back().tick;
    auto add = [&n] (int tick, int note, float vel) { n.push_back ({ tick, (juce::uint8) note, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (vel * 120)) }); };
    auto remove = [&n] (auto test) { n.erase (std::remove_if (n.begin(), n.end(), test), n.end()); };
    auto tidy = [&n] { std::stable_sort (n.begin(), n.end(), [] (auto& x, auto& y) { return x.tick != y.tick ? x.tick < y.tick : x.note != y.note ? x.note < y.note : x.vel > y.vel; }); n.erase (std::unique (n.begin(), n.end(), [] (auto& x, auto& y) { return x.tick == y.tick && x.note == y.note; }), n.end()); };

    if (loop > 0)
    {
        remove ([] (auto& x) { return isBreak (x.note); });
        const int end = b.section == 3 ? b.length / 2 : b.section == 5 ? last : b.length;         // steps aside for a fill, and stops with the last hit
        if (loop > 1) for (int t = 0; t < end; t += step)
        {
            const auto& l = loops[loop]; const int two = t / bar % 2, at = t % bar / step;
            for (auto [s, note] : { std::pair { l.kick[two], (int) nBreakKick }, { l.snare[two], (int) nBreakSnare }, { l.hats[two], (int) nBreakHat }, { l.open, (int) nBreakOpen } }) if (s[at] != '.') add (t, note, velocity (s[at]));
        }
        tidy();
    }
    if (chaos <= 0) return b;

    enum { hats, ghosts, percs, kicks, glitches, rolls, stutters, pick };
    // on when this place's own number is under the line, which rises from 0 at "start" to "most" at full Chaos
    auto on = [&] (int what, int where, float start, float most) { return chaos > start && chance (seed, what, where) < (chaos - start) / (1 - start) * most; };
    const auto old = n;                                                  // what the groove itself plays decides what may be added
    auto played = [&old] (int a, int z, auto test) { return std::any_of (old.begin(), old.end(), [&] (auto& x) { return x.tick >= a && x.tick < z && test (x.note); }); };
    for (int t = 0; t < juce::jmin (b.length, last + step); t += step)
    {
        const int where = t / step, at = where % 16, b0 = t / bar * bar, b1 = b0 + bar;
        const bool snareHere = played (t, t + step, [] (int x) { return isSnare (x) || x == nClap; }), kickHere = played (t, t + step, [] (int x) { return x == nKick; });
        if (on (hats, where, 0, .3f) && at % 4 != 0)
            for (auto& x : old) if (x.tick == t && x.note == nHat) { const int m = chaos > .6f && chance (seed, pick, where) > .6f ? 4 : chance (seed, pick, where) > .3f ? 3 : 2; for (int k = 1; k < m; ++k) add (t + k * step / m, nHat, (float) x.vel / 120 * (.65f + .35f * (float) k / (float) m)); }
        if (on (ghosts, where, .05f, .4f) && at % 4 != 0 && ! snareHere && played (b0, b1, isSnare)) add (t, nSnare, .3f);
        if (on (percs, where, .1f, .4f) && ! played (t, t + step, [] (int x) { return x >= nPerc && x < nPerc + 4; })) add (t, nPerc + (int) (chance (seed, pick, where + 1000) * 4), .6f + .25f * chance (seed, pick, where + 2000));
        if (on (kicks, where, .3f, .4f) && at % 4 >= 2 && ! kickHere && ! snareHere && played (b0, b1, [] (int x) { return x == nKick; })) add (t, nKick, .75f);
        if (on (glitches, where, .2f, .35f) && at % 2 == 0 && at != 0) add (t, nGlitch + (int) (chance (seed, pick, where + 3000) * 4), .8f);
    }
    tidy();
    for (int b0 = 0; b0 < b.length; b0 += bar)
    {
        const int which = b0 / bar, b1 = b0 + bar; if (last < b0 + bar * 3 / 4) break;
        // a beat that sticks: its first sixteenth again and again, while the kick carries on underneath
        if (on (stutters, which, .5f, .7f))
        {
            const int beat = b0 + (chance (seed, pick, which + 4000) > .5f ? 1 : 2) * 96, size = chance (seed, pick, which + 5000) > .5f ? step : step / 2; std::vector<Note> cut;
            for (auto& x : n) if (x.tick >= beat && x.tick < beat + size && x.note != nKick) cut.push_back (x);
            if (! cut.empty()) { remove ([&] (auto& x) { return x.tick >= beat && x.tick < beat + 96 && x.note != nKick; }); for (int k = 0; k < 96 / size; ++k) for (auto x : cut) { x.tick += k * size; n.push_back (x); } }
        }
        // a snare roll that climbs into the next bar
        if (on (rolls, which, .3f, which % 2 ? 1.f : .45f) && b.section != 3 && played (b0, b1, [] (int x) { return isSnare (x) || x == nClap; }))
        {
            const int size = chaos > .75f && chance (seed, pick, which + 6000) > .4f ? 96 : 48, start = b1 - size, gap = chance (seed, pick, which + 7000) > .5f ? 12 : 8;
            remove ([&] (auto& x) { return x.tick >= start && x.tick < b1 && isSnare (x.note); });
            for (int t = start; t < b1; t += gap) { const float up = (float) (t - start) / (float) size; add (t, up >= .5f ? nSnareHigh : nSnare, .55f + .4f * up); }
        }
    }
    tidy();
    return b;
}
