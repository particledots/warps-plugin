// The control list and a saved state, written from the code of version 0.2.0 (before the restyle) and compared by WarpsCheck.
// Used by Check.cpp and by the one-off program that wrote the golden files from the unmodified 0.2.0 sources.
#pragma once

#include <cmath>
#include <cstdio>
#include <juce_audio_processors/juce_audio_processors.h>

namespace Golden
{
    template <typename Proc>
    std::vector<juce::RangedAudioParameter*> allParams (Proc& proc)
    {
        std::vector<juce::RangedAudioParameter*> v;
        for (auto* base : proc.getParameters())
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base))
                v.push_back (p);
        return v;
    }

    template <typename Proc>
    juce::RangedAudioParameter* param (Proc& proc, const char* id)
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (id));
        jassert (p != nullptr);
        return p;
    }

    inline float realValue (juce::RangedAudioParameter* p) { return p->convertFrom0to1 (p->getValue()); }
    inline void setReal (juce::RangedAudioParameter* p, float v) { p->setValueNotifyingHost (p->convertTo0to1 (v)); }

    template <typename Proc>
    juce::StringArray dumpLayout (Proc& proc)
    {
        juce::StringArray out;
        for (auto* p : allParams (proc))
        {
            const char* type = dynamic_cast<juce::AudioParameterChoice*> (p) ? "choice"
                             : dynamic_cast<juce::AudioParameterBool*> (p)   ? "bool"
                             : dynamic_cast<juce::AudioParameterInt*> (p)    ? "int" : "float";
            const auto range = p->getNormalisableRange();
            juce::String line;
            line << p->paramID << "|" << p->getName (100) << "|v" << p->getVersionHint() << "|" << type
                 << "|" << juce::String::formatted ("%.6g %.6g %.6g %.6g", range.start + 0.0f, range.end + 0.0f, range.interval + 0.0f, range.skew + 0.0f)
                 << "|default " << juce::String::formatted ("%.6g", std::round (p->convertFrom0to1 (p->getDefaultValue()) * 1.0e4f) / 1.0e4f + 0.0f);
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p))
                line << "|" << c->choices.joinIntoString (";");
            out.add (line);
        }
        return out;
    }

    // Every control set away from its default (so loading the state shows every control)
    template <typename Proc>
    void setEverything (Proc& p)
    {
        setReal (param (p, "level1"), 0.71f);     setReal (param (p, "level2"), 0.33f);
        setReal (param (p, "algorithm"), 0.62f);  setReal (param (p, "timbre"), 0.18f);
        setReal (param (p, "osc_note"), 72.5f);   setReal (param (p, "osc_tune"), -3.5f);
        setReal (param (p, "follow_midi"), 0.0f); setReal (param (p, "pitch_snap"), 2.0f);
        setReal (param (p, "carrier"), 2.0f);     setReal (param (p, "mode"), 1.0f);
        setReal (param (p, "input_source"), 2.0f); setReal (param (p, "output_mode"), 1.0f);
    }

    template <typename Proc>
    void writeGoldenFiles (const juce::File& dir)
    {
        dir.createDirectory();
        Proc proc;
        dir.getChildFile ("layout-0.2.0.txt").replaceWithText (dumpLayout (proc).joinIntoString ("\n") + "\n");
        setEverything (proc);
        juce::MemoryBlock mb;
        proc.getStateInformation (mb);
        if (auto xml = proc.getXmlFromBinary (mb.getData(), (int) mb.getSize()))
            dir.getChildFile ("state-0.2.0.xml").replaceWithText (xml->toString());
        std::printf ("golden files written to %s\n", dir.getFullPathName().toRawUTF8());
    }
}
