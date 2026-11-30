// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (c) 2026 Egor Khindikaynen (Nota). See LICENSES/ for license terms.
//
// engine-bench — measures one engine scenario through the public C ABI and prints
// one CSV row. Built and driven by scripts/bench-engine.sh, which links it against
// each engine build being compared (so it only uses functions every compared build
// exports — keep it to long-standing ABI).
//
//   engine-bench idle
//   engine-bench <audio|inst|keyed> <tracks> <offline|rt|export> <clip.wav> [block]
//
// idle     — engine created, nothing playing: process CPU over 5 s (% of one core).
// audio    — <tracks> audio tracks, each a WAV clip + Reverb.
// inst     — <tracks> instrument tracks (Nota Synth), each a MIDI clip of chords.
// keyed    — audio tracks as above; every track after the first also gets a Compressor keyed
//            off the first (sidechain pumping: the keyed tracks render after their key, #676).
// offline  — 10 s rendered back-to-back in <block>-frame blocks (default 512; a bounce).
// rt       — the same blocks paced like a <block> @ 48 kHz device callback, through
//            nota_engine_render_device_block when the build exports it (the callback's
//            own path), else nota_engine_render_offline (builds before it existed).
// export   — offline in <block>-frame chunks (default 8192, the app's AudioExporter and
//            TrackFreezer) with 2 ms between chunks, where the app encodes the last one.
//            wall_ms_per_s counts the render calls only.
//
// Row: scenario,tracks,mode,block,cpu_ms_per_s,wall_ms_per_s,cpu_pct,misses
// (per second of audio; misses = rt blocks that took longer than their buffer period;
// idle reports cpu_pct only).

#include "nota/nota_engine.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#define NOMINMAX
#include <windows.h>

namespace {

double processCpuSeconds() {
    FILETIME created{}, exited{}, kernel{}, user{};
    GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user);
    ULARGE_INTEGER k{}, u{};
    k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime; u.HighPart = user.dwHighDateTime;
    return (k.QuadPart + u.QuadPart) * 1e-7;
}

