/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (REEVES) */
#include "PluginProcessor.h"
#include "SwtdGesture.h"
#include "SwtdPresets.h"
#include "PanelDialog.h"
#include "SwtdWelcome.h"
#include "WindowSize.h"
#include "Rev2Syx.h"
#include "PluginEditor.h"
#include "BinaryData.h"
#include "SwtdFolder.h"

using namespace rv;

/* ------------------------------------------------------------------------------- parameters --- */
juce::AudioProcessorValueTreeState::ParameterLayout ReevesProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int l = 0; l < 2; l++) {
        auto group = std::make_unique<juce::AudioProcessorParameterGroup>(l ? "layerB" : "layerA", l ? "Layer B" : "Layer A", " | ");
        for (int p = 0; p < NLAYER; p++) {
            const ParamDef &d = LAYER[p];
            juce::String name = juce::String(l ? "B " : "A ") + d.name;
            group->addChild(std::make_unique<juce::AudioParameterInt>(
                juce::ParameterID{layerId(l, p), 1}, name, d.lo, d.hi, d.def,
                juce::AudioParameterIntAttributes().withStringFromValueFunction([p](int v, int) {
                    char t[32];
                    paramText(p, v, t, sizeof t);
                    return juce::String(t);
                })));
        }
        layout.add(std::move(group));
    }
    for (int p = 0; p < NPROGRAM; p++) {
        const ParamDef &d = PROGRAM[p];
        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID{d.id, 1}, d.name, d.lo, d.hi, d.def,
            juce::AudioParameterIntAttributes().withStringFromValueFunction([p](int v, int) {
                const ParamDef &q = PROGRAM[p];
                if (q.kind == K_CHOICE)
                    return juce::String(q.choice[juce::jlimit(q.lo, q.hi, v)]);
                static const char *const N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
                return juce::String(N[v % 12]) + juce::String(v / 12 - 2);
            })));
    }
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"voices", 1}, "Voices",
                                                            juce::StringArray{"8 Voice", "16 Voice"}, 1));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"host_sync", 1}, "Host Sync", true));
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"quality", 1}, "Quality",
                                                            juce::StringArray{"ECO (2x)", "HIGH (4x)"}, 1));
    layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"transpose", 1}, "Transpose", -2, 2, 0));
    /* LOW SPLIT (on the MIDI notes, LowSplit.h) */
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"lsplit", 1}, "Low Split",
                                                            juce::StringArray{"Off", "-1 Oct", "-2 Oct", "-3 Oct"}, 0));
    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"lsplit_point", 1}, "Low Split Point", 24, 96, 60,
        juce::AudioParameterIntAttributes().withStringFromValueFunction([](int v, int) {
            static const char *const N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
            return juce::String(N[v % 12]) + juce::String(v / 12 - 2);   /* (as Cubase names them: note 60 is C3) */
        })));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"low_hold", 1}, "Low Hold", false));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"volume", 1}, "Master Volume", juce::NormalisableRange<float>(0.0f, 1.0f), 0.7f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return v <= 0.0001f ? juce::String("-inf") : juce::String(20.0f * std::log10(v * v * 2.0f), 1) + " dB";
        })));
    return layout;
}

ReevesProcessor::ReevesProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "REEVES", createLayout())
{
    for (int l = 0; l < 2; l++)
        for (int p = 0; p < NLAYER; p++)
            lparam[l][p] = apvts.getParameter(layerId(l, p));
    for (int p = 0; p < NPROGRAM; p++)
        pparam[p] = apvts.getParameter(PROGRAM[p].id);
    keepLegacyBank();
    loadUserPrograms();
    live = FACTORY[0];
    applyProgram(FACTORY[0], true);
    setupRemote();
    setupHardware();
}

/* the hardware link: the Rev2's description (swtd-hw/synths/, shared with 0MN1), its bytes to REEVES' sound and back
 * (dsp/Rev2Syx); every NRPN FOLLOW sends has its byte in a dump, so there are no extras */
