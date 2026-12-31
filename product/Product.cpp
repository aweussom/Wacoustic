// SPDX-License-Identifier: GPL-3.0-or-later
// Product.cpp - Wacoustic: a steel-string guitar computed as it is played (engine/)
#include <Parameters.h>

namespace tw::engines
{
std::unique_ptr<SoundEngine> createGuitarEngine (const Setup& setup, std::string* error);
} // namespace tw::engines

namespace tw
{
namespace ids
{
    // saved in projects and presets: never renamed. New ones at the end of the controls.
    inline constexpr const char* pick = "guitar_pick";
    inline constexpr const char* tone = "guitar_tone";
    inline constexpr const char* decay = "guitar_decay";
    inline constexpr const char* body = "guitar_body";
    inline constexpr const char* keys = "guitar_keys";
} // namespace ids

namespace
{
std::unique_ptr<engines::SoundEngine> create (int, const engines::Setup& setup, std::string* error)
{
    return engines::createGuitarEngine (setup, error);
}

Control knob (const char* id, const char* name, const char* help)
{
    return { id, name, name, help, ControlKind::Number, -100.0f, 100.0f, 0.0f, "%", 0 };
}
} // namespace

const Product& product()
{
    static const Product p {
        "Wacoustic", "WACOUSTIC", "ACOUSTIC GUITAR", "Steel strings, a pick, a spruce top.",
        "A steel-string guitar computed as you play, with no samples. Every note begins with the pick lying on the string, as under a player's hand.",
        { "Fitted to Meta Open Sound's Meta Steel Guitar (CC0). String physics after Resonant Grand by Nefoxya (MIT).",
            "Panel and reverb: ToneWerk by Michi71 (GPL-3.0-or-later)." },
        { { "Meta Open Sound", "https://github.com/facebookincubator/Meta-open-sound" }, { "Resonant Grand", "https://github.com/cyrcule/ResonantGand" } },

        "VOICING", "At 0 the guitar as it was fitted", "Reset to as made",
        "ROOM", "Dry as made: the mixer has the room",
        false, true,

        { { "STEEL-STRING GUITARS", "STEEL-STRING GUITAR", "Six strings, a pick and a body, computed as you play.", "PHYSICAL MODEL", "Physical model",
            { { "PICK", { ids::pick, ids::tone } }, { "STRINGS", { ids::decay } }, { "BODY", { ids::body } } } } },
        // the trim brings it to the level of the other W instruments (tests "[.presetlevels]")
        { { 0, "steel", "Steel-String Guitar", 0.0f, 0.0f } },
        {
            knob (ids::pick, "Pick", "The pick's touch on the string before each note: at -100 % none, at +100 % twice as loud."),
            knob (ids::tone, "Tone", "Darker or brighter, as a softer or a harder stroke sounds, at the same level."),
            knob (ids::decay, "Decay", "How long the strings ring: +100 % doubles it, -100 % halves it."),
            knob (ids::body, "Body", "The body's own ringing under every note: at -100 % none, at +100 % twice as loud."),
            { ids::keys, "Keys", "Keys",
                "Notes: a key is its note, as on any instrument. Strings: a key is a string and a fret, 20 keys a string from the low E at key 0, for a player that strums.",
                ControlKind::Choice, 0.0f, 1.0f, 0.0f, "", 0, { "Notes", "Strings" } },
        },
        { reverbModule() },
        {
            { "HUMANIZE", "Per-stroke variation", ids::humanize },
            { "VELOCITY", "Velocity curve", ids::velocityCurve },
            { "KEYS", "Notes, or string and fret", ids::keys },
            { "MIDI LEARN", "Assign any available CC", nullptr, "Right-click a control" },
            { "MASTER", "Output level", ids::volume },
        },
        // The place in the list is the MIDI program: new ones go at the end. The first is dry: the host's mixer has the room.
        {
            { "Steel-String Guitar", "steel", {} },
            { "Steel-String Room", "steel", { { ids::reverbOn, 1 }, { ids::reverbMix, 14 }, { ids::reverbSize, 35 }, { ids::reverbDecay, 1.2f }, { ids::reverbDamping, 55 }, { ids::reverbPredelay, 8 } } },
            { "Steel-String by String", "steel", { { ids::keys, 1 } } },
        },
        {},
        create,
        40.0, // wacoustic::Guitar::kLead at its rate
    };
    return p;
}
} // namespace tw
