// SPDX-FileCopyrightText: 2026 Dāvis (graavis)
// SPDX-License-Identifier: AGPL-3.0-only
// "New version available": asks GitHub for the newest release at most once a day, on its own thread.
// Off, with no network and no files touched, while KONFEKTE_UPDATE_REPO is empty (see CMakeLists.txt).
// The same checker as in Kauns. The switch is in Konfekte's settings.
// It only ever shows a notice and opens the release page. It never downloads or installs anything.
#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
#include <functional>
#include <optional>

#ifndef KONFEKTE_UPDATE_REPO
 #define KONFEKTE_UPDATE_REPO ""
#endif

#ifndef KONFEKTE_VERSION
 #ifdef JucePlugin_VersionString
  #define KONFEKTE_VERSION JucePlugin_VersionString
 #else
  #define KONFEKTE_VERSION "0.0"
 #endif
#endif

namespace updates {

struct Version {
    int part[4] {}; juce::String text;      // text is the clean number, without a leading v
    static std::optional<Version> parse(juce::String s) {
        s = s.trim(); if (s.startsWithIgnoreCase("v")) s = s.substring(1);
        if (s.isEmpty() || ! s.containsOnly("0123456789.")) return {};
        juce::StringArray p; p.addTokens(s, ".", ""); if (p.size() < 2 || p.size() > 4) return {};
        Version v; for (int i = 0; i < p.size(); ++i) { if (p[i].isEmpty() || p[i].length() > 5) return {}; v.part[i] = p[i].getIntValue(); }
        v.text = s; return v;
    }
    bool newerThan(const Version& o) const { for (int i = 0; i < 4; ++i) if (part[i] != o.part[i]) return part[i] > o.part[i]; return false; }
};
inline bool newer(const juce::String& a, const juce::String& b) {      // an unreadable b counts as oldest
    const auto x = Version::parse(a), y = Version::parse(b); return x && (! y || x->newerThan(*y));
}
struct Release { juce::String tag, version; };
inline std::optional<Release> parseRelease(const juce::String& body) {
    juce::var v; if (juce::JSON::parse(body, v).failed()) return {};
    auto* o = v.getDynamicObject(); if (o == nullptr) return {};
    for (auto* flag : { "draft", "prerelease" }) if (! o->getProperty(flag).isBool() || (bool) o->getProperty(flag)) return {};
    if (! o->getProperty("tag_name").isString()) return {};
    const auto tag = o->getProperty("tag_name").toString(); const auto n = Version::parse(tag); if (! n) return {};
    return Release { tag.trim(), n->text };
}
inline bool validRepo(const juce::String& r) {
    const auto owner = r.upToFirstOccurrenceOf("/", false, false), name = r.fromFirstOccurrenceOf("/", false, false);
    const char* ok = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.";
    return owner.isNotEmpty() && name.isNotEmpty() && owner.containsOnly(ok) && name.containsOnly(ok) && ! name.startsWithChar('.');
}
constexpr juce::int64 day = 24 * 60 * 60 * 1000;
inline bool due(juce::int64 last, juce::int64 now) { return last <= 0 || now - last >= day || last > now + 60000; }   // a clock set back must not stop checks for good

struct Config {
    juce::String repo { KONFEKTE_UPDATE_REPO }, current { KONFEKTE_VERSION }, api { "https://api.github.com" };
    juce::File settings { juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                         #if JUCE_MAC
                          .getChildFile("Application Support")
                         #endif
                          .getChildFile("Konfekte").getChildFile("updates.json") };
    int timeoutMs = 5000;
    juce::String fake { juce::SystemStats::getEnvironmentVariable("KONFEKTE_FAKE_UPDATE", {}) };   // for developers: shows this version, no network
    std::function<juce::int64()> now = [] { return juce::Time::currentTimeMillis(); };
    std::function<void(const juce::String&)> open = [](const juce::String& url) { juce::URL(url).launchInDefaultBrowser(); };
};

class Checker : private juce::Thread {
public:
    explicit Checker(Config c = {}) : Thread("Konfekte updates"), cfg(std::move(c)) {
        if (Version::parse(cfg.fake)) { known = { cfg.fake, Version::parse(cfg.fake)->text }; ++change; }
        else if ((active = validRepo(cfg.repo))) off = load().off;
    }
    ~Checker() override {
        signalThreadShouldExit();
        { const juce::ScopedLock l(streamLock); if (stream != nullptr) stream->cancel(); }
        notify(); stopThread(-1);          // the request was cancelled, so this returns at once
    }
    // Called when a window opens. Returns immediately.
    void windowOpened() { if (! active || off) return; wanted = true; if (! isThreadRunning()) startThread(Priority::background); notify(); }