void ReevesProcessor::setupHardware()
{
    juce::String err;
    hw.setProfile(swtd::hw::Profile::fromJson(
        juce::String::fromUTF8(BinaryData::sequentialprophetrev2_json, BinaryData::sequentialprophetrev2_jsonSize), err));
    jassert(hw.profile() != nullptr);
    hw.hooks.load = [this](const swtd::hw::Dump &d) {
        rv::Program p;
        if (rv::rev2FromRaw(d.raw, p)) {
            applyProgram(p, true);
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
        }
    };
    hw.hooks.current = [this](const swtd::hw::Dump *base, std::vector<uint8_t> &raw) {
        raw = rv::rev2ToRaw(currentProgram(), base ? &base->raw : nullptr);
        return true;
    };
}

/* the phone remote: layer A's filter, envelopes and character, arp / seq / unison / glide, HOLD, PANIC and the
 * programs (< >) */
void ReevesProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    auto a = [](const char *id) { return juce::String("a_") + id; };
    for (auto [id, label] : {std::pair{"cutoff", "Cutoff"}, {"reso", "Resonance"}, {"fenv_amt", "Env Amount"}, {"keyamt", "Key Amount"},
                             {"audiomod", "Audio Mod"}, {"osc_mix", "Osc Mix"}})
        remote.addParam(a(id), label, "FILTER");
    for (auto [id, label] : {std::pair{"fatt", "F Attack"}, {"fdec", "F Decay"}, {"fsus", "F Sustain"}, {"frel", "F Release"},
                             {"aatt", "A Attack"}, {"adec", "A Decay"}, {"asus", "A Sustain"}, {"arel", "A Release"}})
        remote.addParam(a(id), label, "ENVELOPES");
    for (auto [id, label] : {std::pair{"o1_shmod", "Shape Mod 1"}, {"o2_shmod", "Shape Mod 2"}, {"sub", "Sub Octave"}, {"noise", "Noise"},
                             {"slop", "Slop"}, {"vcm", "VCM"}, {"fx_mix", "FX Mix"}, {"pan_spread", "Pan Spread"}, {"pgm_vol", "Volume"}})
        remote.addParam(a(id), label, "CHARACTER");
    remote.addParam(a("arp_on"), "Arp", "PERFORM", K::toggle);
    remote.addParam(a("unison"), "Unison", "PERFORM", K::toggle);
    remote.addParam(a("uni_detune"), "Detune", "PERFORM");
    remote.addParam(a("glide"), "Glide", "PERFORM");
    remote.addAction("hold", "Hold", "PERFORM", [this] { command(C_HOLD, 0, 0, 0, holdNow.load() ? 0 : 1); }, K::pad);
    remote.setLitGetter("hold", [this] { return holdNow.load(); });
    remote.addAction("panic", "Panic", "PERFORM", [this] { command(C_PANIC); }, K::pad);
    remote.setPresetHooks([this](int d) {
                              const int n = programCount();
                              if (n > 0)
                                  setCurrentProgram((juce::jlimit(0, n - 1, getCurrentProgram()) + d + n) % n);
                          },
                          [this] { return programName(); });
    remote.start();
}


int ReevesProcessor::value(int l, int p) const { return (int)std::lround(lparam[l][p]->convertFrom0to1(lparam[l][p]->getValue())); }
int ReevesProcessor::progValue(int p) const { return (int)std::lround(pparam[p]->convertFrom0to1(pparam[p]->getValue())); }
void ReevesProcessor::setValue(int l, int p, int v)
{
    auto *q = lparam[l][p];
    v = juce::jlimit(LAYER[p].lo, LAYER[p].hi, v);
    swtd::gestureBegin(q);
    q->setValueNotifyingHost(q->convertTo0to1((float)v));
    swtd::gestureEnd(q);
}
void ReevesProcessor::setProgValue(int p, int v)
{
    auto *q = pparam[p];
    swtd::gestureBegin(q);
    q->setValueNotifyingHost(q->convertTo0to1((float)juce::jlimit(PROGRAM[p].lo, PROGRAM[p].hi, v)));
    swtd::gestureEnd(q);
}

