/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (REEVES) */
/* The editor: the Prophet Rev2 desktop module's front panel, drawn at 1625 x 742 and scaled to the window (drag the
 * corner). Its top strip (MASTER VOLUME, MODULATION, RATE/TIME, GLIDE, UNISON, HOLD, MISC PARAMS, the display with
 * PARAMETER, VALUE, PROGRAM and BANK, the program and layer buttons, the name with REEVES' own VOICES (8 or 16) and
 * HOST SYNC under it), then LOW FREQUENCY OSCILLATORS, CLOCK, ARP, SEQUENCER, EFFECT, AUXILIARY ENVELOPE, then
 * OSCILLATORS, LOW-PASS FILTER, AMPLIFIER. No keys: played from MIDI (the standalone app: a MIDI keyboard).
 *
 * The OLED works as the Rev2's: it shows what was touched last; MISC PARAMS, the modulation's SOURCE and
 * DESTINATION, the ARP's MODE, the sequencer's MODE, DESTINATION and RECORD and GLOBAL open their pages, PARAMETER
 * picks a line and VALUE sets it. With the mouse: the wheel over the display is VALUE, a click picks from a list, and
 * the gated sequencer's steps are drawn with the mouse. */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include "PluginProcessor.h"
#include "ui/Look.h"
#include "SectionZoom.h"
#include "SwtdWelcome.h"
#include "ui/Render.h"

namespace swtdkeep { struct Face { juce::Image img; float scale = 0; }; }   /* the panel's picture, shared by the windows of this plugin */

class ReevesPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1810, H = 742;   /* (2.44 : 1 like PROBLEM 6 and the hardware: room between the controls) */
    explicit ReevesPanel(ReevesProcessor &);
    ~ReevesPanel() override;
    void paint(juce::Graphics &) override;

    ReevesProcessor &proc;
    szoom::Sharp sharp;                      /* (the section zoom: the shown section drawn sharp) */
    static std::vector<szoom::Section> zoomSections();
    int layer() const { return proc.editLayer.load(); }

    /* what the display shows */
    enum Page { P_HOME, P_MISC, P_MOD, P_ARP, P_GSEQ, P_STEPS, P_GLOBAL, P_POLYREC };
    struct Entry {
        juce::String label;
        std::function<int()> get;
        std::function<void(int)> set;
        int lo = 0, hi = 127;
        std::function<juce::String(int)> text;
        std::function<bool(int)> skip;           /* values left out of the menu and the value knob */
    };
    Page page = P_HOME;
    int item = 0;
    std::vector<Entry> entries() const;
    void openPage(Page p, int at = 0);
    void parameterTurn(int d);
    void valueTurn(int d);
    void touch(int layerIdx, int p);                 /* a layer's parameter in hand */
    void touchGlobal(juce::RangedAudioParameter *);
    void entryMenu(juce::Rectangle<int> screen);    /* the current line's choices, as a menu */
    void programMenu(juce::Rectangle<int> screen);
    void writeDialog();
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String valueText(int l, int p, int v) const;

    int lfoSel = 0, modSlot = 0, track = 0, step = 0;
    int shownLayer = 0, shownParam = -1;
    juce::RangedAudioParameter *shownGlobal = nullptr;
    juce::Component *oledView = nullptr;
    juce::Component *lightButton = nullptr;
    int shownVoices = 16;

    /* the hand-drawn parts poll what they show, and repaint when it changed */
    struct Live {
        virtual ~Live() = default;
        virtual void poll() = 0;
    };
    /* the light (LIGHT): set, remembered; render: the knobs, buttons and shadows rendered again for it */
    void applyLight(const rvart::Light &l, bool render);
    void openLight();
    void paintOverChildren(juce::Graphics &) override;
    /* the panel's picture made again (a knob's scale printed under it changed) */
    void redrawPanel()
    {
        background = juce::Image();
        repaint();
    }

private:
    void timerCallback() override;
    void build();
    void paintBackground(juce::Graphics &, float sc);

    rvui::Look look;
    std::vector<std::unique_ptr<juce::Component>> parts;
    std::vector<Live *> live;
    juce::Image background;
    juce::SharedResourcePointer<swtdkeep::Face> keptFace;   /* (kept while the plugin is loaded) */
    bool keptTried = false;
    float backgroundScale = 0.0f;
    std::vector<double> taps;
    juce::Component::SafePointer<juce::AlertWindow> dialog;
    template <class T, class... A> T *add(A &&...a);
    friend class Oled;
};

class ReevesEditor : public juce::AudioProcessorEditor
{
public:
    explicit ReevesEditor(ReevesProcessor &);
    void placeHelp();
    void placeHw();
    void resized() override;
    bool sized = false;                      /* (resizes during the constructor keep nothing) */

private:
    ReevesProcessor &proc;
    juce::SharedResourcePointer<rvui::UiResources> resources;   // (before the panel: freed after it)
    ReevesPanel panel;
    szoom::Driver zoom{*this, panel, (float)ReevesPanel::W, (float)ReevesPanel::H, rvui::col::legend, rvui::col::legend, &panel.sharp};
    /* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "reeves", kTips };
    swtd::HelpButton help { "reeves" };
    std::unique_ptr<juce::Component> hwButton;  /* HW LINK: a real Rev2 (swtd-hw), between the 8/16 VOICES line and the tag */
    swtd::ValueEntry values { this, tips };     /* Cmd/Ctrl-click a control: type its value */
    std::unique_ptr<welcome::Card> welcomeCard;   /* the first start of a new player (SwtdWelcome.h) */
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ReevesEditor)
};
