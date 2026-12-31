// SPDX-License-Identifier: GPL-3.0-or-later
// GuitarTests.cpp - the guitar in the plug-in: its strokes, its place in time, its keys, and files to listen to.
// That the engine is the model, sample for sample, is model/check_engine.py's to show.
#include "../../../common/tests/TestHelpers.h"

using namespace tommy_test;

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>

namespace
{
using juce::MidiMessage;
Event on (double at, int note, int velocity = 80) { return { at, MidiMessage::noteOn (1, note, juce::uint8 (velocity)) }; }
Event off (double at, int note) { return { at, MidiMessage::noteOff (1, note) }; }
Event cc (double at, int number, int value) { return { at, MidiMessage::controllerEvent (1, number, value) }; }

void ready (PluginProcessor& p, bool byString = false, double rate = 48000.0)
{
    start (p, rate);
    REQUIRE (waitForInstrument (p));
    setParam (p, "humanize", 0.0f);
    setParam (p, "guitar_keys", byString ? 1.0f : 0.0f);
    REQUIRE (waitForInstrument (p));
    render (p, 0.3, {});
}

double level (const Audio& a, double from, double to, double rate = 48000.0)
{
    double sum = 0;
    const auto i0 = size_t (from * rate), i1 = std::min (a.left.size(), size_t (to * rate));
    for (size_t i = i0; i < i1; ++i)
        sum += double (a.left[i]) * a.left[i];
    return 10.0 * std::log10 (sum / double (i1 - i0) + 1e-15);
}
} // namespace

TEST_CASE ("Guitar: a harder stroke is louder, a let-go key falls silent, the pedal holds", "[guitar]")
{
    PluginProcessor p;
    ready (p);
    const auto soft = render (p, 3.0, { on (0.0, 52, 40), off (1.0, 52) });
    const auto hard = render (p, 3.0, { on (0.0, 52, 110), off (1.0, 52) });
    INFO ("soft " << level (soft, 0.1, 0.5) << " dB, hard " << level (hard, 0.1, 0.5) << " dB, after the key " << level (hard, 2.0, 3.0) << " dB");
    CHECK (level (soft, 0.1, 0.5) > -70);
    CHECK (level (hard, 0.1, 0.5) > level (soft, 0.1, 0.5) + 6);
    CHECK (level (hard, 2.0, 3.0) < level (hard, 0.1, 0.5) - 40);

    const auto held = render (p, 3.0, { cc (0.0, 64, 127), on (0.1, 52, 110), off (1.0, 52) });
    INFO ("with the pedal down, after the key: " << level (held, 2.0, 3.0) << " dB");
    CHECK (level (held, 2.0, 3.0) > level (hard, 2.0, 3.0) + 20);
    const auto up = render (p, 2.0, { cc (0.0, 64, 0) });
    CHECK (level (up, 1.0, 2.0) < level (held, 2.0, 3.0) - 40);
}