void ReevesProcessor::command(Cmd c, int layer, int a, int b, int v)
{
    int s1, n1, s2, n2;
    fifo.prepareToWrite(1, s1, n1, s2, n2);
    if (n1 > 0)
        cmds[(size_t)s1] = {(int)c, layer, a, b, v};
    else if (n2 > 0)
        cmds[(size_t)s2] = {(int)c, layer, a, b, v};
    fifo.finishedWrite(n1 + n2);
}

/* ------------------------------------------------------------------------------- programs --- */
void ReevesProcessor::applyProgram(const Program &p0, bool toHost)
{
    Program p = p0;
    for (int l = 0; l < 2; l++)               /* (the poly sequencer's PLAY: off with a new program) */
        if (p.layer[l][L_SEQ_TYPE] == ST_POLY)
            p.layer[l][L_SEQ_ON] = 0;
    {
        juce::SpinLock::ScopedLockType lock(progLock);
        pending = p;
        live = p;
    }
    if (toHost) {
        for (int l = 0; l < 2; l++)
            for (int i = 0; i < NLAYER; i++) {
                auto *q = lparam[l][i];
                q->setValueNotifyingHost(q->convertTo0to1((float)p.layer[l][i]));
            }
        for (int i = 0; i < NPROGRAM; i++)
            if (i != G_EDIT_B)
                pparam[i]->setValueNotifyingHost(pparam[i]->convertTo0to1((float)p.prog[i]));
    }
    /* (the parameters first, the flag last: no block takes the new program with the old values) */
    pendingSet.store(true);
}

void ReevesProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= programCount())
        return;
    program = index;
    compare = false;
    applyProgram(index < NFACTORY ? FACTORY[index] : userPrograms[(size_t)(index - NFACTORY)], true);
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

const juce::String ReevesProcessor::getProgramName(int index)
{
    if (index >= 0 && index < NFACTORY)
        return juce::String(FACTORY[index].name);
    if (index >= NFACTORY && index < programCount())
        return juce::String(userPrograms[(size_t)(index - NFACTORY)].name);
    return {};
}

juce::String ReevesProcessor::programName() const
{
    juce::SpinLock::ScopedLockType lock(progLock);
    return juce::String(live.name);
}
void ReevesProcessor::setProgramName(const juce::String &n)
{
    juce::SpinLock::ScopedLockType lock(progLock);
    std::snprintf(live.name, NAME_LEN, "%s", n.substring(0, NAME_LEN - 1).toRawUTF8());
}
SeqData ReevesProcessor::seqCopy(int l) const
{
    juce::SpinLock::ScopedLockType lock(progLock);
    return live.seq[l];
}
std::array<int8_t, 16> ReevesProcessor::chordCopy(int l) const
{
    juce::SpinLock::ScopedLockType lock(progLock);
    std::array<int8_t, 16> c;
    for (int i = 0; i < 16; i++)
        c[(size_t)i] = live.chord[l][i];
    return c;
}

Program ReevesProcessor::currentProgram() const
{
    Program p;
    {
        juce::SpinLock::ScopedLockType lock(progLock);
        p = live;
    }
    for (int l = 0; l < 2; l++)
        for (int i = 0; i < NLAYER; i++)
            p.layer[l][i] = (int16_t)value(l, i);
    for (int i = 0; i < NPROGRAM; i++)
        p.prog[i] = (int16_t)progValue(i);
    return p;
}