    juce::String notice() const {          // the version to announce, or empty
        const juce::ScopedLock l(lock);
        return ! off && newer(known.version, cfg.current) && newer(known.version, dismissed) ? known.version : juce::String();
    }
    void dismiss() {
        { const juce::ScopedLock l(lock); dismissed = known.version; }
        ++change; if (active) { saveDismissed = true; notify(); }
    }
    bool available() const { return active; }      // false while there is no repository to ask
    bool enabled() const { return ! off; }
    void setEnabled(bool on) { if (! active) return; off = ! on; saveOff = true; ++change; if (on) wanted = true; if (! isThreadRunning()) startThread(Priority::background); notify(); }
    juce::String page() const {            // built here from the configured repository, never taken from the answer
        const juce::ScopedLock l(lock); return validRepo(cfg.repo) && known.tag.isNotEmpty() ? "https://github.com/" + cfg.repo + "/releases/tag/" + known.tag : juce::String();
    }
    void openPage() const { const auto p = page(); if (p.isNotEmpty()) cfg.open(p); }
    std::atomic<int> change { 0 }, requests { 0 }, rounds { 0 };

private:
    struct Stored { juce::int64 last = 0; Release latest; juce::String dismissed; bool off = false; };
    Stored load() const {
        Stored s; const auto v = juce::JSON::parse(cfg.settings.loadFileAsString());
        s.last = (juce::int64) v.getProperty("lastCheck", 0); s.latest = { v.getProperty("tag", "").toString(), {} }; s.dismissed = v.getProperty("dismissed", "").toString(); s.off = (bool) v.getProperty("off", false);
        if (auto n = Version::parse(s.latest.tag)) s.latest.version = n->text; else s.latest = {};
        return s;
    }
    // read, change, write as one step across every host on this computer
    bool edit(const std::function<bool(Stored&)>& f) {
        juce::InterProcessLock ipc("KonfekteUpdates"); if (! ipc.enter(2000)) return false;
        auto s = load(); bool ok = false;
        if (f(s)) {
            juce::DynamicObject::Ptr o(new juce::DynamicObject()); o->setProperty("lastCheck", s.last); o->setProperty("tag", s.latest.tag); o->setProperty("dismissed", s.dismissed); o->setProperty("off", s.off);
            ok = cfg.settings.getParentDirectory().createDirectory().wasOk() && cfg.settings.replaceWithText(juce::JSON::toString(juce::var(o.get())));
        }
        ipc.exit(); publish(s); return ok;
    }
    void publish(const Stored& s) {
        const juce::ScopedLock l(lock); if (newer(s.latest.version, known.version)) known = s.latest;
        if (newer(s.dismissed, dismissed)) dismissed = s.dismissed; ++change;
    }
    void writeDismissed() { if (saveDismissed.exchange(false)) { juce::String d; { const juce::ScopedLock l(lock); d = dismissed; } edit([&](Stored& s) { if (! newer(d, s.dismissed)) return false; s.dismissed = d; return true; }); } }
    void writeOff() { if (saveOff.exchange(false)) { const bool o = off; edit([o](Stored& s) { if (s.off == o) return false; s.off = o; return true; }); } }
    void run() override {
        while (! threadShouldExit()) {
            writeOff(); writeDismissed();
            if (wanted.exchange(false)) {
                // the time is written first: one try a day, also when it fails. If it can't be written, don't ask at all.
                if (edit([this](Stored& s) { if (s.off || ! due(s.last, cfg.now())) return false; s.last = cfg.now(); return true; }) && ! threadShouldExit())
                    if (auto r = parseRelease(fetch())) edit([&](Stored& s) { s.latest = *r; return true; });
                ++rounds;
            }
            if (! wanted && ! saveDismissed && ! saveOff) wait(-1);
        }
        writeOff(); writeDismissed();
    }
    juce::String fetch() {
        const auto product = "Konfekte/" + cfg.current;
        juce::WebInputStream web(juce::URL(cfg.api + "/repos/" + cfg.repo + "/releases/latest"), false);
        web.withExtraHeaders("User-Agent: " + product + "\r\nAccept: application/vnd.github+json\r\nAccept-Language: en").withConnectionTimeout(cfg.timeoutMs).withNumRedirectsToFollow(3);
        { const juce::ScopedLock l(streamLock); if (threadShouldExit()) return {}; stream = &web; }
        const juce::ScopeGuard done { [this] { const juce::ScopedLock l(streamLock); stream = nullptr; } };
        ++requests; const auto end = juce::Time::getMillisecondCounterHiRes() + 2 * cfg.timeoutMs;
        if (! web.connect(nullptr) || web.getStatusCode() != 200) return {};
        juce::MemoryOutputStream out; char buf[8192];
        for (;;) {
            if (threadShouldExit() || juce::Time::getMillisecondCounterHiRes() > end || out.getDataSize() > 1 << 20) return {};
            const int n = web.read(buf, sizeof buf); if (n < 0) return {}; if (n == 0) break; out.write(buf, (size_t) n);
        }
        return out.toUTF8();
    }
    Config cfg; bool active = false; Release known; juce::String dismissed; juce::CriticalSection lock, streamLock;
    juce::WebInputStream* stream = nullptr; std::atomic<bool> wanted { false }, saveDismissed { false }, saveOff { false }, off { false };
};

} // namespace updates
