// SPDX-License-Identifier: GPL-3.0-or-later
// render.cpp - plays the engine into a file, for model/check_engine.py and for listening
//
//   render noise <file>                    the noise the touches are cut from, as 64-bit floats
//   render play <file> <frames> <events>   <events>: a text file, one line each, at a sample from the start:
//                                            on <sample> <string> <fret> <velocity>
//                                            off <sample> <string> <fret>
//                                            mute <sample> <string> <fret> <velocity> <amount>   a palm-muted note
//                                          writes <frames> samples as 32-bit floats
//   render palm <count>                    the palm's amount for that many strokes, one a line
//   render cost <seconds>                  six strings struck again and again: the share of real time it takes
#include "guitar.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace
{
struct Event
{
    long long at;
    bool on;
    int string, fret, velocity;
    double mute;
};

int fail (const char* what)
{
    std::fprintf (stderr, "%s\n", what);
    return 1;
}
} // namespace

int main (int argc, char** argv)
{
    using wacoustic::Guitar;
    const std::string what = argc > 1 ? argv[1] : "";
    if (what == "noise" && argc == 3)
    {
        Guitar guitar;
        std::ofstream out (argv[2], std::ios::binary);
        out.write (reinterpret_cast<const char*> (guitar.noise().data()), std::streamsize (guitar.noise().size() * sizeof (double)));
        return out ? 0 : fail ("could not write");
    }
    if (what == "play" && argc == 5)
    {
        const long long frames = std::atoll (argv[3]);
        std::vector<Event> events;
        std::ifstream in (argv[4]);
        for (std::string kind; in >> kind;)
        {
            Event e { 0, kind == "on" || kind == "mute", 0, 0, 0, 0.0 };
            in >> e.at >> e.string >> e.fret;
            if (e.on)
                in >> e.velocity;
            if (kind == "mute")
                in >> e.mute;
            if (!in || (kind != "on" && kind != "off" && kind != "mute"))
                return fail ("bad events file");
            events.push_back (e);
        }
        std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.at < b.at; });
        Guitar guitar;
        std::vector<float> sound (static_cast<size_t> (frames), 0.0f);
        size_t next = 0;
        for (long long at = 0; at < frames;)
        {
            for (; next < events.size() && events[next].at <= at; ++next)
            {
                const auto& e = events[next];
                if (e.on)
                    guitar.noteOn (e.string, e.fret, e.velocity, e.mute);
                else
                    guitar.noteOff (e.string, e.fret);
            }
            // up to the next event, in blocks of uneven sizes as a host gives them
            long long n = std::min<long long> (frames - at, 1 + (at * 7919) % 500);
            if (next < events.size())
                n = std::min (n, events[next].at - at);
            guitar.process (sound.data() + at, int (n));
            at += n;
        }
        std::ofstream out (argv[2], std::ios::binary);
        out.write (reinterpret_cast<const char*> (sound.data()), std::streamsize (sound.size() * sizeof (float)));
        return out ? 0 : fail ("could not write");
    }
    if (what == "palm" && argc == 3)
    {
        Guitar guitar;
        for (int i = 0, count = std::atoi (argv[2]); i < count; ++i)
            std::printf ("%.17g\n", guitar.palm());
        return 0;
    }
    if (what == "cost" && argc == 3)
    {
        const double seconds = std::atof (argv[2]);
        Guitar guitar;
        std::vector<float> block (256);
        const long long frames = static_cast<long long> (seconds * Guitar::kRate);
        const auto start = std::chrono::steady_clock::now();
        double worst = 0.0;
        for (long long at = 0; at < frames; at += 256)
        {
            if (at % 24000 < 256) // a full strum twice a second, on the lowest frets: the most partials
                for (int string = 0; string < Guitar::kStrings; ++string)
                    guitar.noteOn (string, int ((at / 24000) % 3), 100);
            const auto t0 = std::chrono::steady_clock::now();
            guitar.process (block.data(), 256);
            worst = std::max (worst, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (256 / Guitar::kRate));
        }
        const double spent = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();
        std::printf ("share of real time: %.2f %% on average, %.2f %% in the worst block of 256\n", 100 * spent / seconds, 100 * worst);
        return 0;
    }
    return fail ("render noise <file> | render play <file> <frames> <events file> | render palm <count> | render cost <seconds>");
}
