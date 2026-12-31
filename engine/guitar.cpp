// SPDX-License-Identifier: GPL-3.0-or-later
// guitar.cpp - model/guitar.py's note() and play(), as they must be written when the next note is not yet known
//
// A partial is a damped sine in the model; here it is a point that turns and shrinks by one complex multiplication a sample.
// All of a note's figures are worked out in noteOn(), before its touch: the touch's level is set against the note's partials,
// not against the rendered note (PEAK_DB in the model).
#include "guitar.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>

namespace wacoustic
{
namespace
{
#include "params.inc"

constexpr double kPi = 3.141592653589793238462643383279502884;
constexpr int kMaxPartials = 199;                   // the model's "for k in range(1, 200)"
constexpr int kMaxTurning = kMaxPartials * kPlanes; // a partial in each of the string's planes
constexpr int kSlots = 6;                           // notes of one string at a time: one sounding, the others dying or waiting
constexpr int kTouchRamp = 144;                     // 3 ms: the touch comes in, and dies after the note is let go
constexpr int kTouchTail = 576;                     // 12 ms of the touch after the note is let go
constexpr int kStruckTail = 3840;                   // 80 ms: what is left of a note after the next touch on its string
constexpr int kLetGoTail = 14400;                   // 300 ms: after the hand has stopped it
constexpr int kFade = 480;                          // the last 10 ms of a stopped note fade to nothing
constexpr double kStopRate = 30.0;                  // per second: a stopped string dies by this
constexpr double kAsleep = 1e-9;                    // a partial under this is not computed any more
constexpr std::int64_t kNever = std::numeric_limits<std::int64_t>::max();

// SplitMix64: a note's own stream of numbers from the note's number, the same in model/check_engine.py
struct Random
{
    std::uint64_t state;

    std::uint64_t next()
    {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    double uniform (double low, double high) { return low + (high - low) * (double (next() >> 11) / 9007199254740992.0); }
};

double interp (double x, const double* xp, const double* fp, int n)
{
    if (x <= xp[0])
        return fp[0];
    if (x >= xp[n - 1])
        return fp[n - 1];
    const int i = int (std::upper_bound (xp, xp + n, x) - xp) - 1;
    return fp[i] + (x - xp[i]) * (fp[i + 1] - fp[i]) / (xp[i + 1] - xp[i]);
}

double hz (int note) { return 440.0 * std::pow (2.0, (note - 69) / 12.0); }

// how far a partial that dies by sigma a second gets while it comes in: the top of exp(-sigma t) (1 - exp(-t / kRise))
double reached (double sigma)
{
    const double a = sigma * kRise;
    return a > 0.0 ? std::pow (a / (1 + a), a) / (1 + a) : 1.0;
}

// the bridge force of partial k of a string plucked kPluck metres from the bridge and stopped at a fret
double pluckShape (int k, int fret) { return std::abs (std::sin (k * kPi * kPluck / (kScale * std::pow (2.0, -fret / 12.0)))) / k; }

void fft (std::vector<std::complex<double>>& a, bool inverse)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap (a[i], a[j]);
    }
    for (size_t length = 2; length <= n; length <<= 1)
    {
        const double angle = (inverse ? 2.0 : -2.0) * kPi / double (length);
        for (size_t j = 0; j < length / 2; ++j)
        {
            const std::complex<double> w (std::cos (angle * double (j)), std::sin (angle * double (j)));
            for (size_t i = j; i < n; i += length)
            {
                const auto u = a[i], v = a[i + length / 2] * w;
                a[i] = u + v;
                a[i + length / 2] = u - v;
            }
        }
    }
}

// noise with the touch's spectrum: each band has its share of the energy, whatever its width (the model's noise())
std::vector<double> touchNoise()
{
    constexpr size_t size = 65536;
    Random random { 1 };
    std::vector<std::complex<double>> a (size);
    for (size_t i = 0; i < size; i += 2)
    {
        const double r = std::sqrt (-2.0 * std::log (1.0 - random.uniform (0.0, 1.0))), angle = 2.0 * kPi * random.uniform (0.0, 1.0);
        a[i] = r * std::cos (angle);
        a[i + 1] = r * std::sin (angle);
    }
    fft (a, false);
    std::vector<double> gain (size / 2 + 1, 0.0);
    for (int band = 0; band < kContactBands; ++band)
    {
        const auto in = [band] (size_t k) {
            const double f = double (k) * Guitar::kRate / double (size);
            return f >= kContactHz[band] && f < kContactHz[band + 1];
        };
        size_t count = 0;
        for (size_t k = 0; k <= size / 2; ++k)
            count += in (k) ? 1 : 0;
        for (size_t k = 0; k <= size / 2; ++k)
            if (in (k))
                gain[k] = std::sqrt (std::pow (10.0, kContactBandDb[band] / 10.0) / double (count));
    }
    for (size_t k = 0; k <= size / 2; ++k)
    {
        a[k] *= gain[k];
        if (k != 0 && k != size / 2)
            a[size - k] *= gain[k];
    }
    fft (a, true);
    std::vector<double> x (size);
    for (size_t i = 0; i < size; ++i)
        x[i] = a[i].real() / double (size);
    return x;
}

struct Note
{
    bool active = false;
    int fret = 0;
    std::int64_t touchAt = 0, releaseAt = 0; // the pick comes to the string; the note is let go
    std::int64_t stopAt = kNever;            // the string is stopped
    int tail = 0;                            // what is left of the note after that, in samples

