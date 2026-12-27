#include "expanded/data/fish_swims.hpp"

namespace expanded::fish_swim {

// clang-format off

// Each fish swims as the one it is likest, its jaw, fins and hair as the disc moves them where that is told (Original).
const std::vector<Rig> &Rigs() {
    static const std::vector<Rig> rigs = {
        // Bobo: sea bream
        {"f01a", {1, 2, 3, 4, 7}, 8, {{{9}, {10}}}, 0, {{
             // cruise
             {.seconds = 1.3, .frames = 40, .beats = 2, .envelope = {0.026, -0.1, 0.215}, .wave = 1, .tail = 1.2,
              .pitch = {0, 1, 1}, .bob = {0, 0.15, 1, 0.2}, .jaw = {-6, 5, 1},
              .fins = {{.sweep = {44, 8, 2, 0.1}, .lift = {18, 8, 2, 0.35}, .twist = {20}}}},
             // chase
             {.seconds = 0.8, .frames = 32, .beats = 2, .envelope = {0.034, -0.12, 0.265}, .wave = 0.95, .tail = 1.25,
              .jaw = {-10},
              .fins = {{.sweep = {66, 4, 2}, .lift = {14, 4, 2, 0.2}}}},
             // hover
             {.seconds = 2.4, .frames = 64, .envelope = {0.008, -0.03, 0.085}, .wave = 0.9, .tail = 1.4,
              .pitch = {1, 1.5, 1, 0.3}, .bob = {0, 0.3, 1}, .jaw = {-4, 7, 2},
              .fins = {{.sweep = {34, 26, 3}, .lift = {12}, .twist = {35, -35, 3, 0.25}, .alt = 0.5}}},
         }}},
        // Gobbler: grouper
        {"f02a", {1, 2, 15, 16, 17, 18, 19}, 8, {{{9}, {10}}}, 0, {{
             // cruise
             {.seconds = 1.7, .frames = 48, .beats = 2, .envelope = {0.02, -0.09, 0.2}, .wave = 0.95, .tail = 1.3,
              .bob = {0, 0.15, 1}, .jaw = {-2, 9, 1},
              .fins = {{.sweep = {34, 20, 1, 0.1}, .lift = {12}, .twist = {25, -25, 1, 0.35}}}},
             // chase
             {.seconds = 0.95, .frames = 36, .beats = 2, .envelope = {0.034, -0.13, 0.27}, .wave = 0.9, .tail = 1.3,
              .jaw_original = {1, 2},
              .fins = {{.sweep = {60, 4, 2}, .lift = {14, 4, 2, 0.2}}}},
             // hover
             {.seconds = 3, .frames = 72, .envelope = {0.006, -0.03, 0.085}, .wave = 0.85, .tail = 1.5,
              .pitch = {2, 1.5, 1, 0.2}, .bob = {0, 0.3, 1}, .jaw = {0, 14, 2},
              .fins = {{.sweep = {26, 30, 2}, .lift = {12}, .twist = {35, -35, 2, 0.25}, .alt = 0.5}}},
         }}},
        // Nonky: carp
        {"f03a", {1, 2, 3, 4, 5, 6, 7}, 11, {{{8}, {10}}}, 0, {{
             // cruise
             {.seconds = 1.6, .frames = 48, .beats = 2, .envelope = {0.03, -0.09, 0.205}, .wave = 0.88, .tail = 1.15,
              .bob = {0, 0.15, 1}, .jaw = {-4, 4, 1},
              .fins = {{.sweep = {40, 12, 1}, .lift = {22, 12, 1, 0.25}, .twist = {25}}}},
             // chase
             {.seconds = 0.95, .frames = 36, .beats = 2, .envelope = {0.04, -0.12, 0.255}, .wave = 0.85, .tail = 1.15,
              .jaw = {-8},
              .fins = {{.sweep = {64, 4, 2}, .lift = {22, 4, 2, 0.2}}}},
             // hover
             {.seconds = 2.8, .frames = 72, .envelope = {0.008, -0.02, 0.07}, .wave = 0.75, .tail = 1.3,
              .pitch = {-3, 2, 1, 0.1}, .bob = {0, 0.3, 1}, .jaw = {2, 10, 3},
              .fins = {{.sweep = {32, 28, 2}, .lift = {12}, .twist = {35, -35, 2, 0.25}, .alt = 0.5}}},
         }}},
        // Kaiji: sailfish
        {"f04a", {1, 2, 3, 4, 5, 6, 7}, 11, {{{8}, {10}}}, 0, {{
             // cruise
             {.seconds = 0.95, .frames = 40, .beats = 2, .envelope = {0.012, -0.05, 0, 0.19}, .wave = 1.4, .tail = 1.55,
              .jaw = {-14},
              .fins = {{.sweep = {58, 4, 1}, .lift = {18, 4, 1, 0.2}}}},
             // chase
             {.seconds = 0.52, .frames = 32, .beats = 2, .envelope = {0.012, -0.055, 0, 0.225}, .wave = 1.35, .tail = 1.6,
              .pitch = {0, 0.6, 1}, .jaw = {-18},
              .fins = {{.sweep = {80, 1, 1}, .lift = {20, 1, 1, 0.2}}}},
             // hover
             {.seconds = 2.6, .frames = 64, .beats = 2, .envelope = {0.005, -0.02, 0, 0.075}, .wave = 1.2, .tail = 1.7,
              .roll = {0, 3, 1}, .bob = {0, 0.25, 1}, .jaw = {-12, 4, 1},
              .fins = {{.sweep = {30, 8, 1, 0.25}, .lift = {14, 12, 1}, .twist = {90, 8, 1, 0.25}}}},
         }}},
        // Baku Baku: largemouth bass
        {"f05a", {1, 2, 3, 4, 5, 6, 7}, 11, {{{8}, {10}}, {{12}, {14}}}, 0, {{
             // cruise
             {.seconds = 1.5, .frames = 48, .beats = 2, .envelope = {0.024, -0.09, 0.2}, .wave = 0.95, .tail = 1.25,
              .bob = {0, 0.15, 1}, .jaw = {-8, 6, 1},
              .fins = {{.sweep = {48, 10, 2, 0.1}, .lift = {16, 10, 2, 0.35}, .twist = {15}},
                       {.sweep = {52, 6, 2, 0.35}, .lift = {26, 6, 2, 0.6}}}},
             // chase
             {.seconds = 0.94, .frames = 40, .beats = 2, .envelope = {0.036, -0.13, 0.27}, .wave = 0.9, .tail = 1.25,
              .jaw_original = {1, 2},
              .fins = {{.sweep = {62, 4, 2}, .lift = {14, 4, 2, 0.2}},
                       {.sweep = {66, 4, 2, 0.3}, .lift = {24, 4, 2, 0.5}}}},
             // hover
             {.seconds = 2.6, .frames = 72, .envelope = {0.006, -0.03, 0.08}, .wave = 0.85, .tail = 1.5,
              .pitch = {2, 1.5, 1, 0.2}, .bob = {0, 0.3, 1}, .jaw = {-6, 9, 2},
              .fins = {{.sweep = {34, 28, 3}, .lift = {12}, .twist = {35, -35, 3, 0.25}, .alt = 0.5},
                       {.sweep = {40, 16, 3, 0.25}, .lift = {24}, .twist = {20, -20, 3, 0.5}, .alt = 0.5}}},
         }}},
        // Mardan Garayan: parrotfish, on its pectorals
        {"f06a", {1, 2, 15, 16, 17, 18, 19}, 20, {{{21, 22, 23}, {27, 28, 29}}, {{31, 33, 34}, {38, 39, 40}}}, 0, {{
             // cruise
             {.seconds = 2.8, .frames = 90, .beats = 2, .envelope = {0.01, -0.04, 0.13}, .wave = 1.1, .tail = 1.35,
              .pitch = {0, 1.5, 4, 0.25}, .bob = {0, 0.35, 4, 0.02}, .jaw_original = {0, 3},
              .fins = {{.sweep = {22, 8, 4, 0.25}, .lift = {6, 42, 4}, .twist = {90, 26, 4, 0.25}, .lag = 0.09, .tip = 0.4},
                       {.lift = {0, 5, 4}, .lag = 0.1, .tip = 0.9}}},
             // chase
             {.seconds = 0.94, .frames = 36, .beats = 2, .envelope = {0.026, -0.1, 0.23}, .wave = 1, .tail = 1.35,
              .jaw_original = {1, 2},
              .fins = {{.sweep = {62, 6, 2}, .lift = {12, 6, 2, 0.2}, .lag = 0.1, .tip = 0.7},
                       {.lift = {-6, 5, 2}, .lag = 0.12, .tip = 1}}},
             // hover
             {.seconds = 2.34, .frames = 72, .envelope = {0.006, -0.03, 0.1}, .wave = 0.95, .tail = 1.5,
              .pitch = {1, 1.5, 1, 0.3}, .bob = {0, 0.35, 1}, .jaw_original = {6, 2},
              .fins = {{.sweep = {28, 8, 3, 0.25}, .lift = {8, 26, 3}, .twist = {90, 26, 3, 0.25}, .alt = 0.5, .lag = 0.09, .tip = 0.4},
                       {.lift = {0, 7, 1}, .lag = 0.1, .tip = 0.9}}},
         }}},
        // Gummy: guppy
        {"f07a", {1, 7, 8, 9, 10, 11, 12}, 13, {{{33, 34}, {29, 30}}, {{14}}, {{15}}}, 0, {{
             // cruise
             {.seconds = 1.2, .frames = 48, .beats = 3, .envelope = {0.022, -0.08, 0.165}, .wave = 0.85, .tail = 1.5, .burst = {-0.15, 0.3, 1, 0.1},
              .bob = {0, 0.2, 1}, .jaw = {-6, 5, 1},
              .fins = {{.sweep = {40, 20, 3}, .lift = {12}, .twist = {30, -30, 3, 0.25}},
                       {.wag = {0, 14, 3, 0.2}},
                       {.wag = {0, 14, 3, 0.1}}}},
             // chase
             {.seconds = 0.7, .frames = 36, .beats = 3, .envelope = {0.032, -0.1, 0.22}, .wave = 0.8, .tail = 1.5,
              .jaw = {-10},
              .fins = {{.sweep = {66, 4, 3}, .lift = {14, 4, 3, 0.2}},
                       {.wag = {0, 16, 3, 0.2}, .rake = {-14}},
                       {.wag = {0, 16, 3, 0.1}, .rake = {14}}}},
             // hover
             {.seconds = 2.2, .frames = 72, .beats = 2, .envelope = {0.006, -0.03, 0.085}, .wave = 0.7, .tail = 1.8,
              .pitch = {3, 2, 1, 0.2}, .bob = {0, 0.3, 1}, .jaw = {-4, 9, 2},
              .fins = {{.sweep = {30, 26, 5}, .lift = {12}, .twist = {35, -35, 5, 0.25}, .alt = 0.5},
                       {.wag = {0, 10, 4}},
                       {.wag = {0, 10, 4, 0.3}}}},
         }}},
        // Niler: piranha
        {"f08a", {9, 11, 12, 13, 14, 15, 16}, 17, {{{23, 24}, {27, 28}}, {{18}, {20}}}, 0, {{
             // cruise
             {.seconds = 1.3, .frames = 48, .beats = 2, .envelope = {0.014, -0.07, 0.185}, .wave = 1.15, .tail = 1.4,
              .bob = {0, 0.15, 2}, .jaw = {-3, 3, 1},
              .fins = {{.sweep = {42, 20, 2, 0.1}, .lift = {12}, .twist = {27.5, -27.5, 2, 0.35}},
                       {.sweep = {0, 5, 2, 0.1}, .lift = {0, 5, 2, 0.3}}}},
             // chase
             {.seconds = 0.46, .frames = 32, .beats = 2, .envelope = {0.02, -0.1, 0.24}, .wave = 1.1, .tail = 1.4,
              .jaw = {9, 9, 1},
              .fins = {{.sweep = {62, 4, 2}, .lift = {6, 4, 2, 0.2}},
                       {.sweep = {-10}, .lift = {-6, 4, 2}}}},
             // hover
             {.seconds = 2, .frames = 64, .envelope = {0.004, -0.03, 0.09}, .wave = 1, .tail = 1.6,
              .pitch = {-2, 1.5, 1, 0.3}, .bob = {0, 0.25, 1}, .jaw = {0, 7, 2},
              .fins = {{.sweep = {30, 30, 3}, .lift = {12}, .twist = {35, -35, 3, 0.25}, .alt = 0.5},
                       {.sweep = {0, 8, 2, 0.1}, .lift = {4, 8, 2, 0.3}, .alt = 0.5}}},
         }}},
        // Umadakara: a horse's fins and legs, as the disc moves them, on a salmon's body
        {"f10a", {5, 6, 7, 8, 9, 10, 11, 13}, 29, {{{26}, {28}}, {{14, 15}, {18, 19}}, {{20, 21}, {24, 25}}}, 0, {{
             // cruise
             {.seconds = 1.7, .frames = 60, .beats = 2, .envelope = {0.026, -0.09, 0.2}, .wave = 0.92, .tail = 1.2,
              .bob = {0, 0.15, 1}, .jaw_original = {0, 2},
              .fins = {{.original = {0, 2}},
                       {.original = {0, 2}},
                       {.original = {0, 2}}}},
             // chase
             {.seconds = 0.94, .frames = 40, .beats = 2, .envelope = {0.036, -0.13, 0.275}, .wave = 0.88, .tail = 1.2,
              .jaw_original = {1, 2},
              .fins = {{.original = {1, 2}},
                       {.original = {1, 2}},
                       {.original = {1, 2}}}},
             // hover
             {.seconds = 2.34, .frames = 72, .beats = 2, .envelope = {0.008, -0.035, 0.095}, .wave = 0.85, .tail = 1.3,
              .pitch = {1, 1.5, 1, 0.2}, .bob = {0, 0.3, 1}, .jaw_original = {6, 2},
              .fins = {{.original = {6, 2}},
                       {.original = {6, 2}},
                       {.original = {6, 2}}}},
         }}},
        // Tarton: boxfish
        {"f11a", {1, 2, 3, 4, 5}, 6, {{{7, 8}, {11, 12}}, {{13}, {15}}}, 0, {{
             // cruise
             {.seconds = 1.2, .frames = 48, .beats = 2, .envelope = {0.004, -0.05, 0.165}, .wave = 3, .tail = 1.5,
              .roll = {0, 2, 2, 0.2}, .jaw = {-6, 5, 1},
              .fins = {{.sweep = {34, 26, 2}, .lift = {12}, .twist = {35, -35, 2, 0.25}, .lag = 0.09, .tip = 0.4},
                       {.sweep = {38, 22, 2, 0.5}, .lift = {18}, .twist = {25, -25, 2, 0.75}}}},
             // chase
             {.seconds = 0.6, .frames = 32, .beats = 2, .envelope = {0.006, -0.07, 0.215}, .wave = 2.6, .tail = 1.5,
              .roll = {0, 3, 2, 0.2}, .jaw = {-8},
              .fins = {{.sweep = {58, 8, 2}, .lift = {10, 8, 2, 0.2}, .lag = 0.1, .tip = 0.6},
                       {.sweep = {58, 6, 2, 0.3}, .lift = {18, 6, 2, 0.5}}}},
             // hover
             {.seconds = 2, .frames = 72, .envelope = {0.002, -0.02, 0.075}, .wave = 3, .tail = 1.6,
              .pitch = {1, 2, 1, 0.2}, .roll = {0, 2, 1}, .bob = {0, 0.3, 1}, .jaw = {-2, 8, 2},
              .fins = {{.sweep = {28, 30, 4}, .lift = {12}, .twist = {35, -35, 4, 0.25}, .alt = 0.5, .lag = 0.09, .tip = 0.4},
                       {.sweep = {34, 24, 4, 0.25}, .lift = {18}, .twist = {25, -25, 4, 0.5}, .alt = 0.5}}},
         }}},
        // Piccoly: a stiff body driven by the ripple down the leaf on its head
        {"f12a", {1, 2, 3, 4, 5, 6, 7}, 8, {{{16, 17, 18}, {22, 23, 24}}, {{9, 10, 12, 13, 14, 15}}}, 0, {{
             // cruise
             {.seconds = 1.7, .frames = 60, .beats = 2, .envelope = {0.012, -0.022, 0.038}, .wave = 1.6, .tail = 1.1, .phase = 0.5,
              .roll = {0, 2.5, 2, 0.55}, .bob = {0, 0.25, 1}, .jaw = {-6, 5, 1},
              .fins = {{.lift = {-7, 3, 2}, .twist = {14, 5, 2, 0.1}, .lag = 0.12, .tip = 0.9},
                       {.ribbon = {0, 2, 0.72, 26, 50, 4}}}},
             // chase
             {.seconds = 1.2, .frames = 60, .beats = 3, .envelope = {0.016, -0.03, 0.05}, .wave = 1.5, .tail = 1.1, .phase = 0.5,
              .roll = {0, 3, 3, 0.55}, .jaw = {-10},
              .fins = {{.lift = {-7, 3, 2}, .twist = {38, 5, 2, 0.1}, .lag = 0.14, .tip = 0.8},
                       {.ribbon = {1, 3, 0.76, 27, 49, 4}}}},
             // hover
             {.seconds = 2.8, .frames = 72, .envelope = {0.006, -0.012, 0.024}, .wave = 1.5, .tail = 1.2, .phase = 0.5,
              .pitch = {4, 2, 1, 0.2}, .roll = {0, 2, 2, 0.55}, .bob = {0, 0.5, 1}, .jaw = {-4, 7, 2},
              .fins = {{.lift = {-9, 6, 1}, .twist = {0, 16, 2, 0.1}, .alt = 0.5, .lag = 0.12, .tip = 0.9},
                       {.ribbon = {6, 2, 0.68, 18, 40, 5}}}},
         }}},
        // Bon: pufferfish
        {"f13a", {15, 16, 17, 18}, 20, {{{21}, {23}}}, 24, {{
             // cruise
             {.seconds = 1.2, .frames = 60, .envelope = {0.004, -0.03, 0.085}, .wave = 1.3, .tail = 1.5,
              .roll = {0, 2, 1, 0.1}, .bob = {0, 0.15, 1}, .jaw = {-4, 5, 1},
              .fins = {{.sweep = {24, 8, 5, 0.25}, .lift = {0, 30, 5}, .twist = {90, 34, 5, 0.25}}},
              .crest = {0, 3, 1}},
             // chase
             {.seconds = 0.75, .frames = 48, .beats = 2, .envelope = {0.012, -0.07, 0.2}, .wave = 1, .tail = 1.4,
              .roll = {0, 3, 1}, .jaw = {-6},
              .fins = {{.sweep = {38, 8, 4, 0.25}, .lift = {4, 34, 4}, .twist = {90, 34, 4, 0.25}}}},
             // hover
             {.seconds = 2, .frames = 80, .envelope = {0.002, -0.02, 0.055}, .wave = 1.2, .tail = 1.6,
              .pitch = {2, 3, 1, 0.2}, .roll = {0, 3, 1, 0.1}, .bob = {0, 0.4, 1}, .jaw = {-2, 10, 2},
              .fins = {{.sweep = {10, 8, 6, 0.25}, .lift = {0, 28, 6}, .twist = {90, 30, 6, 0.25}, .alt = 0.5}},
              .crest = {0, 5, 1}},
         }}},
        // Hamahama: hammerhead shark
        {"f14a", {20, 21, 22, 23, 24, 25, 26}, 27, {{{28, 29}, {32, 33}}}, 0, {{
             // cruise
             {.seconds = 1.9, .frames = 56, .envelope = {0.048, -0.12, 0.235}, .wave = 0.95, .tail = 1.2,
              .roll = {0, 5, 1, 0.1}, .jaw_original = {0, 2},
              .fins = {{.sweep = {4, 3, 1}, .lift = {4, 4, 1, 0.1}, .twist = {0, 5, 1, 0.25}, .alt = 0.5, .tip = 0.8}}},
             // chase
             {.seconds = 0.56, .frames = 36, .envelope = {0.034, -0.09, 0.185}, .wave = 0.85, .tail = 1.2,
              .roll = {0, 3, 1, 0.1}, .jaw = {9, 5, 1},
              .fins = {{.sweep = {20, 3, 1}, .lift = {10, 4, 1, 0.1}, .twist = {0, 5, 1, 0.25}, .alt = 0.5, .tip = 0.8}}},
             // hover
             {.seconds = 3.2, .frames = 72, .envelope = {0.03, -0.08, 0.155}, .wave = 0.9, .tail = 1.3,
              .roll = {0, 7, 1, 0.1}, .bob = {0, 0.3, 2}, .jaw = {-1, 4, 1},
              .fins = {{.sweep = {-2, 4, 1}, .lift = {0, 9, 1, 0.1}, .twist = {0, 8, 1, 0.25}, .alt = 0.5, .tip = 0.9}}},
         }}},
        // Negie: lanternfish with a screw for a body
        {"f15a", {2, 3, 4, 5, 6, 7}, 8, {{{11, 12, 13}, {17, 18, 19}}}, 0, {{
             // cruise
             {.seconds = 1.86, .frames = 64, .beats = 2, .envelope = {0.01, -0.06, 0.175}, .wave = 1.3, .tail = 1.2,
              .jaw = {-4, 5, 1},
              .fins = {{.lift = {-15, 6, 2}, .twist = {26, 9, 2, 0.1}, .lag = 0.12, .tip = 0.8}},
              .twist = {{0}, {44.5, 44.5, 2}, {0}, {0}, {0}, {0}}, .stretch = {1.125, 0.125, 2}},
             // chase
             {.seconds = 0.94, .frames = 48, .beats = 2, .envelope = {0.016, -0.09, 0.235}, .wave = 1.2, .tail = 1.2,
              .jaw = {6, 4, 1},
              .fins = {{.lift = {-10, 4, 2}, .twist = {48, 7, 2, 0.1}, .lag = 0.12, .tip = 0.6}},
              .twist = {{-1, 15, 2, 0.5}, {-41, 56, 2, 0.5}, {0}, {0}, {0}, {0}}, .stretch = {1, 0.19, 2}},
             // hover
             {.seconds = 2.4, .frames = 72, .envelope = {0.004, -0.03, 0.1}, .wave = 1.1, .tail = 1.3,
              .pitch = {2, 2, 1, 0.2}, .bob = {0, 0.35, 1}, .jaw = {-2, 8, 2},
              .fins = {{.lift = {-18, 8, 2}, .twist = {0, 18, 2, 0.1}, .alt = 0.5, .lag = 0.12, .tip = 0.8}},
              .stretch = {1.2, 0.06, 2}},
         }}},
        // Den: electric ray, on its pectorals
        {"f16a", {1, 2, 3, 4, 5}, 12, {{{6, 7}, {10, 11}}}, 0, {{
             // cruise
             {.seconds = 1.8, .frames = 56, .envelope = {0.01, -0.05, 0.15}, .wave = 0.95, .tail = 1.2,
              .pitch = {0, 3, 1, 0.3}, .bob = {0, 0.55, 1}, .jaw = {-3, 3, 1},
              .fins = {{.sweep = {4, 12, 1, 0.25}, .lift = {0, 34, 1}, .twist = {0, 20, 1, 0.25}, .lag = 0.12, .tip = 0.7}}},
             // chase
             {.seconds = 0.95, .frames = 40, .envelope = {0.018, -0.08, 0.24}, .wave = 0.9, .tail = 1.2,
              .pitch = {0, 4, 1, 0.3}, .bob = {0, 0.6, 1}, .jaw = {5, 3, 1},
              .fins = {{.sweep = {12, 16, 1, 0.25}, .lift = {4, 42, 1}, .twist = {0, 26, 1, 0.25}, .lag = 0.12, .tip = 0.7}}},
             // hover
             {.seconds = 3, .frames = 72, .envelope = {0.006, -0.03, 0.09}, .wave = 0.9, .tail = 1.3,
              .pitch = {2, 2, 1, 0.3}, .bob = {0, 0.45, 1}, .jaw = {-1, 6, 2},
              .fins = {{.sweep = {0, 8, 2, 0.25}, .lift = {-2, 20, 2}, .twist = {0, 14, 2, 0.25}, .alt = 0.5, .lag = 0.12, .tip = 0.8}}},
         }}},
        // Heela: flying fish
        {"f17a", {3, 4, 5, 6, 7, 8}, 27, {{{9, 10, 11}, {15, 16, 17}}, {{18, 19, 20}, {24, 25, 26}}}, 0, {{
             // cruise
             {.seconds = 1, .frames = 44, .beats = 2, .envelope = {0.016, -0.08, 0.19}, .wave = 1.05, .tail = 1.35,
              .jaw = {-6, 4, 1},
              .fins = {{.sweep = {80, 3, 1}, .lift = {-16, 3, 1, 0.2}, .lag = 0.1, .tip = 0.5},
                       {.sweep = {78, 3, 1, 0.3}, .lift = {-2, 3, 1, 0.5}, .lag = 0.1, .tip = 0.5}}},
             // chase
             {.seconds = 0.9, .frames = 60, .beats = 4, .envelope = {0.01, -0.06, 0.16}, .wave = 1.1, .tail = 1.35,
              .pitch = {4, 1.5, 1}, .bob = {0, 0.3, 1, 0.2}, .jaw = {-8},
              .fins = {{.sweep = {6, 2, 1}, .lift = {-10, 3, 1}, .twist = {80, 4, 2}, .lag = 0.05, .tip = 1, .curl = 3},
                       {.sweep = {14, 2, 1}, .lift = {0, 3, 1, 0.1}, .twist = {80, 4, 2, 0.1}, .lag = 0.05, .tip = 1}}},
             // hover
             {.seconds = 2.4, .frames = 72, .envelope = {0.006, -0.03, 0.09}, .wave = 0.95, .tail = 1.5,
              .pitch = {2, 2, 1, 0.2}, .bob = {0, 0.35, 2}, .jaw = {-4, 7, 2},
              .fins = {{.sweep = {14, 6, 2, 0.25}, .lift = {0, 20, 2}, .twist = {80, 14, 2, 0.25}, .lag = 0.1, .tip = 0.6},
                       {.sweep = {20, 5, 2, 0.15}, .lift = {8, 14, 2, -0.1}, .twist = {80, 12, 2, 0.15}, .lag = 0.1, .tip = 0.6}}},
         }}},
        // Baron Garayan: fancy goldfish, on its pectorals
        {"f18a", {1, 2, 15, 16, 17, 18, 19}, 20, {{{21, 22}, {25, 26}}, {{27, 28, 29}, {33, 34, 35}}}, 0, {{
             // cruise
             {.seconds = 1.86, .frames = 56, .envelope = {0.018, -0.06, 0.175}, .wave = 0.95, .tail = 1.45,
              .pitch = {0, 1.5, 2, 0.25}, .roll = {0, 2, 1}, .bob = {0, 0.4, 2, 0.05}, .jaw_original = {0, 2},
              .fins = {{.sweep = {24, 8, 2, 0.25}, .lift = {10, 38, 2}, .twist = {90, 26, 2, 0.25}, .lag = 0.1, .tip = 0.5},
                       {.original = {0, 2}}}},
             // chase
             {.seconds = 0.94, .frames = 40, .beats = 2, .envelope = {0.026, -0.1, 0.235}, .wave = 0.95, .tail = 1.4,
              .jaw_original = {1, 2},
              .fins = {{.sweep = {60, 7, 2}, .lift = {10, 7, 2, 0.2}, .lag = 0.12, .tip = 0.7},
                       {.original = {1, 2}}}},
             // hover
             {.seconds = 3.5, .frames = 84, .envelope = {0.008, -0.03, 0.12}, .wave = 0.85, .tail = 1.6,
              .pitch = {1, 2, 1, 0.3}, .roll = {0, 2, 1, 0.2}, .bob = {0, 0.45, 1}, .jaw_original = {6, 3},
              .fins = {{.sweep = {26, 8, 3, 0.25}, .lift = {10, 24, 3}, .twist = {90, 26, 3, 0.25}, .alt = 0.5, .lag = 0.1, .tip = 0.5},
                       {.original = {6, 3}}}},
         }}},
    };
    return rigs;
}

// clang-format on

} // namespace expanded::fish_swim
