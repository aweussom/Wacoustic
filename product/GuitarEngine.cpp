// SPDX-License-Identifier: GPL-3.0-or-later
// GuitarEngine.cpp - the guitar (engine/guitar.hpp) behind the shell's SoundEngine: which string and fret a key is
#include <sound_engine.h>

#include "guitar.hpp"

#include <algorithm>
#include <cmath>

namespace tw::engines
{
namespace
{
    using wacoustic::Guitar;
    constexpr int kOpen[Guitar::kStrings] { 40, 45, 50, 55, 59, 64 }; // E2 A2 D3 G3 B3 E4

    class GuitarEngine final : public SoundEngine
    {
    public:
        GuitarEngine (const wacoustic::Voicing& voicing, bool byString, double trimDb)
            : guitar_ (voicing), byString_ (byString), gain_ (float (std::pow (10.0, trimDb / 20.0)))
        {
            std::fill (std::begin (key_), std::end (key_), -1);
        }

        // the model is made for one rate; the shell's resampler brings it to any other
        double rateFor (double) const override { return Guitar::kRate; }
        void prepare (double) override
        {
            guitar_.reset();
            std::fill (std::begin (key_), std::end (key_), -1);
            pedal_ = false;
        }

        void noteOn (int, int note, int velocity) override
        {
            const int string = stringFor (note);
            if (string < 0)
                return;
            key_[string] = note;
            down_[string] = true;
            guitar_.noteOn (string, fretOf (string, note), velocity);
        }

        void noteOff (int, int note) override
        {
            for (int string = 0; string < Guitar::kStrings; ++string)
                if (key_[string] == note && down_[string])
                {
                    down_[string] = false;
                    if (!pedal_)
                        letGo (string);
                }
        }

        void controller (int cc, int value) override
        {
            if (cc != 64)
                return;
            pedal_ = value >= 64;
            if (!pedal_)
                for (int string = 0; string < Guitar::kStrings; ++string)
                    if (key_[string] >= 0 && !down_[string])
                        letGo (string);
        }

        void allNotesOff() override
        {
            for (int string = 0; string < Guitar::kStrings; ++string)
                if (key_[string] >= 0)
                {
                    down_[string] = false;
                    letGo (string);
                }
        }

        void process (float* left, float* right, int frames) override
        {
            guitar_.process (left, frames);
            for (int i = 0; i < frames; ++i)
                right[i] = left[i] *= gain_;
        }

        int activeKeys() const override { return guitar_.sounding(); }
        int lowestKey() const override { return byString_ ? 0 : kOpen[0]; }
        int highestKey() const override { return byString_ ? 20 * Guitar::kStrings - 1 : kOpen[Guitar::kStrings - 1] + Guitar::kFrets - 1; }

    private:
        int fretOf (int string, int note) const { return byString_ ? note % 20 : note - kOpen[string]; }

        void letGo (int string)
        {
            guitar_.noteOff (string, fretOf (string, key_[string]));
            key_[string] = -1;
        }

        // By string: 20 keys a string, from the low E at key 0. By note: the string a player would take, the highest that has
        // the note, so the lowest fret; one that is free before one that sounds, so that a chord's notes do not stop each other.
        int stringFor (int note) const
        {
            if (byString_)
                return note >= 0 && note < 20 * Guitar::kStrings ? note / 20 : -1;
            for (int string = 0; string < Guitar::kStrings; ++string)
                if (key_[string] == note)
                    return string; // struck again
            int first = -1;
            for (int string = Guitar::kStrings - 1; string >= 0; --string)
            {
                if (note < kOpen[string] || note >= kOpen[string] + Guitar::kFrets)
                    continue;
                if (key_[string] < 0)
                    return string;
                if (first < 0)
                    first = string;
            }
            return first;
        }

        Guitar guitar_;
        bool byString_;
        float gain_;
        int key_[Guitar::kStrings]; // the key that holds each string, -1: none
        bool down_[Guitar::kStrings] {}; // ... and whether it is down, or only held by the pedal
        bool pedal_ = false;
    };
} // namespace

std::unique_ptr<SoundEngine> createGuitarEngine (const Setup& setup, std::string* error)
{
    if (setup.preset != "steel")
    {
        if (error != nullptr)
            *error = "no such guitar: " + setup.preset;
        return nullptr;
    }
    // every knob at 0 is the guitar as fitted
    wacoustic::Voicing v;
    v.pick = std::clamp (1.0 + setup.value ("guitar_pick") / 100.0, 0.0, 2.0);
    v.tone = std::clamp (setup.value ("guitar_tone") / 100.0, -1.0, 1.0);
    v.decay = std::pow (2.0, std::clamp (double (setup.value ("guitar_decay")), -100.0, 100.0) / 100.0);
    v.body = std::clamp (1.0 + setup.value ("guitar_body") / 100.0, 0.0, 2.0);
    return std::make_unique<GuitarEngine> (v, setup.value ("guitar_keys") > 0.5f, setup.trimDb);
}
} // namespace tw::engines
