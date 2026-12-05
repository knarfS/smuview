/*
 * This file is part of the SmuView project.
 *
 * Copyright (C) 2026 Frank Stettner <frank-stettner@gmx.net>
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

#ifndef CHANNELS_CHANNELREF_HPP
#define CHANNELS_CHANNELREF_HPP

#include <set>
#include <string>

#include "src/channels/channelenums.hpp"
#include "src/devices/deviceref.hpp"

namespace sv {
namespace channels {

struct ChannelRef
{
	devices::DeviceRef device;
	std::set<std::string> channel_group_names;
	std::string id;
	channels::ChannelType type;
	std::string name;
};

} // namespace channels
} // namespace sv

#endif // CHANNELS_CHANNELREF_HPP
