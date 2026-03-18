/*
 * Copyright © 2014-2023 Synthstrom Audible Limited
 *
 * This file is part of The Synthstrom Audible Deluge Firmware.
 *
 * The Synthstrom Audible Deluge Firmware is free software: you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software Foundation,
 * either version 3 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#ifdef __cplusplus

#include "OSLikeStuff/scheduler_api.h"
#include "definitions_cxx.hpp"
#include "io/midi/learned_midi.h"
#include "playback/playback_handler.h"

class MIDICable;
class MIDIDrum;
class MIDIInstrument;
class MidiFollow;
class PlaybackHandler;

/// The source of a MIDI event. Can be one of a few different things, though we only keep track of the memory address of
/// the source and use that to distinguish between separate sources.
struct MIDISource {
	void const* source_{nullptr};

	MIDISource() = default;
	~MIDISource() = default;

	MIDISource(MIDICable const* cable) : source_(cable) {};
	MIDISource(MIDIInstrument const* instrument) : source_(instrument) {};
	MIDISource(PlaybackHandler const* handler) : source_(handler) {};
	MIDISource(MidiFollow const* follow) : source_(follow) {};
	MIDISource(MIDIDrum const* drum) : source_(drum) {};
	MIDISource(Sound const* sound) : source_(sound) {};

	MIDISource(MIDICable const& cable) : source_(&cable) {};
	MIDISource(MIDIInstrument const& instrument) : source_(&instrument) {};
	MIDISource(MIDIDrum const& drum) : source_(&drum) {};
	MIDISource(Sound const& sound) : source_(&sound) {};
	MIDISource(MidiFollow const& follow) : source_(&follow) {};
	MIDISource(PlaybackHandler const& handler) : source_(&handler) {};

	MIDISource(MIDISource const& other) = default;
	MIDISource(MIDISource&& other) = default;

	MIDISource& operator=(MIDISource const& other) = default;
	MIDISource& operator=(MIDISource&& other) = default;

	bool operator==(MIDISource const& other) const { return source_ == other.source_; }
};

class MidiEngine {
public:
	MidiEngine();

	void sendNote(MIDISource source, bool on, int32_t note, uint8_t velocity, uint8_t channel, int32_t filter);
	void sendCC(MIDISource source, int32_t channel, int32_t cc, int32_t value, int32_t filter);
	bool checkIncomingSerialMidi();
	static void check_incoming_usb();
	void checkIncomingUsbMidi();

	void checkIncomingUsbSysex(uint8_t const* message, int32_t ip, int32_t d, int32_t cable);

	void sendMidi(MIDISource source, MIDIMessage message, int32_t filter = kMIDIOutputFilterNoMPE, bool sendUSB = true);
	void sendClock(MIDISource source, bool sendUSB = true, int32_t howMany = 1);
	void sendStart(MIDISource source);
	void sendStop(MIDISource source);
	void sendPositionPointer(MIDISource source, uint16_t positionPointer);
	void sendContinue(MIDISource source);

	void flushMIDI();
	void sendUsbMidi(MIDIMessage message, int32_t filter);
	void sendSerialMidi(MIDIMessage message);

	void sendPGMChange(MIDISource source, int32_t channel, int32_t pgm, int32_t filter);
	void sendAllNotesOff(MIDISource source, int32_t channel, int32_t filter);
	void sendBank(MIDISource source, int32_t channel, int32_t num, int32_t filter);
	void sendSubBank(MIDISource source, int32_t channel, int32_t num, int32_t filter);
	/// Send pitch bend
	///
	/// @param bend Bend amount. Only the lower 14 bits are used
	void sendPitchBend(MIDISource source, int32_t channel, uint16_t bend, int32_t filter);
	void sendChannelAftertouch(MIDISource source, int32_t channel, uint8_t value, int32_t filter);
	void sendPolyphonicAftertouch(MIDISource source, int32_t channel, uint8_t value, uint8_t noteCode, int32_t filter);
	bool anythingInOutputBuffer();
	void setupUSBHostReceiveTransfer(int32_t ip, int32_t midiDeviceNum);
	void flushUSBMIDIOutput();

	// Ableton Grid Mode v3: send SysEx pad event with absolute column and step size
	// abs_col   = absolute 16th-note column (accounts for scroll + zoom)
	// step_128ths = step size in 128th-note units (8 = default 1/16)
	void sendAbletonGridEvent(uint8_t note, uint8_t row, uint16_t abs_col,
	                          bool on, uint8_t velocity, uint8_t step_128ths);
	// Ableton Grid Mode v4: notify script that pattern was doubled (Shift+<>Encoder)
	// len16 = original loop length in 16th-note units
	void sendAbletonPatternDouble(uint16_t len16);
	// Ableton Grid Mode v5: scroll encoder was turned — axis 0=horizontal 1=vertical,
	// direction 0=left/down  1=right/up
	void sendAbletonScroll(uint8_t axis, uint8_t direction);
	// Ableton Grid Mode v6: note velocity was adjusted (hold pad + turn <>encoder)
	// abs_col in step units, step_128ths = step size in 128th-note units
	void sendAbletonVelocityAdjust(uint8_t note, uint16_t abs_col,
	                               uint8_t velocity, uint8_t step_128ths);
	// Ableton Grid Mode v7: clip was cleared (hold <>encoder + press BACK)
	void sendAbletonClearClip();
	// Ableton Grid Mode v8: all notes shifted horizontally (hold Y_ENC + turn H_ENC)
	void sendAbletonClipShift(int32_t offset, uint8_t step_128ths);
	// Ableton Grid Mode v9: clip length changed (Shift + turn H_ENC)
	void sendAbletonClipLength(uint32_t newLengthTicks);
	// Ableton Grid Mode v10: clip transposed (hold Y_ENC + turn V_ENC)
	// semitones = ±12 for octave (no Shift), ±1 for semitone (with Shift)
	void sendAbletonTranspose(int32_t semitones);
	// Ableton Grid Mode v11: note probability adjusted (hold Pad + turn Select anticlockwise)
	// prob_percent: probability as percentage 5–100 (Deluge internal 1–20 × 5)
	void sendAbletonNoteProb(uint8_t note, uint16_t abs_col,
	                         uint8_t prob_percent, uint8_t step_128ths);
	// Ableton Grid Mode v14: note nudged horizontally (Hold Pad + press & turn Horizontal)
	// direction: 0=left/earlier  1=right/later  — nudge by 1/128th note per tick
	void sendAbletonNoteNudge(uint8_t note, uint16_t abs_col,
	                          uint8_t direction, uint8_t step_128ths);
	// Ableton Grid Mode v12/v13: notes copied/pasted (Hold Learn + turn Horizontal /
	// Hold Learn + Shift + turn Horizontal)
	// start_col: absolute column index of left edge of screen, step_128ths: step size
	void sendAbletonCopyNotes(uint16_t start_col, uint8_t step_128ths);
	void sendAbletonPasteNotes(uint16_t start_col, uint8_t step_128ths);


	// Ableton Grid Mode: send SysEx pad event (note, row, column, on/off, velocity)


	// If bit "16" (actually bit 4) is 1, this is a program change. (Wait, still?)
	LearnedMIDI globalMIDICommands[kNumGlobalMIDICommands];

	bool midiThru;
	LearnedMIDI midiFollowChannelType[kNumMIDIFollowChannelTypes]; // A, B, C
	MIDIFollowChannelType midiFollowFeedbackChannelType;           // A, B, C, NONE
	uint8_t midiFollowKitRootNote;
	bool midiFollowDisplayParam;
	MIDIFollowFeedbackAutomationMode midiFollowFeedbackAutomation;
	bool midiFollowFeedbackFilter;
	MIDITakeoverMode midiTakeover;
	bool midiSelectKitRow;
	TaskID routine_task_id;

	// shared buffer for formatting sysex messages.
	// Not safe for use in interrupts.
	uint8_t sysex_fmt_buffer[1024];

	/// Inject a MIDI message for processing into the event stream
	///
	/// @param cable Source cable for MIDI message
	/// @param statusType MIDI status byte
	/// @param channel source MIDI channel
	/// @param data1 Optional data byte. Validity depends on statusType
	/// @param data2 Optional data byte. Validity depends on statusType
	/// @param timer Timestamp corresponding to this byte reception. Null if the source device doesn't provide timing
	/// data.
	void midiMessageReceived(MIDICable& cable, uint8_t statusType, uint8_t channel, uint8_t data1, uint8_t data2,
	                         uint32_t* timer = nullptr);

	/// Notify reception of a MIDI sysex block.
	///
	/// @param cable Source cable for the sysex data
	/// @param data sysex data block, not including the start and stop bytes
	/// @param len number of bytes in data
	void midiSysexReceived(MIDICable& cable, uint8_t* data, int32_t len);

private:
	uint8_t serialMidiInput[3];
	uint8_t numSerialMidiInput;

	bool currentlyReceivingSysExSerial;

	using EventStackStorage = std::array<MIDISource, 16>;
	/// Storage for the stack of currently being processed MIDI events. When a new event is received, this is searched
	/// to make sure it wasn't generated in a loop.
	EventStackStorage eventStack_;
	/// Top of the event stack. If this is equal to eventStack_.begin(), the stack is empty.
	EventStackStorage::iterator eventStackTop_;

	int32_t getPotentialNumConnectedUSBMIDIDevices(int32_t ip);
};

// Ableton Grid Mode: row currently selected as copy source (-1 = none).
// Written by MidiEngine::midiSysexReceived, read by InstrumentClipView.
extern int8_t abletonCopySourceRow;


uint32_t setupUSBMessage(MIDIMessage message);

extern MidiEngine midiEngine;
extern bool anythingInUSBOutputBuffer;

extern "C" {
#endif
extern uint16_t g_usb_usbmode;

void usbSendCompleteAsHost(int32_t ip);       // used when deluge is in host mode
void usbSendCompleteAsPeripheral(int32_t ip); // used in peripheral mode
#ifdef __cplusplus
}
#endif
