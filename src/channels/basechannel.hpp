/*
 * This file is part of the SmuView project.
 *
 * Copyright (C) 2012 Joel Holdsworth <joel@airwebreathe.org.uk>
 * Copyright (C) 2016 Soeren Apel <soeren@apelpie.net>
 * Copyright (C) 2016-2026 Frank Stettner <frank-stettner@gmx.net>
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

#ifndef CHANNELS_BASECHANNEL_HPP
#define CHANNELS_BASECHANNEL_HPP

#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include <QObject>
#include <QSettings>
#include <QString>

#include "src/channels/channelenums.hpp"
#include "src/channels/channelspec.hpp"
#include "src/data/datautil.hpp"
#include "src/devices/deviceref.hpp"

using std::mutex;
using std::set;
using std::shared_ptr;
using std::string;
using std::vector;
using sv::data::measured_quantity_t;

namespace sigrok {
class Channel;
}

namespace sv {

namespace data {
class BaseSignal;
}

namespace channels {

class BaseChannel : public QObject
{
	Q_OBJECT

public:
	BaseChannel(
		const channels::ChannelSpec &channel_spec,
		channels::ChannelType type,
		const devices::DeviceRef &parent_device);

	virtual ~BaseChannel();

public:
	/**
	 * Return the underlying sigrok channel.
	 *
	 * HardwareChannels always have a sigrok channel, UserChannels only have a
	 * sigrok channel when created in a UserDevice!
	 */
	shared_ptr<sigrok::Channel> sr_channel() const;

	/**
	 * Get the per device unique id for this channel.
	 */
	string id() const;

	/**
	 * Get the immutable name of this channel.
	 */
	string name() const;

	/**
	 * Get the display name of this channel.
	 */
	QString display_name() const;

	/**
	 * Get the index number of this channel, assigned by the device driver
	 * for hardware channels.
	 */
	unsigned int index() const;

	/**
	 * Get the type of this channel.
	 */
	ChannelType type() const;

	/**
	 * Return enabled status of this channel.
	 */
	bool enabled() const;

	/**
	 * Set the enabled status of this channel.
	 */
	void set_enabled(bool enabled);

	/**
	 * Does this channel have just one signal, that quantity doesn't change.
	 */
	bool fixed_signal() const;

	/**
	 * Set if this channel has just one signal, that quantity doesn't change.
	 *
	 * At the moment, this is changed/set after the channel is created,
	 * e.g. for SourceSinkDevice::init_channels() which is called after
	 * HardwareDevice::init_channels().
	 *
	 * TODO: Pass fixed_signal to make_shared in BaseDevice::create_sr_channel()
	 */
	void set_fixed_signal(bool fixed_signal);

	/**
	 * Return the parent device reference, this channel belongs to.
	 */
	const devices::DeviceRef &parent_device_ref() const;

	/**
	 * Get the channel group name, the channel is in. Returns "" if the channel
	 * is not in a channel group and directly linked to the device.
	 */
	set<string> channel_group_names() const;

	/**
	 * Add a signal by its quantity, quantity_flags and unit, if a signal with
	 * these properties does not exists, a new AnalogTimeSignal is created and
	 * added.
	 * This signal becomes the current active signal.
	 */
	shared_ptr<data::BaseSignal> add_signal(
		data::Quantity quantity,
		set<data::QuantityFlag> quantity_flags,
		data::Unit unit,
		const string &custom_name = "");

	/**
	 * Get an existing signal by its quantity, quantity_flags, unit and custom
	 * name, if already added to and available for the channel.
	 * When unit is `Unit::Unknown`, the unit is ignored and the first matching
	 * signal form this channel is returned.
	 * Same for custom name, when empty, the name is ignored and the first
	 * matching signal is returned.
	 */
	shared_ptr<data::BaseSignal> get_signal(
		data::Quantity quantity,
		set<data::QuantityFlag> quantity_flags,
		data::Unit unit,
		const string &custom_name = "");

	/**
	 * Get the currently active signal
	 */
	shared_ptr<data::BaseSignal> current_signal();

	/**
	 * Get all signals for this channel.
	 */
	vector<shared_ptr<data::BaseSignal>> signals();

	/**
	 * Delete all signals from this channel
	 */
	void clear_signals();

	virtual void save_settings(QSettings &settings) const;
	virtual void restore_settings(QSettings &settings);

protected:
	/** The underlying sigrok channel object. */
	const shared_ptr<sigrok::Channel> sr_channel_;
	/** The unique id of this channel. */
	const string id_;
	/** The immutable name of this channel. */
	const string name_;
	/** Index of this channel. */
	const unsigned int index_;
	/** Type of this channel. */
	const ChannelType type_;

	/** The parent device, this channel belongs to. */
	const devices::DeviceRef parent_device_ref_;
	/** The channel group names this channel belongs to. */
	const set<string> channel_group_names_;

	/**
	 * `true`, if this channel has only one signal with a fixed measurement
	 * quantity.
	 */
	bool fixed_signal_;
	/** The currently active signal */
	shared_ptr<data::BaseSignal> current_signal_;
	/** All signals of this channel */
	vector<shared_ptr<data::BaseSignal>> signals_;
	/** Protects signals_ and current_signal_ */
	mutex signals_mutex_;

private:
	/**
	 * `BaseChannel::get_signal()` variant without a mutex.
	 */
	shared_ptr<data::BaseSignal> get_signal_unlocked(
		data::Quantity quantity,
		set<data::QuantityFlag> quantity_flags,
		data::Unit unit,
		const string &custom_name = "");


Q_SIGNALS:
	void enabled_changed(const bool enabled);
	void signal_added(shared_ptr<sv::data::BaseSignal> signal);
	void signal_changed(shared_ptr<sv::data::BaseSignal> signal);

};

} // namespace channels
} // namespace sv

#endif // CHANNELS_BASECHANNEL_HPP