void ReevesProcessor::setCompare(bool on)
{
    if (on == compare)
        return;
    if (on) {
        editKept = currentProgram();
        compare = true;
        program = juce::jlimit(0, juce::jmax(0, programCount() - 1), program);   /* (a user program gone: no read outside) */
        applyProgram(program < NFACTORY ? FACTORY[program] : userPrograms[(size_t)(program - NFACTORY)], true);
    } else {
        compare = false;
        applyProgram(editKept, true);
    }
}

juce::File ReevesProcessor::programFolder()
{
    return swtd::folder::of("REEVES").getChildFile("Programs");
}

/* 1: up to REEVES 2.6; 2: the knobs as measured again on a Rev2 (dsp/Presets.cpp, toMeasured) */
static constexpr int PROGRAM_VERSION = 2;

void ReevesProcessor::programToXml(const Program &p, juce::XmlElement &x)
{
    x.setAttribute("name", juce::String(p.name));
    x.setAttribute("version", PROGRAM_VERSION);
    for (int l = 0; l < 2; l++)
        for (int i = 0; i < NLAYER; i++)
            x.setAttribute(layerId(l, i), (int)p.layer[l][i]);
    for (int i = 0; i < NPROGRAM; i++)
        x.setAttribute(PROGRAM[i].id, (int)p.prog[i]);
    juce::MemoryBlock mb(p.seq, sizeof p.seq);
    x.setAttribute("seq", mb.toBase64Encoding());
    juce::MemoryBlock cb(p.chord, sizeof p.chord);
    x.setAttribute("chord", cb.toBase64Encoding());
}

bool ReevesProcessor::programFromXml(const juce::XmlElement &x, Program &p)
{
    programInit(p);
    std::snprintf(p.name, NAME_LEN, "%s", x.getStringAttribute("name", "Program").substring(0, NAME_LEN - 1).toRawUTF8());
    for (int l = 0; l < 2; l++)
        for (int i = 0; i < NLAYER; i++)
            p.layer[l][i] = (int16_t)juce::jlimit(LAYER[i].lo, LAYER[i].hi, x.getIntAttribute(layerId(l, i), LAYER[i].def));
    for (int i = 0; i < NPROGRAM; i++)
        p.prog[i] = (int16_t)juce::jlimit(PROGRAM[i].lo, PROGRAM[i].hi, x.getIntAttribute(PROGRAM[i].id, PROGRAM[i].def));
    juce::MemoryBlock mb;
    if (mb.fromBase64Encoding(x.getStringAttribute("seq")) && mb.getSize() == sizeof p.seq)
        std::memcpy(p.seq, mb.getData(), sizeof p.seq);
    juce::MemoryBlock cb;
    if (cb.fromBase64Encoding(x.getStringAttribute("chord")) && cb.getSize() == sizeof p.chord)
        std::memcpy(p.chord, cb.getData(), sizeof p.chord);
    for (int l = 0; l < 2; l++) {
        auto &s = p.seq[l];
        if (s.length > PSEQ_STEPS)
            s.length = PSEQ_STEPS;
    }
    if (x.getIntAttribute("version", 1) < 2)     /* (saved before the Rev2's new measures: the same sound, the knobs moved) */
        p = toMeasured(p);
    return true;
}

/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had REEVES before keeps the rest,
 * written once as their own programs into Programs/Legacy (new players start without it). Their own programs are
 * never touched. */
void ReevesProcessor::keepLegacyBank()
{
    bool usedBefore = winsize::file("REEVES").existsAsFile() || swtd::folder::of("REEVES").isDirectory();
    if (!welcome::firstRun("REEVES", usedBefore))
        return;
    auto folder = programFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    for (int i = 0; i < NLEGACY; i++) {
        juce::XmlElement x("REEVESPROGRAM");
        programToXml(LEGACY[i], x);
        auto f = folder.getChildFile(juce::String(i + 1).paddedLeft('0', 3) + " "
                                     + juce::File::createLegalFileName(juce::String(LEGACY[i].name)) + ".reeves");
        if (!f.existsAsFile())
            x.writeTo(f);
    }
}

