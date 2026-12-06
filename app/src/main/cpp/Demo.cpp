// Demo.cpp - встроенный демо-сет "Rest of" (приветствие): 175 BPM, F minor, прогрессия Fm - Db - Ab - Eb (i-VI-III-VII).
// Драматургия повторяет структуру референс-трека: интро -> нарастание -> дроп -> брейк -> дроп 2 -> аутро.
// Всё синтезируется в памяти: MIDI-клипы встроенных инструментов + аудио-райзер (шум с растущим фильтром).
#include "Engine.h"

namespace mdaw {

namespace {
using V = std::vector<float>;
constexpr double DEMO_BPM = 175.0;
constexpr int BAR16 = 16;   // длина клипа в долях (4 такта)

inline int beatFrames(double beats) { return (int)std::lround(beats * SR * 60.0 / DEMO_BPM); }

struct N { V d; void add(float st, float len, int p, int vel) { d.insert(d.end(), {st, len, (float)p, (float)vel}); } };

// F minor, взрослая гармония: Fm9 - Dbmaj9 - Bbm9 - C7b9 (i - VI - iv - V7b9), 5-голосные аккорды
constexpr int ROOT[4] = {41, 37, 34, 36};                                                                   // F2 Db2 Bb1 C2 (бас)
constexpr int CHORD[4][5] = {{53, 56, 60, 63, 67}, {49, 53, 56, 60, 63}, {46, 49, 53, 56, 60}, {48, 52, 55, 58, 61}};

void notes(Engine& e, int t, int s, const N& n) { e.setClipNotes(t, s, n.d.data(), (int)n.d.size() / 4, (float)BAR16); }

// детерминированный "человеческий" разброс velocity
struct Hum { uint32_t s = 12345; int j(int range) { s = s * 1664525u + 1013904223u; return (int)((s >> 16) % (2 * range + 1)) - range; } };

// ---- ударные: 2-step drum&bass на 175 с ghost-нотами. variant: 0 нарастание, 1 основной дроп, 2 дроп 2 (плотнее, с филлами)
N drums(int variant) {
    N n; Hum h;
    static const float K1[4][3] = {{0, 2.5f, -1}, {0, 2.5f, 3.25f}, {0, 2.5f, -1}, {0, 1.75f, 2.5f}};   // позиции бочки по тактам
    static const int HV[16] = {92, 38, 62, 36, 84, 40, 66, 48, 90, 38, 60, 36, 82, 44, 68, 54};          // акценты хэта по 16-м
    for (int bar = 0; bar < 4; bar++) {
        float b = bar * 4.f; bool last = bar == 3;
        if (variant >= 1) for (int i = 0; i < 3; i++) { float k = K1[bar][i]; if (k >= 0) n.add(b + k, 0.25f, 36, 112 + h.j(5) - (i ? 6 : 0)); }
        else if (bar % 2 == 0) n.add(b, 0.25f, 36, 100);
        if (variant >= 1 && !(variant == 2 && last)) {
            n.add(b + 1.f, 0.25f, 38, 118 + h.j(4)); n.add(b + 3.f, 0.25f, 38, 120 + h.j(4));
            if (variant == 2) { n.add(b + 1.f, 0.2f, 40, 62); n.add(b + 3.f, 0.2f, 40, 66); }                       // клэп поверх снейра
            n.add(b + 0.75f, 0.1f, 38, 30 + h.j(5)); if (bar & 1) n.add(b + 2.25f, 0.1f, 38, 36 + h.j(5)); n.add(b + 3.75f, 0.1f, 38, 34 + h.j(5));
            if (variant == 2 && !(bar & 1)) n.add(b + 1.75f, 0.1f, 38, 40 + h.j(4));
        }
        for (int k = 0; k < 16; k++) {
            if (variant == 0 && (k & 1)) continue;
            if (variant >= 1 && k == 14 && (bar & 1)) { n.add(b + k * 0.25f, 0.25f, 43, 70); continue; }          // открытый хэт
            n.add(b + k * 0.25f, 0.1f, 42, std::max(16, (int)(HV[k] * 0.78f) - (variant == 0 ? 12 : 0) + h.j(4)));
        }
        if (variant == 2) for (int k = 2; k < 16; k += 4) n.add(b + k * 0.25f + 0.125f, 0.1f, 44, 34 + h.j(4));       // шейкер на синкопах
        if (variant >= 1 && (bar == 1 || bar == 3)) n.add(b + 2.5f, 0.2f, 41, 44);                                     // рим
        if (last && variant == 0) for (int q = 0; q < 8; q++) n.add(b + 2.f + q * 0.25f, 0.2f, 38, 44 + q * 9);          // рулад к дропу
        if (last && variant == 2) for (int q = 0; q < 8; q++) { n.add(b + 2.f + q * 0.25f, 0.2f, 38, 62 + q * 8); if (q % 2 == 0) n.add(b + 2.f + q * 0.25f, 0.2f, 36, 88); }
    }
    return n;
}
// ---- бас: редкий (дроп 1) и катящийся 16-й с октавными прыжками (дроп 2)
N bass(bool rolling) {
    N n;
    for (int bar = 0; bar < 4; bar++) {
        float b = bar * 4.f; int r = ROOT[bar];
        if (!rolling) { n.add(b, 1.25f, r, 116); n.add(b + 1.75f, 0.25f, r + 12, 96); n.add(b + 2.5f, 0.75f, r, 116); n.add(b + 3.5f, 0.25f, r + 3, 92); n.add(b + 3.75f, 0.25f, r + 7, 88); }
        else for (int k = 0; k < 16; k++) {
            static const int off[16] = {0, 0, 12, 0, 0, 7, 0, 0, 3, 0, 12, 0, 0, 7, 10, 0};
            if (k == 5 || k == 13) continue;   // паузы: качает, а не гудит
            n.add(b + k * 0.25f, 0.2f, r + off[k], (k % 4 == 0) ? 118 : 90);
        }
    }
    return n;
}
// ---- лид: разреженная синкопированная фраза в F minor (без "песенки": паузы, долгие ноты, b9 как напряжение)
N lead(bool sparse) {
    N n;
    struct H { float st, len; int p; };
    static const H hook[] = {{0, 1.5f, 72}, {2.25f, .75f, 75}, {3.f, .75f, 72},
                             {4.5f, 1.f, 73}, {6.f, .5f, 68}, {6.75f, 1.25f, 72},
                             {8.f, 1.5f, 70}, {10.25f, .75f, 68}, {11.f, .75f, 65},
                             {12.5f, .5f, 67}, {13.25f, .5f, 70}, {14.f, 1.5f, 73}};
    if (sparse) { n.add(0, 3.5f, 67, 96); n.add(4, 3.5f, 68, 96); n.add(8, 3.5f, 65, 96); n.add(12, 3.5f, 64, 96); }   // брейк: длинные ноты
    else for (const H& h : hook) n.add(h.st, h.len, h.p, 100);
    return n;
}
N pad(int oct) {
    N n; for (int bar = 0; bar < 4; bar++) for (int i = 0; i < 5; i++) n.add(bar * 4.f, 4.f, CHORD[bar][i] + oct, 68); return n;
}
N arp(bool dense) {   // Pluck: арпеджио аккордов 3-3-2 (нарастание) и 16-е
    N n; Hum h;
    static const int order[8] = {0, 2, 4, 3, 1, 3, 4, 2};
    for (int bar = 0; bar < 4; bar++) {
        if (dense) { for (int k = 0; k < 16; k++) n.add(bar * 4.f + k * 0.25f, 0.2f, CHORD[bar][order[k % 8]] + (k % 8 >= 4 ? 12 : 0), (k % 4 == 0) ? 84 + h.j(4) : 56 + h.j(6)); }
        else { static const float pos[6] = {0.f, 0.75f, 1.5f, 2.f, 2.75f, 3.5f}; for (int k = 0; k < 6; k++) n.add(bar * 4.f + pos[k], 0.5f, CHORD[bar][order[k]] + (k == 2 || k == 5 ? 12 : 0), (k == 0) ? 88 : 64 + h.j(6)); }
    }
    return n;
}

// ---- аудио-райзер: фильтрованный шум и глиссандо вверх на 16 долей
void riser(V& l, V& r, bool reverse) {
    int n = beatFrames(BAR16); l.assign(n, 0.f); r.assign(n, 0.f); Rng rng; rng.seed(77); Biquad bp, bq; float ph = 0.f;
    for (int i = 0; i < n; i++) {
        float x = (float)i / n, t = x * x;
        if ((i & 31) == 0) { float f = 250.f * std::pow(32.f, t); bp.set(BQ_BP, f, 1.4f); bq.set(BQ_BP, f * 1.07f, 1.4f); }
        float f0 = 180.f * std::pow(8.f, x); ph += f0 / SR; if (ph >= 1.f) ph -= 1.f;
        float amp = 0.05f + 0.95f * t;
        l[i] = (bp.proc(rng.next()) * 0.9f + std::sin(TWO_PI_F * ph) * 0.2f * x) * amp;
        r[i] = bq.proc(rng.next()) * amp * 0.9f;
    }
    float m = 1e-6f; for (int i = 0; i < n; i++) m = std::max(m, std::max(std::fabs(l[i]), std::fabs(r[i])));
    for (int i = 0; i < n; i++) { l[i] *= 0.6f / m; r[i] *= 0.6f / m; }
    for (int i = 0; i < 64 && i < n; i++) { float g = (float)i / 64.f; l[i] *= g; r[i] *= g; l[n - 1 - i] *= g; r[n - 1 - i] *= g; }   // без щелчков
    if (reverse) { std::reverse(l.begin(), l.end()); std::reverse(r.begin(), r.end()); }
}
void putStereo(Engine& e, int t, int s, const V& l, const V& r) {
    int n = (int)l.size(); std::vector<float> il((size_t)n * 2);
    for (int i = 0; i < n; i++) { il[(size_t)i * 2] = l[i]; il[(size_t)i * 2 + 1] = r[i]; }
    e.setClipAudio(t, s, il.data(), n, 2, SR, (float)BAR16 / 4.f);
}
}  // namespace

void Engine::buildDemo() {
    // треки: 0 Drums, 1 Bass, 2 Lead, 3 Pad, 4 Arp (инструменты), 5 Riser (аудио)
    for (int t = 0; t < 5; t++) cmd(OP_TRK_CREATE, t, TT_INST, -1, 0, 0);
    cmd(OP_TRK_CREATE, 5, TT_AUDIO, -1, 0, 0);
    setInstrument(0, 4);   // DrumKit
    setInstrument(1, 1);   // SubSynth - бас
    setInstrument(2, 0);   // SubSynth - лид
    setInstrument(3, 2);   // SubSynth (wavetable) - пэд
    setInstrument(4, 6);   // Pluck
    auto P = [&](int t, int i, float v) { cmd(OP_INST_SET, t, i, 0, v, 0); };
    // бас (Hybrid): saw + pulse, лёгкий unison, умеренный саб - гармоники в средней полосе, а не стена саба
    P(1, 0, 0.f); P(1, 1, 0.08f); P(1, 2, 0.55f); P(1, 3, 0.58f); P(1, 4, 0.18f); P(1, 5, 0.5f); P(1, 6, 0.3f); P(1, 7, 0.5f); P(1, 8, 0.3f); P(1, 9, 0.35f); P(1, 11, 0.4f); P(1, 12, 0.7f); P(1, 13, 0.25f); P(1, 15, 0.44f);
    // лид: тёмная пила + пульс, unison 3, фильтр с огибающей (приглушённый, не "игрушечный")
    P(2, 0, 0.f); P(2, 1, 0.08f); P(2, 2, 0.4f); P(2, 3, 0.54f); P(2, 4, 0.1f); P(2, 5, 0.5f); P(2, 6, 0.45f); P(2, 7, 0.4f); P(2, 8, 0.3f); P(2, 9, 0.4f); P(2, 10, 0.03f); P(2, 11, 0.5f); P(2, 12, 0.5f); P(2, 13, 0.45f); P(2, 15, 0.8f);
    // пэд (Wave): медленная атака и длинное затухание, приглушён
    P(3, 7, 0.45f); P(3, 10, 0.4f); P(3, 13, 0.65f); P(3, 15, 0.8f);
    P(4, 4, 0.7f);                                                                                                  // pluck: мягче
    // ---- клипы по сценам: 0 Intro, 1 Build, 2 Drop, 3 Break, 4 Drop 2, 5 Outro
    for (int s = 0; s < 6; s++) notes(*this, 3, s, pad(s == 3 ? 12 : 0));
    notes(*this, 4, 0, arp(false)); notes(*this, 4, 1, arp(true)); notes(*this, 4, 2, arp(false)); notes(*this, 4, 4, arp(true)); notes(*this, 4, 5, arp(false));
    notes(*this, 0, 1, drums(0)); notes(*this, 0, 2, drums(1)); notes(*this, 0, 4, drums(2));
    notes(*this, 1, 2, bass(false)); notes(*this, 1, 4, bass(true));
    notes(*this, 2, 2, lead(false)); notes(*this, 2, 3, lead(true)); notes(*this, 2, 4, lead(false));
    { V l, r; riser(l, r, false); putStereo(*this, 5, 1, l, r); V l2, r2; riser(l2, r2, true); putStereo(*this, 5, 3, l2, r2); }
    // ---- эффекты и посылы
    setEffect(1, 0, 0); cmd(OP_FX_SET, 1, 0, 0, 0.62f, 0);                                                          // бас: фильтр
    cmd(OP_MOD_SET, 1, 0, 0, 1, 0); cmd(OP_MOD_SET, 1, 0, 1, 0.3f, 0); cmd(OP_MOD_SET, 1, 0, 3, 1, 0);
    cmd(OP_ROUTE_SET, 1, 0, 0 | (6 << 2) | (0 << 5) | (0 << 7), 0.28f, 0);                                          // LFO -> cutoff
    setEffect(3, 0, 5); setEffect(3, 1, 12); cmd(OP_FX_SET, 3, 1, 1, 0.35f, 0);                                     // пэд
    cmd(OP_TRK_SET, 2, 2, 0, 0.3f, 0); cmd(OP_TRK_SET, 2, 3, 0, 0.25f, 0);                                          // лид: Send A (reverb), Send B (delay)
    cmd(OP_TRK_SET, 3, 2, 0, 0.35f, 0); cmd(OP_TRK_SET, 4, 3, 0, 0.35f, 0); cmd(OP_TRK_SET, 5, 2, 0, 0.3f, 0);
    cmd(OP_TRK_SET, 0, 0, 0, 0.67f, 0); cmd(OP_TRK_SET, 1, 0, 0, 0.66f, 0); cmd(OP_TRK_SET, 2, 0, 0, 0.78f, 0);   // фейдеры: ударные тише, остальное подтянуто
    cmd(OP_TRK_SET, 3, 0, 0, 0.7f, 0); cmd(OP_TRK_SET, 4, 0, 0, 0.74f, 0); cmd(OP_TRK_SET, 5, 0, 0, 0.75f, 0);
    cmd(OP_BPM, 0, 0, 0, (float)DEMO_BPM, 0);
    sceneCount = 6;
    // Next/Follow Action: Pad на сцене Intro переходит дальше после 2 проходов (демо механики Follow Action)
    cmd(OP_CLIP_SET, 3, 0, 9, (float)ACT_NEXT, 0); cmd(OP_CLIP_SET, 3, 0, 12, 2.f, 0);
}

}  // namespace mdaw
