/*
 * This file is part of the SmuView project.
 *
 * Copyright (C) 2019-2021 Frank Stettner <frank-stettner@gmx.net>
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

#include <cassert>
#include <memory>
#include <mutex>

#include <QDebug>

#include <libsigrokcxx/libsigrokcxx.hpp>

#include "oscilloscopedevice.hpp"
#include "src/channels/basechannel.hpp"
#include "src/channels/hardwarechannel.hpp"
#include "src/data/properties/baseproperty.hpp"
#include "src/data/properties/uint64property.hpp"
#include "src/data/analogtimesignal.hpp"
#include "src/devices/configurable.hpp"

using std::make_shared;

namespace sv {
namespace devices {

OscilloscopeDevice::OscilloscopeDevice(
		const shared_ptr<sigrok::Context> sr_context,
		shared_ptr<sigrok::HardwareDevice> sr_device) :
	HardwareDevice(sr_context, sr_device),
	trigger_seen_(false),
	frame_count_(0),
	run_mode_(ScopeRunMode::Run)
{
	qRegisterMetaType<sv::devices::ScopeRunMode>("sv::devices::ScopeRunMode");
}

void OscilloscopeDevice::init_configurables()
{
	HardwareDevice::init_configurables();

	for (const auto &c_pair : configurable_map_) {
		auto configurable = c_pair.second;

		// Check if the device has the config key "VDiv". If so, each possible
		// value of the config key "ProbeFactor" could have a different
		// listing for "VDiv"!
		if (configurable->property_map().count(ConfigKey::ProbeFactor) > 0 &&
			configurable->property_map().count(ConfigKey::VDiv) > 0) {

			auto pf_property = configurable->property_map()[ConfigKey::ProbeFactor];
			auto vdiv_property = configurable->property_map()[ConfigKey::VDiv];
			connect(
				pf_property.get(), &data::properties::BaseProperty::value_changed,
				vdiv_property.get(), &data::properties::BaseProperty::list_config);
		}
	}

	// SmuView keeps the session running: ask the driver for frames until
	// the device is closed, instead of a fixed number of them.
	try {
		if (sr_device_->config_check(sigrok::ConfigKey::LIMIT_FRAMES,
				sigrok::Capability::SET)) {
			sr_device_->config_set(sigrok::ConfigKey::LIMIT_FRAMES,
				Glib::Variant<guint64>::create(0));
		}
	}
	catch (const sigrok::Error &e) {
		qWarning() << "OscilloscopeDevice: cannot set continuous frames:"
			<< e.what();
	}
}

void OscilloscopeDevice::init_channels()
{
	HardwareDevice::init_channels();
}

shared_ptr<const ScopeFrame> OscilloscopeDevice::last_frame() const
{
	std::lock_guard<std::mutex> lock(frame_mutex_);
	return frame_out_;
}

ScopeRunMode OscilloscopeDevice::run_mode() const
{
	return run_mode_;
}

void OscilloscopeDevice::set_run_mode(ScopeRunMode mode)
{
	run_mode_ = mode;
	Q_EMIT run_mode_changed(mode);
}

void OscilloscopeDevice::feed_in_trigger()
{
	if (!frame_in_ || trigger_seen_)
		return;
	trigger_seen_ = true;
	// The trigger sits between the pre- and the post-trigger samples.
	size_t pre = 0;
	if (!frame_in_->channel_names.empty())
		pre = frame_in_->samples[frame_in_->channel_names.front()].size();
	frame_in_->trigger_index = static_cast<int64_t>(pre);
}

void OscilloscopeDevice::feed_in_frame_begin()
{
	HardwareDevice::feed_in_frame_begin();

	frame_in_ = make_shared<ScopeFrame>();
	trigger_seen_ = false;
	frame_in_->samplerate = samplerate_prop_ != nullptr
		? samplerate_prop_->uint64_value() : 0;
}

void OscilloscopeDevice::feed_in_frame_end()
{
	HardwareDevice::feed_in_frame_end();

	if (!frame_in_)
		return;
	frame_in_->number = ++frame_count_;
	auto frame = frame_in_;
	frame_in_.reset();

	const ScopeRunMode mode = run_mode_;
	if (mode == ScopeRunMode::Stop)
		return;
	{
		std::lock_guard<std::mutex> lock(frame_mutex_);
		frame_out_ = frame;
	}
	if (mode == ScopeRunMode::Single)
		set_run_mode(ScopeRunMode::Stop);
	Q_EMIT frame_ready();
}

void OscilloscopeDevice::feed_in_analog(shared_ptr<sigrok::Analog> sr_analog)
{
	// Without frames (another driver), fall back to the time signals.
	if (!frame_in_) {
		HardwareDevice::feed_in_analog(sr_analog);
		return;
	}

	const size_t sample_count = sr_analog->num_samples();
	if (sample_count == 0)
		return;
	const auto sr_channels = sr_analog->channels();
	const size_t channel_count = sr_channels.size();

	std::unique_ptr<float[]> data(new float[sample_count * channel_count]);
	sr_analog->get_data_as_float(data.get());

	for (size_t ch_idx = 0; ch_idx < channel_count; ch_idx++) {
		const string name = sr_channels.at(ch_idx)->name();
		auto it = frame_in_->samples.find(name);
		if (it == frame_in_->samples.end()) {
			frame_in_->channel_names.push_back(name);
			it = frame_in_->samples.emplace(name, vector<float>()).first;
		}
		auto &dst = it->second;
		dst.reserve(dst.size() + sample_count);
		for (size_t i = 0; i < sample_count; i++)
			dst.push_back(data[i * channel_count + ch_idx]);
	}
}

} // namespace devices
} // namespace sv