void ReevesProcessor::loadUserPrograms()
{
    userPrograms.clear();
    userGroup.clear();
    auto folder = programFolder();
    auto load = [&](const juce::File &f, const juce::String &group) {
            if (auto xml = juce::XmlDocument::parse(f))
                if (xml->hasTagName("REEVESPROGRAM")) {
                    Program p;
                    if (programFromXml(*xml, p)) {
                        userPrograms.push_back(p);
                        userGroup.push_back(group);
                    }
                }
    };
    /* the user's own first, then every subfolder (imported banks, the player's categories, any depth), Legacy last */
    for (auto &e : swtd::presets::scan(folder, "*.reeves"))
        load(e.file, e.category);
}

int ReevesProcessor::writeProgram(const juce::String &name)
{
    auto clean = name.trim().substring(0, NAME_LEN - 1);
    if (clean.isEmpty())
        return -1;
    Program p = currentProgram();
    std::snprintf(p.name, NAME_LEN, "%s", clean.toRawUTF8());
    juce::XmlElement xml("REEVESPROGRAM");
    programToXml(p, xml);
    auto folder = programFolder();
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".reeves")))
        return -1;
    setProgramName(clean);
    loadUserPrograms();
    for (size_t i = 0; i < userPrograms.size(); i++)
        if (juce::String(userPrograms[i].name) == clean) {
            program = NFACTORY + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ------------------------------------------------------------------------------- the block --- */
bool ReevesProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ReevesProcessor::prepareToPlay(double sampleRate, int)
{
    std::vector<juce::RangedAudioParameter *> all(&lparam[0][0], &lparam[0][0] + 2 * NLAYER);
    all.insert(all.end(), std::begin(pparam), std::end(pparam));
    glide.prepare(sampleRate, all);
    uiMidi.reset(sampleRate);
    engine.prepare(sampleRate);
    lowSplit.forget(true);
    Program cur = currentProgram();             /* (it takes the lock itself: not inside it) */
    {
        juce::SpinLock::ScopedLockType lock(progLock);
        pending = cur;
    }
    pendingSet.store(true);
    started = false;
    sentVoices = -1;
    lastGain = -1.0f;
    std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
}

void ReevesProcessor::handleMidi(const juce::MidiMessage &m)
{
    /* a learned CC comes first (the fixed CCs below skip it); an MPE note's own CCs stay the note's */
    if (midiLearn.handle(m, *this, mpeOn && m.getChannel() >= 2))
        return;
    const int ch = m.getChannel();
    /* MPE switches itself on: the controller's MPE message (RPN 6 on channel 1), or notes held on two member
       channels (2..16) at once */
    if (ch >= 1 && ch <= 16) {
        if (m.isController()) {
            const int c = m.getControllerNumber(), v = m.getControllerValue();
            if (c == 101) mpeRpn[ch][0] = v;
            else if (c == 100) mpeRpn[ch][1] = v;
            else if (c == 6 && ch == 1 && mpeRpn[1][0] == 0 && mpeRpn[1][1] == 6) mpeOn = v > 0;
        } else if (ch >= 2 && m.isNoteOn()) {
            for (int c = 2; c <= 16; c++) if (c != ch && mpeHeld[c] > 0) mpeOn = true;
            mpeHeld[ch]++;
        } else if (ch >= 2 && m.isNoteOff() && mpeHeld[ch] > 0) mpeHeld[ch]--;
    }
    engine.setMpe(mpeOn.load());
    if (m.isNoteOn()) {
        engine.noteChannel(ch);
        lowSplit.noteDown(engine, m.getNoteNumber(), m.getFloatVelocity(), transpose);
        engine.noteChannel(0);
    }
    else if (m.isNoteOff())
        lowSplit.noteUp(engine, m.getNoteNumber());
    else if (m.isPitchWheel())
        engine.mpeBend(ch, (float)(m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isChannelPressure())
        engine.mpePressure(ch, (float)m.getChannelPressureValue() / 127.0f);
    else if (m.isAftertouch())
        engine.pressure((float)m.getAfterTouchValue() / 127.0f);
    else if (m.isSustainPedalOn() || m.isSustainPedalOff())
        engine.sustain(m.isSustainPedalOn());
    else if (m.isController()) {
        int cc = m.getControllerNumber();
        float v = (float)m.getControllerValue() / 127.0f;
        if (cc == 74 && mpeOn.load() && ch >= 2) { engine.mpeSlide(ch, mpeSlide.map(v)); return; }   /* (MPE slide: that note's) */
        switch (cc) {
        case 1: engine.modWheel(v); break;
        case 2: engine.breath(v); break;
        case 4: engine.foot(v); break;
        case 11: engine.expression(v); break;
        case 120:
            engine.panic();
            std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
            lowSplit.forget(true);
            break;
        case 123:
            engine.allOff();
            std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
            lowSplit.forget(false);
            break;
        case 121:
            engine.bend(0.0f);
            engine.modWheel(0.0f);
            engine.pressure(0.0f);
            engine.sustain(false);
            break;
        default: break;
        }
    } else if (m.isAllNotesOff() || m.isAllSoundOff()) {
        engine.allOff();
        std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
        lowSplit.forget(false);
    }
}

void ReevesProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    float *L = buffer.getWritePointer(0), *R = buffer.getWritePointer(buffer.getNumChannels() > 1 ? 1 : 0);

    /* a whole program (a program change, a project): its sequences and chords, then the parameters below */
    if (pendingSet.exchange(false)) {
        Program p;
        bool got = false;
        {
            juce::SpinLock::ScopedTryLockType lock(progLock);   /* (never wait for the message thread here) */
            if (lock.isLocked()) {
                p = pending;
                got = true;
            }
        }
        if (!got)
            pendingSet.store(true);                              /* busy: the next block */
        else {
            engine.setProgram(p);
            for (int l = 0; l < 2; l++)
                for (int i = 0; i < NLAYER; i++) {
                    sentL[l][i] = p.layer[l][i];
                    glide.to(l * NLAYER + i, (float)p.layer[l][i], true);      /* (a whole program: no gliding) */
                }
            for (int i = 0; i < NPROGRAM; i++) {
                sentP[i] = p.prog[i];
                glide.to(2 * NLAYER + i, (float)p.prog[i], true);
            }
            started = true;
        }
    }
    /* the parameters, when they change */
    for (int l = 0; l < 2; l++)
        for (int i = 0; i < NLAYER; i++) {
            int v = (int)std::lround(lparam[l][i]->convertFrom0to1(lparam[l][i]->getValue()));
            if (v != sentL[l][i]) {
                if (i == L_SEQ_ON && LAYER[i].kind == K_ONOFF && engine.program().layer[l][L_SEQ_TYPE] == ST_POLY)
                    engine.seqPlay(l, v != 0);
                if (!glide.to(l * NLAYER + i, (float)v))
                    engine.setParam(l, i, (float)v);
                sentL[l][i] = (int16_t)v;
            }
        }
    for (int i = 0; i < NPROGRAM; i++) {
        int v = progValue(i);
        if (v != sentP[i]) {
            if (!glide.to(2 * NLAYER + i, (float)v))
                engine.setProgramParam(i, (float)v);
            sentP[i] = (int16_t)v;
        }
    }
    const auto setKnob = [&](int i, float v) {
        if (i < 2 * NLAYER)
            engine.setParam(i / NLAYER, i % NLAYER, v);
        else
            engine.setProgramParam(i - 2 * NLAYER, v);
    };
    glide.settle(setKnob);
    int voices = apvts.getRawParameterValue("voices")->load() > 0.5f ? 16 : 8;
    if (voices != sentVoices) {
        engine.setVoices(voices);
        sentVoices = voices;
    }
    transpose = (int)std::lround(apvts.getRawParameterValue("transpose")->load());
    lowSplit.set(engine, (int)std::lround(apvts.getRawParameterValue("lsplit")->load()),
                 (int)std::lround(apvts.getRawParameterValue("lsplit_point")->load()),
                 apvts.getRawParameterValue("low_hold")->load() > 0.5f);
    engine.setQuality(apvts.getRawParameterValue("quality")->load() > 0.5f ? 1 : 0);

    /* the panel's commands */
    {
        int s1, n1, s2, n2;
        fifo.prepareToRead(fifo.getNumReady(), s1, n1, s2, n2);
        auto run = [&](const Command &c) {
            switch (c.c) {
            case C_PLAY: engine.seqPlay(c.layer, c.v != 0); break;
            case C_RECORD: engine.seqRecord(c.layer, c.v != 0); break;
            case C_REST: engine.seqRest(c.layer); break;
            case C_TIE: engine.seqTie(c.layer); break;
            case C_BACK: engine.seqBack(c.layer); break;
            case C_HOLD: engine.hold(c.v != 0); break;
            case C_CHORD: engine.unisonChord(c.layer); break;
            case C_GSTEP: engine.setGatedStep(c.layer, c.a, c.b, c.v); break;
            case C_PANIC:
                engine.panic();
                std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
                lowSplit.forget(true);
                break;
            default: break;
            }
        };
        for (int i = 0; i < n1; i++)
            run(cmds[(size_t)(s1 + i)]);
        for (int i = 0; i < n2; i++)
            run(cmds[(size_t)(s2 + i)]);
        fifo.finishedRead(n1 + n2);
    }

    /* the host's tempo and position */
    bool sync = apvts.getRawParameterValue("host_sync")->load() > 0.5f;
    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm())
                bpm = *b;
            playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition())
                ppq = *q;
        }
    engine.host(playing, ppq, bpm, sync);

    uiMidi.removeNextBlockOfMessages(midi, n);
    keyboardState.processNextMidiBuffer(midi, 0, n, true);

    int done = 0;
    auto render = [&](int from, int len) {
        glide.render(len, setKnob, [&](int at, int k) { engine.render(L + from + at, R + from + at, k); });
    };
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > done) {
            render(done, at - done);
            done = at;
        }
        handleMidi(meta.getMessage());
    }
    if (n > done)
        render(done, n - done);

    /* for the editor */
    for (int v = 0; v < MAXV; v++) {
        voiceLevel[v].store(engine.voiceLevel(v), std::memory_order_relaxed);
        voiceLayer[v].store(engine.voiceLayer(v), std::memory_order_relaxed);
    }
    for (int l = 0; l < 2; l++) {
        seqStepNow[l].store(engine.seqStep(l), std::memory_order_relaxed);
        recStepNow[l].store(engine.seqRecStep(l), std::memory_order_relaxed);
        recording[l].store(engine.seqRecording(l), std::memory_order_relaxed);
        beatLed[l].store(engine.clockBeat(l), std::memory_order_relaxed);
        for (int k = 0; k < 4; k++)
            lfoNow[l][k].store(engine.lfoValue(l, k), std::memory_order_relaxed);
    }
    bpmNow.store(engine.bpmNow(0), std::memory_order_relaxed);
    holdNow.store(engine.holding(), std::memory_order_relaxed);
    /* what the engine changed itself: the sequences, the chords */
    {
        const Program &ep = engine.program();
        juce::SpinLock::ScopedTryLockType lock(progLock);
        if (lock.isLocked() && !pendingSet.load()) {
            std::memcpy(live.seq, ep.seq, sizeof live.seq);
            std::memcpy(live.chord, ep.chord, sizeof live.chord);
        }
    }

    float vol = apvts.getRawParameterValue("volume")->load();
    float gain = vol * vol * 2.0f;
    if (lastGain < 0.0f)
        lastGain = gain;
    buffer.applyGainRamp(0, 0, n, lastGain, gain);
    if (buffer.getNumChannels() > 1)
        buffer.applyGainRamp(1, 0, n, lastGain, gain);
    lastGain = gain;
    for (int c = 2; c < buffer.getNumChannels(); c++)
        buffer.clear(c, 0, n);
}

