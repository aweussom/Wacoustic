// SPDX-License-Identifier: GPL-3.0-or-later
// guitar.hpp - the steel-string guitar of model/guitar.py for real time: the same notes, sample for sample
// (model/check_engine.py compares the two)
//
// Nothing but the standard library. Not thread-safe: one thread calls noteOn, noteOff and process.
#pragma once

#include <memory>
#include <vector>

namespace wacoustic
{
// what a player may turn; as made, the guitar is the model as fitted
struct Voicing
{
    double pick = 1.0;  // the pick's touch before the note, times the measured level
    double body = 1.0;  // the body's own ringing, times the measured
    double decay = 1.0; // how long the strings ring, times the measured
    double tone = 0.0;  // -1 to 1: darker or brighter, as a softer or harder stroke sounds, at the same level
};

class Guitar
{
public:
    static constexpr double kRate = 48000.0; // the only rate: the model's figures are for it
    static constexpr int kStrings = 6;       // 0 the low E
    static constexpr int kFrets = 20;        // 0 the open string, up to 19
    // Samples from noteOn() to the note being let go, the same for every note. The pick lies on the string before a note
    // sounds, for 11 to 40 ms, and that touch is heard: it lies inside this time, so that the notes themselves keep their
    // places. A host is told this as the plug-in's latency.
    static constexpr int kLead = 1920;

    explicit Guitar (const Voicing& voicing = {}); // allocates
    ~Guitar();

    void reset(); // silence; the next note is the first again
    // real time, no allocation
    // The pick's touch stops what the string was sounding. mute: how much of the palm lies on the string at the bridge, 0 none
    // (an open stroke) and 1 a palm mute as the model has it.
    void noteOn (int string, int fret, int velocity, double mute = 0.0);
    // A hand does not mute the same at every stroke: the palm's amount for the next stroke's notes, about 1. Once a stroke.
    double palm();
    void noteOff (int string, int fret);              // the hand stops the string
    void process (float* out, int frames);            // mono, overwritten
    int sounding() const;                             // notes that sound or wait for their touch

    const std::vector<double>& noise() const; // what the touches are cut from (tests)

private:
    struct State;
    std::unique_ptr<State> s_;
};
} // namespace wacoustic
