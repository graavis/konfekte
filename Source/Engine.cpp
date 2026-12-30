#include "Engine.h"

using juce::jlimit; using juce::jmax; using juce::jmin;

// ---------- filters (RBJ cookbook) ----------
void Engine::Biquad::low (double f, double q, double rate)
{
    const double w = juce::MathConstants<double>::twoPi * jmin (f, rate * .45) / rate, c = std::cos (w), a = std::sin (w) / (2 * q), n = 1 / (1 + a);
    b0 = b2 = (float) ((1 - c) / 2 * n); b1 = (float) ((1 - c) * n); a1 = (float) (-2 * c * n); a2 = (float) ((1 - a) * n);
}
void Engine::Biquad::shelf (bool high, double f, double dB, double rate)
{
    const double A = std::pow (10., dB / 40), w = juce::MathConstants<double>::twoPi * f / rate, c = high ? -std::cos (w) : std::cos (w), a = std::sin (w) * std::sqrt (.5), s = 2 * std::sqrt (A) * a, n = 1 / ((A + 1) + (A - 1) * c + s), m = high ? -1 : 1;
    b0 = (float) (A * ((A + 1) - (A - 1) * c + s) * n); b1 = (float) (m * 2 * A * ((A - 1) - (A + 1) * c) * n); b2 = (float) (A * ((A + 1) - (A - 1) * c - s) * n);
    a1 = (float) (m * -2 * ((A - 1) + (A + 1) * c) * n); a2 = (float) (((A + 1) + (A - 1) * c - s) * n);
}

