/*
 * This file is part of the SmuView project.
 *
 * Copyright (C) 2012 Joel Holdsworth <joel@airwebreathe.org.uk>
 * Copyright (C) 2016 Soeren Apel <soeren@apelpie.net>
 * Copyright (C) 2017-2026 Frank Stettner <frank-stettner@gmx.net>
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
#include <set>
#include <string>
#include <vector>

#include <QDebug>
#include <QString>

#include <libsigrokcxx/libsigrokcxx.hpp>

#include "basechannel.hpp"
#include "src/util.hpp"
#include "src/channels/channelenums.hpp"
#include "src/channels/channelspec.hpp"
#include "src/data/analogtimesignal.hpp"
#include "src/data/basesignal.hpp"
#include "src/data/datautil.hpp"
#include "src/devices/basedevice.hpp"
#include "src/devices/deviceref.hpp"

using std::make_shared;
using std::set;
using std::shared_ptr;
using std::string;
using std::vector;
using sv::data::measured_quantity_t;

Q_DECLARE_METATYPE(std::shared_ptr<sv::data::BaseSignal>)

namespace sv {
namespace channels {

BaseChannel::BaseChannel(
		const channels::ChannelSpec &channel_spec,
		channels::ChannelType type,
		const devices::DeviceRef &parent_device) :
	sr_channel_(channel_spec.sr_channel),
	id_(channel_spec.id),
	name_(channel_spec.name),
	index_(channel_spec.index),
	type_(type),
	parent_device_ref_(parent_device),
	channel_group_names_(channel_spec.channel_group_names),
	fixed_signal_(false),
	current_signal_(nullptr)
{
	qWarning() << "Init channel " << QString::fromStdString(name_);
}

BaseChannel::~BaseChannel()
{
	qWarning() << "BaseChannel::~BaseChannel(): " <<
		QString::fromStdString(name());
}

shared_ptr<sigrok::Channel> BaseChannel::sr_channel() const
{
	return sr_channel_;
}

string BaseChannel::id() const
{
	return id_;
}

string BaseChannel::name() const
{
	return name_;
}

QString BaseChannel::display_name() const
{
	return QString::fromStdString(name_);
}

unsigned int BaseChannel::index() const
{
	return index_;
}

ChannelType BaseChannel::type() const
{
	return type_;
}

bool BaseChannel::enabled() const
{
	return (sr_channel_) ? sr_channel_->enabled() : true;
}

void BaseChannel::set_enabled(bool enabled)
{
	if (sr_channel_) {
		sr_channel_->set_enabled(enabled);
		Q_EMIT enabled_changed(enabled);
	}
}

bool BaseChannel::fixed_signal() const
{
	return fixed_signal_;
}

void BaseChannel::set_fixed_signal(bool fixed_signal)
{
	fixed_signal_ = fixed_signal;
}

const devices::DeviceRef &BaseChannel::parent_device_ref() const
{
	return parent_device_ref_;
}

set<string> BaseChannel::channel_group_names() const
{
	return channel_group_names_;
}

shared_ptr<data::BaseSignal> BaseChannel::add_signal(
	data::Quantity quantity,
	set<data::QuantityFlag> quantity_flags,
	data::Unit unit,
	const string &custom_name)
{
	shared_ptr<data::BaseSignal> signal;
	bool sig_added = false;

	{
		std::scoped_lock lock(signals_mutex_);

		/* This is already the current signal */
		if (current_signal_ && current_signal_->quantity() == quantity &&
				current_signal_->quantity_flags() == quantity_flags &&
				current_signal_->unit() == unit &&
				(custom_name.empty() || current_signal_->name() == custom_name))
			return current_signal_;

		if (!signals_.empty() && fixed_signal_) {
			qCritical() << "WARNING: Adding unexpected signal ["
				<< data::datautil::format_quantity(quantity) << " "
				<< data::datautil::format_quantity_flags(quantity_flags, " ")
				<< " to the fixed channel " << display_name()
				<< " with an already existing signal "
				<< current_signal_->display_name();
			qCritical() << "WARNING: The sigrok device driver is probably "
				<< "sending a wrong qunatity or wrong mq_flags.";
			qCritical() << "WARNING: Please fix this in the libsigrok driver!";
		}

		signal = get_signal_unlocked(
			quantity, quantity_flags, unit, custom_name);
		if (signal == nullptr) {
			signal = make_shared<data::AnalogTimeSignal>(
				quantity, quantity_flags, unit, custom_name,
				channels::ChannelRef {
					parent_device_ref_, channel_group_names_,
					id_, type_, name_});
			signals_.push_back(signal);
			sig_added = true;

			qInfo() << "BaseChannel::add_signal(): New signal added to cannel "
				<< display_name() << ": " << signal->display_name();
		}

		current_signal_ = signal;
	}

	if (sig_added)
		Q_EMIT signal_added(signal);
	Q_EMIT signal_changed(signal);

	return signal;
}

shared_ptr<data::BaseSignal> BaseChannel::get_signal(
	data::Quantity quantity,
	set<data::QuantityFlag> quantity_flags,
	data::Unit unit,
	const string &custom_name)
{
	std::scoped_lock lock(signals_mutex_);

	return get_signal_unlocked(quantity, quantity_flags, unit, custom_name);
}

shared_ptr<data::BaseSignal> BaseChannel::get_signal_unlocked(
	data::Quantity quantity,
	set<data::QuantityFlag> quantity_flags,
	data::Unit unit,
	const string &custom_name)
{
	auto it = std::find_if(signals_.begin(), signals_.end(),
		[&](const shared_ptr<data::BaseSignal> &s) {
			return s->quantity() == quantity &&
				s->quantity_flags() == quantity_flags &&
				(unit == data::Unit::Unknown || s->unit() == unit) &&
				(custom_name.empty() || s->name() == custom_name);
		}
	);

	return it != signals_.end() ? *it : nullptr;
}

shared_ptr<data::BaseSignal> BaseChannel::current_signal()
{
	std::scoped_lock lock(signals_mutex_);

	return current_signal_;
}

vector<shared_ptr<data::BaseSignal>> BaseChannel::signals()
{
	std::scoped_lock lock(signals_mutex_);

	return signals_;
}

void BaseChannel::clear_signals()
{
	/* TODO:
	std::scoped_lock lock(signals_mutex_);

	for (const auto &signal_pair : signal_map_) {
		signal_pair.second->
	}
	*/
}

void BaseChannel::save_settings(QSettings &settings) const
{
	settings.setValue("name", QString::fromStdString(name()));
	settings.setValue("enabled", enabled());
}

void BaseChannel::restore_settings(QSettings &settings)
{
	set_enabled(settings.value("enabled").toBool());
}

} // namespace channels
} // namespace sv
