#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Common/Params.h"

namespace mrp
{
    struct Pal
    {
        static inline const juce::Colour yellow     { 0xfff7c71e };
        static inline const juce::Colour yellowHi   { 0xffffdf5c };
        static inline const juce::Colour yellowLo   { 0xffd9a20a };
        static inline const juce::Colour yellowDeep { 0xffb88405 };
        static inline const juce::Colour ink        { 0xff231a02 };
        static inline const juce::Colour inkSoft    { 0xff5a4405 };
        static inline const juce::Colour screen     { 0xff0b0c10 };
        static inline const juce::Colour screenEdge { 0xff2a2c34 };
        static inline const juce::Colour text       { 0xfff3f1ea };
        static inline const juce::Colour textDim    { 0xffa3a6b0 };
        static inline const juce::Colour ledGreen   { 0xff36f07a };
        static inline const juce::Colour ledRed     { 0xffff4040 };
        static inline const juce::Colour ice        { 0xff7fe6ff };

        // kolorowa skala (0..1): niebieski -> turkus -> zieleń -> pomarańcz -> czerwień -> magenta
        static juce::Colour scale (float t);
        static juce::Colour group (int g);
    };

    juce::Font uiFont (float h, bool bold = false);
    juce::Point<float> angleDir (float a);

    void fillAngularMetal (juce::Graphics&, juce::Point<float> c, float r, float base, float amp, juce::Colour tint = juce::Colours::white);
    void drawMLogo (juce::Graphics&, juce::Rectangle<float> area, float shine);
    void drawScrew (juce::Graphics&, juce::Point<float> c, float r, float angle);
    void drawWoodFrame (juce::Graphics&, juce::Rectangle<float> outer, float thickness);
    void drawYellowPanel (juce::Graphics&, juce::Rectangle<float> r);
    void drawSection (juce::Graphics&, juce::Rectangle<float> r, const juce::String& title);
    void drawScreen (juce::Graphics&, juce::Rectangle<float> r, float corner = 8.0f);
    void drawGlow (juce::Graphics&, juce::Rectangle<float> r, juce::Colour c, float radius);
    void drawSilverKnob (juce::Graphics&, juce::Point<float> c, float R, float angle, bool hover, juce::Colour pointer);
    void drawEngraved (juce::Graphics&, const juce::String& text, juce::Rectangle<float> r, float size, juce::Justification j = juce::Justification::centred, bool bold = true);
}