    int lead = 0, noiseAt = 0; // the touch: its length, its place in the noise
    double touchGain = 0.0;

    // every partial in each plane: a point re + i im that is multiplied by cr + i ci a sample; the sound is the sum of im
    int turning = 0;
    double re[kMaxTurning], im[kMaxTurning], cr[kMaxTurning], ci[kMaxTurning];
    double unrisen = 1.0, risePerSample = 0.0; // the strings come in over 1.2 ms

    int boxes = 0; // the body's own ringing, the same way
    double boxRe[std::max (1, kBoxModes)], boxIm[std::max (1, kBoxModes)], boxCr[std::max (1, kBoxModes)], boxCi[std::max (1, kBoxModes)];
    double boxUnrisen = 1.0, boxRisePerSample = 0.0; // over 2 ms

    int sinceTidy = 0;
};

// takes the partials that have died out of the note: quiet strings sleep
template <int Size>
void tidy (double (&re)[Size], double (&im)[Size], double (&cr)[Size], double (&ci)[Size], int& count)
{
    for (int i = 0; i < count;)
    {
        if (re[i] * re[i] + im[i] * im[i] >= kAsleep * kAsleep)
        {
            ++i;
            continue;
        }
        --count;
        re[i] = re[count];
        im[i] = im[count];
        cr[i] = cr[count];
        ci[i] = ci[count];
    }
}
} // namespace

struct Guitar::State
{
    Voicing voicing;
    std::vector<double> noise;
    double logBodyHz[kBodyPoints], logDecayHz[Guitar::kStrings][kDecayPoints];
    Note notes[Guitar::kStrings][kSlots];
    std::int64_t now = 0;    // samples since reset
    std::uint64_t count = 0; // notes since reset
    Random palmRandom { 2 }; // the palm's amount from stroke to stroke
    double palmZ = 0.0;
    std::vector<double> mix;

    Note& slot (int string)
    {
        Note* best = nullptr;
        std::int64_t bestEnd = kNever;
        for (auto& n : notes[string])
        {
            if (!n.active)
                return n;
            const std::int64_t end = n.stopAt == kNever ? kNever - 1 : n.stopAt + n.tail; // none free: the one nearest its end
            if (end < bestEnd)
            {
                bestEnd = end;
                best = &n;
            }
        }
        return *best;
    }

