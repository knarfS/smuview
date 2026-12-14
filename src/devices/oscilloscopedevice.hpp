/*
 * This file is part of the SmuView project.
 *
 * Copyright (C) 2019-2026 Frank Stettner <frank-stettner@gmx.net>
 * Copyright (C) 2026 Telmo Miguel-Medina <tmiguel@ubu.es>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef DEVICES_OSCILLOSCOPEDEVICE_HPP
#define DEVICES_OSCILLOSCOPEDEVICE_HPP

#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "src/devices/hardwaredevice.hpp"

using std::map;
using std::shared_ptr;
using std::string;
using std::vector;

namespace sigrok {
class Context;
class HardwareDevice;
}

namespace sv {
namespace devices {

/**
 * One acquired scope record (frame).
 */
struct ScopeFrame
{
	/** Samples per channel, keyed by the channel name ("CH1", ...). */
	map<string, vector<float>> samples;
	/** Channel names in the order the driver sent them. */
	vector<string> channel_names;
	/** Sample rate the frame was taken with, in Hz (0 = unknown). */
	uint64_t samplerate = 0;
	/** Index of the trigger sample, or -1 if the frame was not triggered. */
	int64_t trigger_index = -1;
	/** Sequential number of the frame since the device was opened. */
	uint64_t number = 0;
};

enum class ScopeRunMode
{
	/** Show every frame. */
	Run,
	/** Show the next frame, then stop. */
	Single,
	/** Ignore frames; the last one stays on screen. */
	Stop,
};

class OscilloscopeDevice : public HardwareDevice
{
	Q_OBJECT

public:
	OscilloscopeDevice(
		const shared_ptr<sigrok::Context> sr_context,
		shared_ptr<sigrok::HardwareDevice> sr_device);

	/** The latest complete frame, or nullptr. Thread safe. */
	shared_ptr<const ScopeFrame> last_frame() const;
	ScopeRunMode run_mode() const;
	void set_run_mode(ScopeRunMode mode);

protected:
	void init_configurables() override;
	void init_channels() override;

	void feed_in_trigger() override;
	void feed_in_frame_begin() override;
	void feed_in_frame_end() override;
	void feed_in_analog(shared_ptr<sigrok::Analog> sr_analog) override;

private:
	/** Frame being received (session thread only). */
	shared_ptr<ScopeFrame> frame_in_;
	/** Samples received before the trigger marker, per frame. */
	bool trigger_seen_;
	uint64_t frame_count_;

	mutable std::mutex frame_mutex_;
	shared_ptr<const ScopeFrame> frame_out_;
	std::atomic<ScopeRunMode> run_mode_;

Q_SIGNALS:
	/** A new frame is ready; emitted from the acquisition thread. */
	void frame_ready();
	void run_mode_changed(sv::devices::ScopeRunMode mode);

};

} // namespace devices
} // namespace sv

#endif // DEVICES_OSCILLOSCOPEDEVICE_HPP