// Controller 20 is how the strokes are played, and stays until it is sent again or all controllers are reset.
TEST_CASE ("Guitar: a palm-muted stroke starts as loud and dies fast, by controller 20", "[guitar]")
{
    PluginProcessor p;
    ready (p, true);
    const std::vector<Event> stroke { on (0.1, 0, 100), on (0.106, 22, 100), on (0.112, 42, 100) }; // E2, B2, E3: by string
    const auto open = render (p, 2.0, stroke);
    render (p, 2.0, { off (0.0, 0), off (0.0, 22), off (0.0, 42) });
    auto with = stroke;
    with.insert (with.begin(), cc (0.0, 20, 64));
    const auto muted = render (p, 2.0, with);
    render (p, 2.0, { off (0.0, 0), off (0.0, 22), off (0.0, 42) });
    const auto still = render (p, 2.0, stroke); // nothing was sent: the palm stays
    render (p, 2.0, { off (0.0, 0), off (0.0, 22), off (0.0, 42) });
    with.front() = cc (0.0, 121, 0);
    const auto reset = render (p, 2.0, with);
    render (p, 2.0, { off (0.0, 0), off (0.0, 22), off (0.0, 42) });
    with.front() = cc (0.0, 20, 64);
    render (p, 2.0, with);
    render (p, 2.0, { off (0.0, 0), off (0.0, 22), off (0.0, 42) });
    with.front() = cc (0.0, 20, 0);
    const auto back = render (p, 2.0, with);
    const double lat = p.getLatencySamples() / 48000.0;
    INFO ("the first 30 ms: open " << level (open, 0.1 + lat, 0.13 + lat) << " dB, muted " << level (muted, 0.1 + lat, 0.13 + lat) << " dB; from 0.5 to 1 s after: open "
                                    << level (open, 0.6 + lat, 1.1 + lat) << " dB, muted " << level (muted, 0.6 + lat, 1.1 + lat) << " dB, still " << level (still, 0.6 + lat, 1.1 + lat)
                                    << " dB, after a reset " << level (reset, 0.6 + lat, 1.1 + lat) << " dB, sent back " << level (back, 0.6 + lat, 1.1 + lat) << " dB");
    CHECK (std::abs (level (muted, 0.1 + lat, 0.13 + lat) - level (open, 0.1 + lat, 0.13 + lat)) < 4);
    CHECK (level (muted, 0.6 + lat, 1.1 + lat) < level (open, 0.6 + lat, 1.1 + lat) - 15);
    CHECK (level (still, 0.6 + lat, 1.1 + lat) < level (open, 0.6 + lat, 1.1 + lat) - 15);
    CHECK (std::abs (level (reset, 0.6 + lat, 1.1 + lat) - level (open, 0.6 + lat, 1.1 + lat)) < 1.5);
    CHECK (std::abs (level (back, 0.6 + lat, 1.1 + lat) - level (open, 0.6 + lat, 1.1 + lat)) < 1.5);
}

// The pick lies on the string before a note sounds, and that is heard. The plug-in tells the host how long before, so the notes
// themselves keep their places: a strum whose strings came 11 to 40 ms late, each by its own, would not be the strum that was asked for.
TEST_CASE ("Guitar: a note is let go at the latency the host is told, at any rate", "[guitar]")
{
    for (const double rate : { 48000.0, 44100.0, 96000.0 })
    {
        PluginProcessor p;
        ready (p, false, rate);
        const int latency = p.getLatencySamples();
        const auto a = render (p, 0.5, { on (0.0, 64, 100) });
        size_t first = 0;
        while (first < a.left.size() && std::abs (a.left[first]) < 0.25 * a.peak)
            ++first;
        const double touch = level (a, (latency - 0.010 * rate) / rate, (latency - 0.001 * rate) / rate, rate);
        const double note = level (a, (latency + 0.002 * rate) / rate, (latency + 0.012 * rate) / rate, rate);
        INFO (rate << " Hz: latency " << latency << " samples (" << 1000.0 * latency / rate << " ms), a quarter of the peak at sample " << first
                   << "; the touch " << touch << " dB, the note " << note << " dB");
        CHECK (latency > int (0.040 * rate));
        CHECK (double (first) >= latency - 2.0);
        CHECK (double (first) <= latency + 0.004 * rate);
        CHECK (touch > -90); // the pick is heard before the note
        CHECK (note > touch + 20);
    }
}

TEST_CASE ("Guitar by note: a chord's notes take strings of their own", "[guitar]")
{
    PluginProcessor p;
    ready (p);
    // E4 is the open first string, and F4 its first fret: together, F4 goes to the second string
    const auto a = render (p, 1.0, { on (0.0, 64, 90), on (0.0, 65, 90) });
    const double e4 = goertzel (a.left, 48000.0, 329.63), f4 = goertzel (a.left, 48000.0, 349.23);
    INFO ("E4 " << e4 << ", F4 " << f4);
    CHECK (e4 > 0.3 * f4);
    CHECK (f4 > 0.3 * e4);
    render (p, 1.0, { off (0.0, 64), off (0.0, 65) });
    // outside the guitar's notes there is nothing
    CHECK (render (p, 0.5, { on (0.0, 39, 100), on (0.0, 84, 100) }).peak < 1e-4);
}