    void render (Note& n, double* out, int frames)
    {
        const std::int64_t from = now, to = now + frames;
        // how long the note lasts from its release, once it is stopped
        const bool stopped = n.stopAt != kNever;
        const std::int64_t hold = stopped ? n.stopAt - n.releaseAt : 0, length = stopped ? std::max<std::int64_t> (0, hold + n.tail) : kNever;

        // the touch: noise that swells until the note is let go, and dies in a few ms after
        const std::int64_t touchEnd = n.touchAt + std::min<std::int64_t> (n.lead + kTouchTail, length == kNever ? kNever : n.lead + length);
        for (std::int64_t t = std::max (from, n.touchAt); t < std::min (to, touchEnd); ++t)
        {
            const int i = int (t - n.touchAt);
            double shape = std::min (double (i) / kTouchRamp, 1.0) * (0.7 + 0.3 * std::min (double (i) / n.lead, 1.0));
            if (i >= n.lead)
                shape *= std::exp (-double (i - n.lead) / kTouchRamp);
            out[t - from] += noise[size_t (n.noiseAt + i)] * shape * n.touchGain;
        }

        // the note
        const int fade = int (std::min<std::int64_t> (length, kFade));
        std::int64_t t = std::max (from, n.releaseAt);
        for (; t < to; ++t)
        {
            const std::int64_t at = t - n.releaseAt;
            if (at >= length)
                break;
            double strings[4] = { 0.0, 0.0, 0.0, 0.0 };
            int i = 0;
            for (; i + 4 <= n.turning; i += 4)
            {
                strings[0] += n.im[i];
                strings[1] += n.im[i + 1];
                strings[2] += n.im[i + 2];
                strings[3] += n.im[i + 3];
            }
            for (; i < n.turning; ++i)
                strings[0] += n.im[i];
            double box = 0.0;
            for (int j = 0; j < n.boxes; ++j)
                box += n.boxIm[j];
            double y = (1.0 - n.unrisen) * ((strings[0] + strings[1]) + (strings[2] + strings[3])) + (1.0 - n.boxUnrisen) * box;
            if (stopped)
            {
                if (at > hold)
                    y *= std::exp (-double (at - hold) / Guitar::kRate * kStopRate);
                if (at >= length - fade && fade > 1)
                    y *= 1.0 - double (at - (length - fade)) / double (fade - 1);
            }
            out[t - from] += y;

            for (int k = 0; k < n.turning; ++k)
            {
                const double a = n.re[k] * n.cr[k] - n.im[k] * n.ci[k], b = n.re[k] * n.ci[k] + n.im[k] * n.cr[k];
                n.re[k] = a;
                n.im[k] = b;
            }
            for (int k = 0; k < n.boxes; ++k)
            {
                const double a = n.boxRe[k] * n.boxCr[k] - n.boxIm[k] * n.boxCi[k], b = n.boxRe[k] * n.boxCi[k] + n.boxIm[k] * n.boxCr[k];
                n.boxRe[k] = a;
                n.boxIm[k] = b;
            }
            n.unrisen = n.unrisen < 1e-30 ? 0.0 : n.unrisen * n.risePerSample; // never down among the denormals
            n.boxUnrisen = n.boxUnrisen < 1e-30 ? 0.0 : n.boxUnrisen * n.boxRisePerSample;
            if (++n.sinceTidy == 64)
            {
                n.sinceTidy = 0;
                tidy (n.re, n.im, n.cr, n.ci, n.turning);
                tidy (n.boxRe, n.boxIm, n.boxCr, n.boxCi, n.boxes);
            }
        }
        const bool over = length != kNever && to - n.releaseAt >= length;
        const bool asleep = n.turning == 0 && n.boxes == 0 && to >= n.touchAt + n.lead + kTouchTail;
        if ((over && to >= touchEnd) || asleep)
            n.active = false;
    }
};