/* ------------------------------------------------------------------------------ state --- */
void ReevesProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    state.setProperty("program", program, nullptr);
    state.setProperty("programName", getProgramName(program), nullptr);   /* (found by name if the list changed) */
    state.setProperty("uiScale", (double)uiScale.load(), nullptr);
    state.setProperty("uiScaleSet", uiScaleSet.load(), nullptr);
    state.setProperty("mpe", mpeOn.load(), nullptr);
    mpeSlide.save(state);
    state.setProperty("editLayer", editLayer.load(), nullptr);
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    auto *pg = xml->createNewChildElement("REEVESPROGRAM");
    programToXml(currentProgram(), *pg);
    copyXmlToBinary(*xml, destData);
}

void ReevesProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml || !xml->hasTagName(apvts.state.getType()))
        return;
    Program p;
    bool hasProg = false, old = false;
    if (auto *pg = xml->getChildByName("REEVESPROGRAM")) {
        hasProg = programFromXml(*pg, p);
        old = pg->getIntAttribute("version", 1) < 2;
        xml->removeChildElement(pg, true);
    }
    auto state = juce::ValueTree::fromXml(*xml);
    program = (int)state.getProperty("program", 0);
    if (state.hasProperty("programName")) {   /* (a preset added or removed keeps the right one) */
        const auto want = state.getProperty("programName").toString();
        if (getProgramName(program) != want)
            for (int i = 0; i < programCount(); i++)
                if (getProgramName(i) == want) {
                    program = i;
                    break;
                }
    }
    state.removeProperty("programName", nullptr);
    program = juce::jlimit(0, juce::jmax(0, programCount() - 1), program);   /* (never past the list: COMPARE reads it) */
    uiScale = (float)(double)state.getProperty("uiScale", 0.9);
    uiScaleSet = (bool)state.getProperty("uiScaleSet", false);
    mpeOn = (bool)state.getProperty("mpe", false);
    mpeSlide.load(state);
    editLayer = (int)state.getProperty("editLayer", 0);
    midiLearn.load(state, *this);
    if (old) {                                /* (an earlier project: its knobs moved, so it sounds as it did) */
        Program q;
        programInit(q);
        auto each = [&](auto &&f) {
            for (int l = 0; l < 2; l++)
                for (int i = 0; i < NLAYER; i++) {
                    auto c = state.getChildWithProperty("id", layerId(l, i));
                    if (c.isValid())
                        f(c, q.layer[l][i]);
                }
        };
        each([](juce::ValueTree &c, int16_t &v) { v = (int16_t)juce::roundToInt((float)c.getProperty("value", (float)v)); });
        q = toMeasured(q);
        each([](juce::ValueTree &c, int16_t &v) { c.setProperty("value", (float)v, nullptr); });
    }
    apvts.replaceState(state);
    if (hasProg) {
        /* the parameters came with the state; the sequences, chords and name with the program */
        for (int l = 0; l < 2; l++)
            for (int i = 0; i < NLAYER; i++)
                p.layer[l][i] = (int16_t)value(l, i);
        for (int i = 0; i < NPROGRAM; i++)
            p.prog[i] = (int16_t)progValue(i);
        applyProgram(p, false);
    }
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<swtdkeep::Face> r0;
    juce::SharedResourcePointer<rvui::UiResources> r1;
};

} // namespace

juce::AudioProcessorEditor *ReevesProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new ReevesEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new ReevesProcessor(); }
