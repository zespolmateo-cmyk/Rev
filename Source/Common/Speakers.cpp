#include "Speakers.h"

namespace mrp
{
    using CT = juce::AudioChannelSet::ChannelType;

    static Speaker speakerFor (CT t)
    {
        Speaker s;
        auto set = [&s] (float az, float el, int g, const char* label) { s.az = az; s.el = el; s.group = g; s.label = label; };
        switch ((int) t)
        {
            case (int) CT::left:              set (-30, 0, gFront, "L"); break;
            case (int) CT::right:             set (30, 0, gFront, "R"); break;
            case (int) CT::leftCentre:        set (-15, 0, gFront, "Lc"); break;
            case (int) CT::rightCentre:       set (15, 0, gFront, "Rc"); break;
            case (int) CT::centre:            set (0, 0, gCenter, "C"); break;
            case (int) CT::LFE:               set (0, -30, gLfe, "LFE"); s.lfe = true; break;
            case (int) CT::LFE2:              set (0, -30, gLfe, "LFE2"); s.lfe = true; break;
            case (int) CT::wideLeft:          set (-60, 0, gWide, "Lw"); break;
            case (int) CT::wideRight:         set (60, 0, gWide, "Rw"); break;
            case (int) CT::leftSurround:      set (-110, 0, gSide, "Ls"); break;
            case (int) CT::rightSurround:     set (110, 0, gSide, "Rs"); break;
            case (int) CT::leftSurroundSide:  set (-90, 0, gSide, "Lss"); break;
            case (int) CT::rightSurroundSide: set (90, 0, gSide, "Rss"); break;
            case (int) CT::leftSurroundRear:  set (-145, 0, gRear, "Lrs"); break;
            case (int) CT::rightSurroundRear: set (145, 0, gRear, "Rrs"); break;
            case (int) CT::centreSurround:    set (180, 0, gRear, "Cs"); break;
            case (int) CT::topFrontLeft:      set (-45, 45, gTopFront, "Ltf"); break;
            case (int) CT::topFrontRight:     set (45, 45, gTopFront, "Rtf"); break;
            case (int) CT::topFrontCentre:    set (0, 45, gTopFront, "Ctf"); break;
            case (int) CT::topMiddle:         set (0, 90, gTopMid, "Tc"); break;
            case (int) CT::topSideLeft:       set (-90, 50, gTopMid, "Ltm"); break;
            case (int) CT::topSideRight:      set (90, 50, gTopMid, "Rtm"); break;
            case (int) CT::topRearLeft:       set (-135, 45, gTopRear, "Ltr"); break;
            case (int) CT::topRearRight:      set (135, 45, gTopRear, "Rtr"); break;
            case (int) CT::topRearCentre:     set (180, 45, gTopRear, "Ctr"); break;
            default:                    set (0, 0, gFront, "?"); break;
        }
        return s;
    }

    SpeakerLayout SpeakerLayout::stereo()
    {
        return fromChannelSet (juce::AudioChannelSet::stereo());
    }

    SpeakerLayout SpeakerLayout::fromChannelSet (const juce::AudioChannelSet& set)
    {
        SpeakerLayout l;
        l.num = juce::jlimit (1, kMaxChannels, set.size());
        if (set.size() == 1)
        {
            l.s[0] = speakerFor (CT::centre);
            l.s[0].group = gFront;
            l.s[0].label = "M";
            l.name = "Mono";
            return l;
        }
        int lfe = 0, height = 0, mains = 0;
        for (int i = 0; i < l.num; ++i)
        {
            l.s[i] = speakerFor (set.getTypeOfChannel (i));
            if (l.s[i].lfe) ++lfe;
            else if (l.s[i].el > 10.0f) ++height;
            else ++mains;
        }
        if (l.num == 2) l.name = "Stereo";
        else l.name = juce::String (mains) + "." + juce::String (lfe) + (height > 0 ? "." + juce::String (height) : juce::String());
        return l;
    }

    bool SpeakerLayout::hasGroup (int g) const
    {
        for (int i = 0; i < num; ++i) if (s[i].group == g) return true;
        return false;
    }

    int SpeakerLayout::numMains() const
    {
        int n = 0;
        for (int i = 0; i < num; ++i) if (! s[i].lfe) ++n;
        return n;
    }

    juce::Array<juce::AudioChannelSet> supportedOutputSets()
    {
        using S = juce::AudioChannelSet;
        return { S::mono(), S::stereo(), S::createLCR(), S::quadraphonic(), S::create5point0(), S::create5point1(),
                 S::create7point0(), S::create7point1(), S::create5point1point2(), S::create5point1point4(),
                 S::create7point0point2(), S::create7point1point2(), S::create7point0point4(), S::create7point1point4(),
                 S::create7point1point6(), S::create9point1point4(), S::create9point1point6() };
    }
}