TEST_CASE ("Guitar by string: a key is a string and a fret", "[guitar]")
{
    PluginProcessor p;
    ready (p, true);
    // key 45 is string 2 (D), fret 5: G3. As a note it would be A2
    const auto g3 = render (p, 1.0, { on (0.0, 45, 90), off (0.8, 45) });
    CHECK (goertzel (g3.left, 48000.0, 196.0) > 5.0 * goertzel (g3.left, 48000.0, 110.0));
    render (p, 0.5, {});
    // key 119 is the first string's 19th fret, B5; past it there is nothing
    const auto b5 = render (p, 1.0, { on (0.0, 119, 90), off (0.8, 119) });
    CHECK (goertzel (b5.left, 48000.0, 987.77) > 5.0 * goertzel (b5.left, 48000.0, 880.0));
    CHECK (b5.rms > 0.001);
    render (p, 0.5, {});
    CHECK (render (p, 0.5, { on (0.0, 120, 100) }).peak < 1e-4);
}

// TOMMY_OUT=<folder> Tests "[.listen]": the notes of model/compare.py, for the listening page
TEST_CASE ("Guitar: files to listen to", "[.listen]")
{
    const auto folder = outFolder();
    PluginProcessor p;
    ready (p, true);

    std::vector<Event> scale; // every string open and at the fourth fret, as the model's "skala"
    double t = 0.03;
    for (int string = 0; string < 6; ++string)
        for (const int fret : { 0, 4 })
        {
            scale.push_back (on (t, 20 * string + fret));
            scale.push_back (off (t + 1.4, 20 * string + fret));
            t += 1.5;
        }
    writeWav (folder.getChildFile ("Gitar-skala-vst3.wav"), render (p, t + 0.5, scale), 48000.0);
    render (p, 1.0, {});

    // G C D G Em C D G, down and up strokes; -1: the string is not struck. No key is let go: a string rings until its next stroke
    const std::array<std::array<int, 6>, 8> chords { { { 3, 2, 0, 0, 0, 3 }, { -1, 3, 2, 0, 1, 0 }, { -1, -1, 0, 2, 3, 2 }, { 3, 2, 0, 0, 0, 3 },
        { 0, 2, 2, 0, 0, 0 }, { -1, 3, 2, 0, 1, 0 }, { -1, -1, 0, 2, 3, 2 }, { 3, 2, 0, 0, 0, 3 } } };
    struct Stroke
    {
        double beat;
        bool down;
        int velocity;
    };
    std::vector<Event> strum;
    t = 0.0;
    for (const auto& chord : chords)
    {
        for (const Stroke stroke : { Stroke { 0, true, 100 }, { 1, true, 80 }, { 1.5, false, 60 }, { 2.5, false, 65 }, { 3, true, 85 }, { 3.5, false, 60 } })
        {
            std::vector<int> strings;
            for (int s = 0; s < 6; ++s)
                if (chord[size_t (s)] >= 0)
                    strings.push_back (s);
            if (!stroke.down)
            {
                std::reverse (strings.begin(), strings.end());
                strings.resize (std::min<size_t> (strings.size(), 4));
            }
            for (size_t i = 0; i < strings.size(); ++i)
                strum.push_back (on (t + stroke.beat * 0.6 + double (i) * (stroke.down ? 0.012 : 0.008), 20 * strings[i] + chord[size_t (strings[i])], stroke.velocity));
        }
        t += 4 * 0.6;
    }
    writeWav (folder.getChildFile ("Gitar-strumming-vst3.wav"), render (p, t + 2.0, strum), 48000.0);
    render (p, 1.0, { { 0.0, MidiMessage::allNotesOff (1) } });
}