Guitar::Guitar (const Voicing& voicing) : s_ (std::make_unique<State>())
{
    s_->voicing = voicing;
    s_->noise = touchNoise();
    for (int i = 0; i < kBodyPoints; ++i)
        s_->logBodyHz[i] = std::log (kBodyHz[i]);
    for (int string = 0; string < kStrings; ++string)
        for (int i = 0; i < kDecayPoints; ++i)
            s_->logDecayHz[string][i] = std::log (kDecayHz[string][i]);
    s_->mix.assign (256, 0.0);
}

Guitar::~Guitar() = default;

void Guitar::reset()
{
    for (auto& string : s_->notes)
        for (auto& n : string)
            n.active = false;
    s_->now = 0;
    s_->count = 0;
    s_->palmRandom = Random { 2 };
    s_->palmZ = 0.0;
}

double Guitar::palm()
{
    State& s = *s_;
    const double u = s.palmRandom.uniform (0.0, 1.0), angle = 2.0 * kPi * s.palmRandom.uniform (0.0, 1.0);
    const double normal = std::sqrt (-2.0 * std::log (1.0 - u)) * std::cos (angle);
    s.palmZ = kMuteStays * s.palmZ + std::sqrt (1 - kMuteStays * kMuteStays) * normal;
    return std::exp (kMuteSpread * s.palmZ);
}

const std::vector<double>& Guitar::noise() const { return s_->noise; }

int Guitar::sounding() const
{
    int count = 0;
    for (const auto& string : s_->notes)
        for (const auto& n : string)
            count += n.active ? 1 : 0;
    return count;
}