int usage() {
    std::fprintf(stderr, "usage: engine-bench idle | engine-bench <audio|inst|keyed> <tracks> <offline|rt> <clip.wav> [block]\n");
    return 2;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) return usage();
    const std::string scenario = argv[1];
    using Clock = std::chrono::steady_clock;

    NotaEngine* e = nota_engine_create();
    if (!e) return 1;

    if (scenario == "idle") {
        std::this_thread::sleep_for(std::chrono::seconds(1)); // let threads settle
        const double c0 = processCpuSeconds();
        const auto t0 = Clock::now();
        std::this_thread::sleep_for(std::chrono::seconds(5));
        const double wall = std::chrono::duration<double>(Clock::now() - t0).count();
        std::printf("idle,0,idle,,,,%.1f,\n", 100.0 * (processCpuSeconds() - c0) / wall);
        nota_engine_destroy(e);
        return 0;
    }

    if (argc < 5) return usage();
    const int tracks = std::atoi(argv[2]);
    const std::string mode = argv[3];
    const char* clip = argv[4];
    if ((scenario != "audio" && scenario != "inst" && scenario != "keyed" && scenario != "mapped") || (mode != "offline" && mode != "rt" && mode != "export") ||
        tracks <= 0)
        return usage();

    int32_t master = -1, lane = -1;
    if (scenario == "mapped") {
        master = nota_engine_master_track_id(e);
        lane = nota_track_add_automation_lane(e, master, 6, -1, -1);
        const NotaAutomationPoint initial[] = {{0, 120, 0}, {16, 120, 0}};
        if (lane < 0 || nota_track_automation_set_points(e, master, lane, initial, 2) != NOTA_OK) return 3;
    }
    int32_t key = -1; // keyed: the first track
    for (int i = 0; i < tracks; ++i) {
        if (scenario == "audio" || scenario == "keyed" || scenario == "mapped") {
            const int32_t t = nota_engine_add_audio_track(e);
            auto index = nota_track_add_audio_clip(e, t, clip, 0.0);
            if (index < 0) return 4;
            if (scenario == "mapped") {
                if (nota_clip_set_warp(e, t, index, 1, 5) != NOTA_OK ||
                    nota_clip_set_warp_length(e, t, index, 16) != NOTA_OK) return 5;
            }
            nota_track_add_builtin_device(e, t, 2); // Reverb
            if (scenario == "keyed") {
                if (i == 0) key = t;
                else nota_device_set_sidechain_source(e, t, nota_track_add_builtin_device(e, t, 1), key); // Compressor
            }
        } else {
            const int32_t t = nota_engine_add_instrument_track(e);
            const int32_t c = nota_track_add_midi_clip(e, t, 0.0, 32.0);
            std::vector<NotaNoteData> notes;
            for (int beat = 0; beat < 32; ++beat)
                for (int k : {0, 4, 7}) { // a triad on every beat, root moving with the track
                    NotaNoteData n;
                    std::memset(&n, 0, sizeof n);
                    n.pitch = 48 + (i % 12) + k;
                    n.start_beat = beat;
                    n.length_beats = 0.9;
                    n.velocity = 0.8f;
                    notes.push_back(n);
                }
            nota_clip_set_notes(e, t, c, notes.data(), (int32_t)notes.size());
        }
    }

    if (scenario == "mapped") {
        HMODULE module = GetModuleHandleW(L"nota_engine.dll");
        auto begin = reinterpret_cast<decltype(&nota_tempo_mapping_begin)>(GetProcAddress(module, "nota_tempo_mapping_begin"));
        auto preview = reinterpret_cast<decltype(&nota_tempo_mapping_preview)>(GetProcAddress(module, "nota_tempo_mapping_preview"));
        auto finish = reinterpret_cast<decltype(&nota_tempo_mapping_finish)>(GetProcAddress(module, "nota_tempo_mapping_finish"));
        if (begin && preview && finish) {
            NotaTempoMappingPreview p{};
            auto handle = begin(e, 8);
            if (!handle || preview(e, handle, 4.25, &p) != NOTA_OK || finish(e, handle, 1) != NOTA_OK)
                return 6;
        } else {
            constexpr float before = 480.0f / 4.25f, after = 480.0f / 3.75f;
            const NotaAutomationPoint equivalent[] = {
                {0, before, 0}, {8, before, 0}, {8, after, 0}, {16, after, 0}, {16, 120, 0}};
            if (nota_track_automation_set_points(e, master, lane, equivalent, 5) != NOTA_OK) return 7;
        }
    }
    const bool chunked = mode == "export";
    const int block = argc > 5 ? std::atoi(argv[5]) : chunked ? 8192 : 512, rate = 48000, seconds = 10;
    if (block <= 0) return usage();
    std::vector<float> buf((size_t)block * 2);
    nota_engine_render_offline_at(e, buf.data(), block, rate); // prepares every node at the rate
    nota_transport_play(e);

    const bool paced = mode == "rt";
    using RenderFn = NotaResult (*)(NotaEngine*, float*, int32_t);
    RenderFn render = nota_engine_render_offline;
    if (paced)
        if (auto f = GetProcAddress(GetModuleHandleW(L"nota_engine.dll"), "nota_engine_render_device_block")) render = (RenderFn)f;
    const double periodS = (double)block / rate;
    int misses = 0;
    const double c0 = processCpuSeconds();
    const auto t0 = Clock::now();
    auto next = t0;
    double rendering = 0;
    for (int f = 0; f < seconds * rate; f += block) {
        const auto b0 = Clock::now();
        render(e, buf.data(), block);
        const double took = std::chrono::duration<double>(Clock::now() - b0).count();
        rendering += took;
        if (took > periodS) ++misses;
        if (chunked) std::this_thread::sleep_for(std::chrono::milliseconds(2));
        if (paced) {
            next += std::chrono::microseconds((int64_t)block * 1000000 / rate);
            std::this_thread::sleep_until(next);
        }
    }
    const double wall = chunked ? rendering : std::chrono::duration<double>(Clock::now() - t0).count();
    const double cpu = processCpuSeconds() - c0;
    std::printf("%s,%d,%s,%d,%.1f,%.1f,%.1f,%d\n", scenario.c_str(), tracks, mode.c_str(), block,
        1000.0 * cpu / seconds, 1000.0 * wall / seconds, 100.0 * cpu / wall, paced ? misses : 0);
    nota_engine_destroy(e);
    return 0;
}
