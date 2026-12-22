// Generated from the web faceplate layout (CSS px; the images are rendered at 2x).
#pragma once
#include <juce_graphics/juce_graphics.h>
namespace FP {
constexpr int plateW = 1660, plateH = 627;
constexpr int numKnobs = 8;
// knobs: DRIVE, LOW, MID, HIGH, PRES, DEPTH, LEVEL, GATE
const juce::Rectangle<float> knob[8] = { { 857.4f, 431.2f, 52.7f, 52.7f }, { 928.1f, 431.2f, 52.7f, 52.7f }, { 998.8f, 431.2f, 52.7f, 52.7f }, { 1069.6f, 431.2f, 52.7f, 52.7f }, { 1140.3f, 431.2f, 52.7f, 52.7f }, { 1211.0f, 431.2f, 52.7f, 52.7f }, { 1281.8f, 431.2f, 52.7f, 52.7f }, { 1352.5f, 431.2f, 52.7f, 52.7f } };
const juce::Rectangle<float> value[8] = { { 874.8f, 378.9f, 17.9f, 19.7f }, { 945.5f, 378.9f, 17.9f, 19.7f }, { 1016.2f, 378.9f, 17.9f, 19.7f }, { 1087.0f, 378.9f, 17.9f, 19.7f }, { 1157.7f, 378.9f, 17.9f, 19.7f }, { 1228.4f, 378.9f, 17.9f, 19.7f }, { 1299.1f, 378.9f, 17.9f, 19.7f }, { 1369.9f, 378.9f, 17.9f, 19.7f } };
// selector knobs: AMP, MOD, MIC. Their lights sit on a circle round each knob (see Selector).
const juce::Rectangle<float> sel[3] = { { 268.4f, 406.3f, 60.5f, 60.5f }, { 498.6f, 406.3f, 60.5f, 60.5f }, { 711.2f, 406.3f, 60.5f, 60.5f } };
const juce::Rectangle<float> stomp = { 1478.9f, 389.7f, 39.0f, 60.5f };
const juce::Rectangle<float> led = { 1423.5f, 406.3f, 27.3f, 27.3f };
const juce::Rectangle<float> grille = { 106.1f, 107.8f, 1447.8f, 214.6f };
}