void Guitar::noteOn (int string, int fret, int velocity, double mute)
{
    if (string < 0 || string >= kStrings || fret < 0 || fret >= kFrets || velocity < 1)
        return;
    velocity = std::min (velocity, 127);
    State& s = *s_;
    Random random { s.count++ + std::uint64_t (20 * string + fret) * 131 + std::uint64_t (velocity) };
    const int lead = int (random.uniform (kContactMs[0], kContactMs[1]) * (1.25 - 0.5 * velocity / 127) / 1000 * kRate);

    Note& n = s.slot (string);
    n.active = true;
    n.fret = fret;
    n.releaseAt = s.now + kLead;
    n.touchAt = n.releaseAt - lead;
    n.stopAt = kNever;
    n.tail = 0;
    n.lead = lead;
    n.sinceTidy = 0;
    for (auto& other : s.notes[string]) // the pick's touch stops what the string was sounding
        if (other.active && &other != &n && other.stopAt > n.touchAt)
        {
            other.stopAt = n.touchAt;
            other.tail = kStruckTail;
        }

    const double f0 = hz (kOpen[string] + fret), b = kB[string] * std::pow (4.0, fret / 12.0); // B grows as the sounding length shrinks
    const double gain = std::pow (10.0, kLevelDb[string] / 20.0) * std::pow (velocity / 80.0, 0.8);
    // the figures are measured at velocity 80: a gentler stroke loses top, a harder one gains
    const double soft = (80 - velocity) / 127.0 - 0.3 * s.voicing.tone;
    double risen = 0.0, planes = 0.0;
    for (int plane = 0; plane < kPlanes; ++plane)
        planes += kPlaneLevel[plane] * kPlaneLevel[plane];
    n.turning = 0;
    for (int k = 1; k <= kMaxPartials; ++k)
    {
        const double fk = k * f0 * std::sqrt ((1 + b * k * k) / (1 + b));
        if (fk > 12000)
            break;
        double amp = (pluckShape (k, fret) + 0.02 / k) * std::pow (10.0, interp (std::log (fk), s.logBodyHz, kBodyDb, kBodyPoints) / 20.0);
        amp *= std::exp (-soft * std::min (fk, 5000.0) / 2500);
        const double own = interp (std::log (fk), s.logDecayHz[string], kDecay[string], kDecayPoints) / s.voicing.decay;
        // the palm takes its share at each passing of the wave, so what it adds goes with the note's frequency; and the stroke
        // is the same under it: a partial starts where an open one does, though it dies while it comes in
        const double sigma = own + f0 * mute * (kMute[0] + kMute[1] * fk / 1000);
        const double up = mute > 0.0 ? reached (own) / reached (sigma) : 1.0;
        risen += planes * amp * amp / 2;
        for (int plane = 0; plane < kPlanes; ++plane)
        {
            const double phase = random.uniform (0.0, 0.3), turn = 2 * kPi * (fk + kPlaneHz[plane]) / kRate, shrink = std::exp (-sigma / kRate);
            const double size = kPlaneLevel[plane] * amp * up * gain;
            n.re[n.turning] = size * std::cos (phase);
            n.im[n.turning] = size * std::sin (phase);
            n.cr[n.turning] = shrink * std::cos (turn);
            n.ci[n.turning] = shrink * std::sin (turn);
            ++n.turning;
        }
    }
    n.unrisen = 1.0;
    n.risePerSample = std::exp (-1.0 / (kRise * kRate));

    double top = 0.0; // the body's own ringing: the same at every note, as strong as the note's lowest partials
    for (int k = 1; k <= 3; ++k)
        top = std::max (top, pluckShape (k, fret) * std::pow (10.0, interp (std::log (k * f0), s.logBodyHz, kBodyDb, kBodyPoints) / 20.0));
    n.boxes = 0;
    for (int mode = 0; mode < kBoxModes; ++mode)
    {
        const double turn = 2 * kPi * kBox[mode][0] / kRate, shrink = std::exp (-kBox[mode][1] / kRate);
        n.boxRe[n.boxes] = kBox[mode][2] * top * gain * s.voicing.body;
        n.boxIm[n.boxes] = 0.0;
        n.boxCr[n.boxes] = shrink * std::cos (turn);
        n.boxCi[n.boxes] = shrink * std::sin (turn);
        ++n.boxes;
    }
    n.boxUnrisen = 1.0;
    n.boxRisePerSample = std::exp (-1.0 / (0.002 * kRate));

    // the touch: a piece of the noise from a place of the note's own, at 1 over the time on the string, set against the note
    const int length = lead + kTouchTail;
    n.noiseAt = int (random.uniform (0.0, double (int (s.noise.size()) - length)));
    double power = 0.0;
    for (int i = 0; i < lead; ++i)
    {
        const double x = s.noise[size_t (n.noiseAt + i)] * std::min (double (i) / kTouchRamp, 1.0) * (0.7 + 0.3 * double (i) / lead);
        power += x * x;
    }
    n.touchGain = power > 0.0 ? std::sqrt (risen) * gain * std::pow (10.0, (kPeakDb + kContactDb) / 20.0) * s.voicing.pick / std::sqrt (power / lead) : 0.0;
}

void Guitar::noteOff (int string, int fret)
{
    if (string < 0 || string >= kStrings)
        return;
    Note* last = nullptr; // the newest note of that fret still held
    for (auto& n : s_->notes[string])
        if (n.active && n.fret == fret && n.stopAt == kNever && (last == nullptr || n.releaseAt > last->releaseAt))
            last = &n;
    if (last != nullptr)
    {
        last->stopAt = std::max (last->releaseAt, s_->now + kLead);
        last->tail = kLetGoTail;
    }
}

void Guitar::process (float* out, int frames)
{
    State& s = *s_;
    for (int done = 0; done < frames;)
    {
        const int n = std::min (frames - done, int (s.mix.size()));
        std::fill_n (s.mix.begin(), n, 0.0);
        for (auto& string : s.notes)
            for (auto& note : string)
                if (note.active)
                    s.render (note, s.mix.data(), n);
        for (int i = 0; i < n; ++i)
            out[done + i] = float (s.mix[size_t (i)]);
        s.now += n;
        done += n;
    }
}
} // namespace wacoustic
