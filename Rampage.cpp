// The original source code is copyright © 2019-2021 VCV (https://vcvrack.com/) and contributors.
// https://github.com/VCVRack/Befaco

#include "SC_PlugIn.hpp"

static InterfaceTable* ft = nullptr;

namespace rampage {
static inline float sgn(float x) { return (x > 0.f) - (x < 0.f); }

static inline float crossfade(float a, float b, float x) { return a + (b - a) * x; }

static inline float shapeDelta(float delta, float tau, float shape) {
    tau = std::max(1.0e-6f, tau);
    const float lin = sgn(delta) * 10.f / tau;
    float result;
    if (shape < 0.f) {
        const float logv = sgn(delta) * 40.f / tau / (std::fabs(delta) * 10.f + 1.f);
        result = crossfade(lin, logv, -shape * 0.95f);
    } else {
        const float expv = static_cast<float>(M_E) * delta * 10.f / tau;
        result = crossfade(lin, expv, shape * 0.90f);
    }
    if (!std::isfinite(result)) result = 0.f;
    return result;
}
}

// ----------------------------------------------------------------------------
// RampageFuncGen
// ----------------------------------------------------------------------------

struct RampageFuncGen : public Unit {
    float out;
    float gate;
    bool trigState;
    bool envelopeFallPhase;
    int eocCounter;
};

static void RampageFuncGen_next(RampageFuncGen* unit, int inNumSamples);
static void RampageFuncGen_Dtor(RampageFuncGen* /*unit*/) {}

static void RampageFuncGen_Ctor(RampageFuncGen* unit) {
    unit->out = 0.f;
    unit->gate = 0.f;
    unit->trigState = false;
    unit->envelopeFallPhase = false;
    unit->eocCounter = 0;

    OUT0(0) = 0.f;
    OUT0(1) = 0.f;
    OUT0(2) = 0.f;
    OUT0(3) = 0.f;
    
    SETCALC(RampageFuncGen_next);
}

static void RampageFuncGen_next(RampageFuncGen* unit, int inNumSamples) {
    const float* inSig   = IN(0);
    const float* trigIn  = IN(1);

    float riseT = std::max(0.0001f, IN0(2));
    float fallT = std::max(0.0001f, IN0(3));
    float shape = std::clamp(IN0(4), -1.f, 1.f);
    bool cycle  = IN0(5) > 0.5f;

    float* outSig  = OUT(0);
    float* outRise = OUT(1);
    float* outFall = OUT(2);
    float* outEOC  = OUT(3);

    const float sampleRate = (float)SAMPLERATE;
    const float sampleTime = 1.f / sampleRate;
    const int eocPulseSamps = (int)(sampleRate * 0.001f);

    float out = unit->out;
    float gate = unit->gate;
    bool trigState = unit->trigState;
    bool envelopeFallPhase = unit->envelopeFallPhase;
    int eocCounter = unit->eocCounter;

    const float trigHigh = 0.8f;
    const float trigLow  = 0.04f;

    for (int i = 0; i < inNumSamples; ++i) {
        float in = inSig[i];
        float trig = trigIn[i];

        bool newTrigState = trigState;
        if (trig > trigHigh) {
            newTrigState = true;
        } else if (trig < trigLow) {
            newTrigState = false;
        }

        if (newTrigState && !trigState) {
            gate = 1.f;
            envelopeFallPhase = false;
        }
        trigState = newTrigState;

        float target = (gate > 0.5f) ? 1.f : in;
        float delta = target - out;

        bool delta_gt_0 = (delta > 0.f);
        bool delta_lt_0 = (delta < 0.f);
        bool delta_eq_0 = !delta_gt_0 && !delta_lt_0;

        bool envelopeOrCycleMode = cycle || (gate > 0.5f) || envelopeFallPhase;
        
        float tauBase = delta_gt_0 ? riseT : fallT;
        float tau = envelopeOrCycleMode ? tauBase * 10.f : tauBase * 5.f;

        out += rampage::shapeDelta(delta, tau, shape) * sampleTime;

        if (delta_gt_0 && out > target) out = target;
        if (delta_lt_0 && out < target) out = target;

        float newDelta = target - out;
        bool rising  = delta_gt_0 && (newDelta > 1e-4f);
        bool falling = delta_lt_0 && (newDelta < -1e-4f);
        bool end_of_cycle = delta_lt_0 && !falling;

        if (delta_gt_0 && !rising && gate > 0.5f) {
            if (!cycle) {
                envelopeFallPhase = true;
            }
            gate = 0.f;
        }
        if (end_of_cycle) {
            if (cycle) {
                gate = 1.f;
            }
            envelopeFallPhase = false;
        }
        if (delta_eq_0) {
            gate = 0.f;
            envelopeFallPhase = false;
        }

        if (!rising && !falling) {
            out = target;
        }

        if (end_of_cycle) {
            eocCounter = eocPulseSamps;
        }
        if (eocCounter > 0) {
            --eocCounter;
        }

        outSig[i]  = out;
        outRise[i] = rising ? 1.f : 0.f;
        outFall[i] = falling ? 1.f : 0.f;
        outEOC[i]  = (eocCounter > 0) ? 1.f : 0.f;
    }

    unit->out = out;
    unit->gate = gate;
    unit->trigState = trigState;
    unit->envelopeFallPhase = envelopeFallPhase;
    unit->eocCounter = eocCounter;
}

// ----------------------------------------------------------------------------
// RampageLogic
// ----------------------------------------------------------------------------

struct RampageLogic : public Unit {};

static void RampageLogic_next(RampageLogic* unit, int inNumSamples);
static void RampageLogic_Ctor(RampageLogic* unit);
static void RampageLogic_Dtor(RampageLogic* /*unit*/) {}

static void RampageLogic_Ctor(RampageLogic* unit) {
    SETCALC(RampageLogic_next);
    RampageLogic_next(unit, 1);
}

static void RampageLogic_next(RampageLogic* unit, int inNumSamples) {
    const float* aIn = IN(0);
    const float* bIn = IN(1);
    float balance = std::clamp(IN0(2), 0.f, 1.f);

    float* outMin = OUT(0);
    float* outMax = OUT(1);
    float* outCmp = OUT(2);

    float balMapped = (balance * 2.f) - 1.f;

    float aScale, bScale;
    if (balMapped < 0.f) {
        aScale = 1.f;
        bScale = 1.f + balMapped;
    } else {
        aScale = 1.f - balMapped;
        bScale = 1.f;
    }

    for (int i = 0; i < inNumSamples; ++i) {
        float a = aIn[i] * aScale;
        float b = bIn[i] * bScale;

        float mn = std::min(a, b);
        float mx = std::max(a, b);
        float cmp = (b > a + 1e-5f) ? 1.f : 0.f;

        outMin[i] = mn;
        outMax[i] = mx;
        outCmp[i] = cmp;
    }
}


PluginLoad(RampageUGens) {
    ft = inTable;
    DefineDtorUnit(RampageFuncGen);
    DefineDtorUnit(RampageLogic);
}