// ---------- set-up ----------
void Engine::prepare (double rate)
{
    sr = rate;
    // The room: a short, bright cloud of noise.
    const int n = (int) (sr * 1.3);
    juce::AudioBuffer<float> ir (2, n); juce::Random r (7); double power = 0;
    const float k = 1.f - std::exp (-juce::MathConstants<float>::twoPi * 500.f / (float) sr);
    for (int c = 0; c < 2; ++c)
    {
        float low = 0;
        for (int i = 0; i < n; ++i) { const float x = r.nextFloat() * 2 - 1; low += (x - low) * k; const float t = (float) i / (float) n, v = (x - low) * std::exp (-5.5f * t) * (1 - t); ir.setSample (c, i, v); power += v * v * .5; }
    }
    ir.applyGain ((float) (.5 / std::sqrt (power)));
    reverb.loadImpulseResponse (std::move (ir), sr, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
    reverb.prepare ({ sr, (juce::uint32) chunk, 2 });
    send.setSize (2, chunk); wet.setSize (2, chunk);
    reset();
}

void Engine::reset()
{
    for (auto& v : voices) v.s = nullptr;
    numPending = 0; now = 0; space = 0; duck = 1; kicked = false; reverbTail = 0;
    for (auto& c : channels) c = {};
    for (auto& s : strips) s = {};
    reverb.reset();
}

void Engine::swapBank (std::shared_ptr<const Bank>& b)
{
    for (auto& v : voices) v.s = nullptr;
    bank.swap (b);
}

bool Engine::silent() const
{
    if (block != nullptr || numPending > 0 || reverbTail > 0) return false;
    for (auto& v : voices) if (v.s != nullptr) return false;
    return true;
}

void Engine::play (const Block* b, double startTick, bool loop)
{
    block = b; looping = loop; tick = startTick; nextNote = 0;
    if (b != nullptr) while (nextNote < b->notes.size() && b->notes[nextNote].tick < startTick) ++nextNote;
}

void Engine::change (const Block* b)
{
    if (block == nullptr || b == nullptr) return;
    block = b; nextNote = 0; while (nextNote < b->notes.size() && b->notes[nextNote].tick < tick) ++nextNote;
}

// ---------- hits ----------
void Engine::hit (int slot, float vel, int delay)
{
    if (numPending < (int) pending.size()) pending[(size_t) numPending++] = { now + delay, slot, vel, false, true };
}

void Engine::start (const Pending& p, int offset, const EngineSettings& set)
{
    if (bank == nullptr) return;
    const int d = slotDrum[p.slot]; const auto& q = set.drum[(size_t) d];
    const auto& list = bank->kits[(size_t) q.kit][(size_t) p.slot];
    if (list.empty()) return;
    const float alive = set.fx[fxAlive];
    const Sample* s = list[(size_t) (takes[(size_t) p.slot]++ % (int) list.size())].get();

    // A drum cuts its own tail, so rolls stay sharp. Toms, cymbals and percussion ring on, and in the break each drum is its own.
    const bool rings = d == tom || d == cym || d == perc;
    for (auto& x : voices)
        if (x.s != nullptr && ((! rings && x.drum == d && (d != breaks || x.slot == p.slot)) || (p.slot == sBreakHat && x.slot == sBreakOpen) || (p.slot == sHat && x.slot == sOpen && set.hatChoke))) x.choked = true;
    Voice* v = &voices[0];                                        // a free voice, or the oldest
    for (auto& x : voices) { if (x.s == nullptr) { v = &x; break; } if (x.age > v->age) v = &x; }

    const auto secs = [this] (double t) { return (int) (t * sr); };
    const auto fall = [this] (double tau) { return (float) std::exp (-1. / (tau * sr)); };
    const double rate = s->rate / sr * std::pow (2., (q.pitch + set.fx[fxNightcore] * 7. + (p.slot == sSnareHigh ? 5. : 0.) + rnd() * 14. * q.drunk) / 12.);
    const double size = (q.back ? s->loudEnd : s->audio.getNumSamples()) / s->rate;
    *v = {};
    v->s = s; v->drum = d; v->slot = p.slot; v->back = q.back; v->rate = rate; v->delay = offset;
    v->end = q.back ? s->loudEnd : s->audio.getNumSamples();
    v->dive = q.dive > 0 ? (float) std::pow (2., -q.dive * 2. / (.35 * sr)) : 0;
    v->gain = std::pow (p.vel, q.dyn * 2) * (1 + rnd() * .5f * alive);
    const double soft = q.att * q.att * .12;
    v->attack = secs (soft);
    const float cut = set.fx[fxChop];
    v->cutAt = v->lenAt = std::numeric_limits<int>::max();
    if (cut > 0) { const double h = .02 + .12 * (1 - cut); v->cutAt = secs (h); v->cutK = fall (h); }
    if (q.len < 1) { const double z = q.len * q.len * jmin (size, 2.7); v->lenAt = secs (jmax (soft, .01 + z * .8)); v->lenK = fall (.012 + z * .12); }

    if (! p.again)
    {
        const int repeats = juce::roundToInt (q.stutter);
        float vel = p.vel;
        for (int r = 1; r <= repeats && numPending < (int) pending.size(); ++r) { vel *= .82f; pending[(size_t) numPending++] = { now + offset + (juce::int64) (r * .065 * sr), p.slot, vel, true, false }; }
        ++hits[(size_t) d];
    }
    if (d == kick) { kicked = true; kickAt = offset; }
}

void Engine::renderVoice (Voice& v, float* l, float* r, int n)
{
    const auto& a = v.s->audio; const float* L = a.getReadPointer (0); const float* R = a.getReadPointer (a.getNumChannels() - 1);
    const int len = a.getNumSamples();
    const float choke = (float) std::exp (-1. / (.0008 * sr));
    const int diveEnd = (int) (.35 * sr);
    const auto at = [len] (const float* p, double pos)            // four-point Hermite
    {
        const int i = (int) std::floor (pos); const float t = (float) (pos - i);
        const auto g = [p, len] (int j) { return j < 0 || j >= len ? 0.f : p[j]; };
        const float y0 = g (i - 1), y1 = g (i), y2 = g (i + 1), y3 = g (i + 2);
        const float c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    };
    for (int i = v.delay; i < n; ++i)
    {
        if (v.pos >= v.end) { v.s = nullptr; return; }
        float g = v.gain * v.env;
        if (v.age < v.attack) g *= (float) v.age / (float) v.attack;
        else if (v.back && v.age < 64) g *= (float) v.age / 64.f;
        const double pos = v.back ? v.end - 1 - v.pos : v.pos;
        l[i] += g * at (L, pos); r[i] += g * (L == R ? at (L, pos) : at (R, pos));
        v.pos += v.rate;
        if (v.dive > 0 && v.age < diveEnd) v.rate *= v.dive;
        if (v.age >= v.cutAt) v.env *= v.cutK;
        if (v.age >= v.lenAt) v.env *= v.lenK;
        if (v.choked) v.env *= choke;
        ++v.age;
    }
    v.delay = 0;
    if (v.env < 1e-4f) v.s = nullptr;
}

// ---------- the master effects on one output ----------
void Engine::processStrip (Strip& s, float* l, float* r, int n, const EngineSettings& set, bool effects)
{
    constexpr float base = .4f;                                   // brings the sounds to the level the bus was tuned at
    if (! effects) { for (int i = 0; i < n; ++i) { l[i] *= base; r[i] *= base; } return; }
    const float extra = (set.fx[fxLoud] - loudDef) * 24, driveTo = base * std::pow (10.f, extra * .05f), out = .9f * std::pow (10.f, -extra * .012f);
    if (s.fresh) { s.drive = driveTo; s.shine = set.fx[fxSparkle]; s.fresh = false; }
    const float ease = 1 - (float) std::exp (-1. / (.02 * sr)), att = 1 - (float) std::exp (-1. / (.006 * sr)), rel = 1 - (float) std::exp (-1. / (.07 * sr));
    s.shine += (set.fx[fxSparkle] - s.shine) * jmin (1.f, ease * (float) n);
    s.hi.shelf (true, jmin (6000., sr * .4), s.shine * 5, sr);
    constexpr float T = -20, knee = 8, slope = 1.f / 4 - 1, makeup = 7;
    const auto reduce = [=] (float dB) { const float o = dB - T; return o <= 0 ? 0.f : o < knee ? slope * o * o / (2 * knee) : slope * (o - knee / 2); };
    const float crush = set.fx[fxCrush], every = (float) (sr / 44100.) * (1 + crush * crush * 13), levels = std::pow (2.f, 10 - crush * 6), top = std::tanh (2.2f);
    for (int i = 0; i < n; ++i)
    {
        s.drive += (driveTo - s.drive) * ease;
        float x = l[i] * s.drive, y = r[i] * s.drive;
        if (crush > .001f)                                        // fewer samples, fewer steps
        {
            if ((s.hold += 1) >= every) { s.hold -= every; s.held[0] = std::round (x * levels) / levels; s.held[1] = std::round (y * levels) / levels; }
            const float w = jmin (1.f, crush * 8); x += (s.held[0] - x) * w; y += (s.held[1] - y) * w;
        }
        const float peak = jmax (std::abs (x), std::abs (y)), to = peak > 1e-5f ? reduce (20 * std::log10 (peak)) : 0.f;
        s.reduction += (to - s.reduction) * (to < s.reduction ? att : rel);
        const float g = std::pow (10.f, (s.reduction + makeup) * .05f);
        l[i] = std::tanh (2.2f * s.hi.run (0, x * g)) / top * out; r[i] = std::tanh (2.2f * s.hi.run (1, y * g)) / top * out;
    }
}

// ---------- one block of audio ----------
void Engine::process (float* const* out, int total, const EngineSettings& set, double ticksPerSample, int latency)
{
    const auto pairOf = [&] (int p) { return out[p * 2] != nullptr ? p : 0; };
    const float alive = set.fx[fxAlive];
    const auto shift = [&] (int slot) { return latency + (int) ((set.drum[(size_t) slotDrum[slot]].time + random.nextFloat() * 16 * alive) * .001 * sr); };
    for (int c = 0; c < numPairs * 2; ++c) if (out[c] != nullptr) juce::FloatVectorOperations::clear (out[c], total);
    for (int i = 0; i < numPending; ++i)                          // what hit() handed over gets its drum's own timing
        if (auto& p = pending[(size_t) i]; p.raw) { p.raw = false; p.time = jmax (now, p.time + shift (p.slot)); }

    std::array<float, chunk> dl, dr, bl[numPairs], br[numPairs];
    for (int pos = 0; pos < total; pos += chunk)
    {
        const int n = jmin (chunk, total - pos);

        if (block != nullptr)                                     // the groove player
        {
            const double end = tick + n * ticksPerSample;
            while (nextNote < block->notes.size() && block->notes[nextNote].tick < end)
            {
                const auto& e = block->notes[nextNote++]; const int slot = slotForNote (e.note);
                if (slot >= 0 && numPending < (int) pending.size())
                    pending[(size_t) numPending++] = { jmax (now, now + (juce::int64) (jmax (0., e.tick - tick) / ticksPerSample) + shift (slot)), slot, e.vel / 127.f, false, false };
            }
            tick = end;
            if (tick >= block->length) { if (looping) { tick -= block->length; nextNote = 0; } else block = nullptr; }
        }
        for (int i = 0; i < numPending;)                          // start what is due
        {
            const auto p = pending[(size_t) i];
            if (p.time < now + n) { pending[(size_t) i] = pending[(size_t) --numPending]; start (p, (int) std::max<juce::int64> (0, p.time - now), set); }
            else ++i;
        }

        // the drums, each through its own channel
        bool used[numPairs] {}; bool sending = false;
        send.clear(); auto* sendL = send.getWritePointer (0); auto* sendR = send.getWritePointer (1);
        const float glide = 1 - (float) std::exp (-n / (.012 * sr)), k = 1 - (float) std::exp (-1. / (.008 * sr));
        const float spaceFrom = space; space += (set.fx[fxSpace] * set.fx[fxSpace] * .9f - space) * glide;
        const float spaceStep = (space - spaceFrom) / (float) n;
        std::array<float, chunk> ducked;                          // Pump: the kick pushes everything else down
        {
            const float back = 1 - (float) std::exp (-1. / (.09 * sr)), down = 1 - (float) std::exp (-1. / (.002 * sr)), floor = 1 - set.fx[fxPump] * .92f;
            for (int i = 0; i < n; ++i) { if (kicked && i >= kickAt) { kicked = false; hold = (int) (.03 * sr); } if (hold > 0) { --hold; duck += (floor - duck) * down; } else duck += (1 - duck) * back; ducked[(size_t) i] = duck; }
        }
        static constexpr float place[numDrums] = { 0, 0, .1f, .25f, .2f, -.15f, -.25f, 0, 0, 0 };           // where each drum sits before its own Pan
        for (int d = 0; d < numDrums; ++d)
        {
            auto& c = channels[(size_t) d]; const auto& q = set.drum[(size_t) d];
            dl.fill (0); dr.fill (0); bool active = false;
            for (auto& v : voices) if (v.s != nullptr && v.drum == d) { renderVoice (v, dl.data(), dr.data(), n); active = true; }
            const bool wasQuiet = c.quiet > sr * .3;
            c.quiet = active ? 0 : jmin (1 << 24, c.quiet + n);
            const float quarter = juce::MathConstants<float>::pi / 4, where = jlimit (-1.f, 1.f, place[d] + q.pan);
            const float gainTo = (q.vol / .7f) * (q.vol / .7f), revTo = q.rev * q.rev * .9f, leftTo = std::cos ((where + 1) * quarter) * 1.4142f, rightTo = std::sin ((where + 1) * quarter) * 1.4142f;
            if (wasQuiet) { c.gain = gainTo; c.left = leftTo; c.right = rightTo; c.rev = revTo; c.tone = q.tone; c.body = q.body; c.lp.clear(); c.hi.clear(); c.lo.clear(); }
            if (c.quiet > sr * .3) continue;
            c.tone += (q.tone - c.tone) * glide; c.body += (q.body - c.body) * glide;
            const bool lp = c.tone < -.002f, hi = c.tone > .002f, lo = std::abs (c.body) > .002f;
            if (lp) c.lp.low (20000 * std::pow (.03, (double) -c.tone), 1.1, sr);
            if (hi) c.hi.shelf (true, 5000, c.tone * 14, sr);
            if (lo) c.lo.shelf (false, 180, c.body * 12, sr);
            const float steps = q.crush > 0 ? std::round (22 - q.crush * 19) : 0;
            const auto crunch = [steps] (float x) { const float a = std::round (std::sqrt (jmin (1.f, std::abs (x))) * steps) / steps; return x < 0 ? -a * a : a * a; };
            const auto pair = (size_t) pairOf (q.pair);
            if (! used[pair]) { used[pair] = true; bl[pair].fill (0); br[pair].fill (0); }
            for (int i = 0; i < n; ++i)
            {
                const auto j = (size_t) i;
                c.gain += (gainTo - c.gain) * k; c.left += (leftTo - c.left) * k; c.right += (rightTo - c.right) * k; c.rev += (revTo - c.rev) * k;
                float x = dl[j], y = dr[j];
                if (d == breaks) { x = .331f * std::tanh (1.77f * x); y = .331f * std::tanh (1.77f * y); }                   // the break is squashed together first
                x *= c.gain; y *= c.gain;
                if (steps > 0) { x = crunch (x); y = crunch (y); }
                if (lp) { x = c.lp.run (0, x); y = c.lp.run (1, y); }
                if (hi) { x = c.hi.run (0, x); y = c.hi.run (1, y); }
                if (lo) { x = c.lo.run (0, x); y = c.lo.run (1, y); }
                const float g = d == kick ? 1.f : ducked[j];
                x *= c.left * g; y *= c.right * g;
                bl[pair][j] += x; br[pair][j] += y;
                const float s = c.rev + (d == kick ? .25f : 1.f) * (spaceFrom + spaceStep * (float) i);
                sendL[i] += x * s; sendR[i] += y * s;
            }
            if (c.rev > 1e-5f || space > 1e-5f) sending = true;
        }

        const auto verbPair = (size_t) pairOf (set.verbPair);
        if (sending) reverbTail = (int) (sr * 1.4);
        if (reverbTail > 0)
        {
            reverbTail -= n;
            juce::dsp::AudioBlock<float> in (send), o (wet);
            auto a = in.getSubBlock (0, (size_t) n), b = o.getSubBlock (0, (size_t) n);
            reverb.process (juce::dsp::ProcessContextNonReplacing<float> (a, b));
            if (! used[verbPair]) { bl[verbPair].fill (0); br[verbPair].fill (0); used[verbPair] = true; }
            for (int i = 0; i < n; ++i) { bl[verbPair][(size_t) i] += wet.getSample (0, i) * ducked[(size_t) i]; br[verbPair][(size_t) i] += wet.getSample (1, i) * ducked[(size_t) i]; }
            if (reverbTail <= 0) reverb.reset();
        }
        // the master effects, once per output so the drums stay apart
        for (size_t p = 0; p < numPairs; ++p)
        {
            if (out[p * 2] == nullptr) continue;
            auto& s = strips[p]; s.quiet = used[p] ? 0 : jmin (1 << 24, s.quiet + n);
            if (s.quiet > sr) { s = {}; continue; }
            if (! used[p]) { bl[p].fill (0); br[p].fill (0); }
            processStrip (s, bl[p].data(), br[p].data(), n, set, ! set.clean);
            for (int i = 0; i < n; ++i) { out[p * 2][pos + i] = bl[p][(size_t) i]; out[p * 2 + 1][pos + i] = br[p][(size_t) i]; }
        }
        now += n;
    }
}
