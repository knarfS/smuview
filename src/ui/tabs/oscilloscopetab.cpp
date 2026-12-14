/*
 * This file is part of the SmuView project.
 *
 * Copyright (C) 2019-2026 Frank Stettner <frank-stettner@gmx.net>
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

#include <memory>

#include <QDebug>
#include <QHBoxLayout>
#include <QGroupBox>

#include <libsigrokcxx/libsigrokcxx.hpp>

#include "oscilloscopetab.hpp"
#include "src/devices/oscilloscopedevice.hpp"
#include "src/ui/views/scopeplotview.hpp"
#include "src/settingsmanager.hpp"
#include "src/channels/basechannel.hpp"
#include "src/data/analogtimesignal.hpp"
#include "src/data/basesignal.hpp"
#include "src/devices/basedevice.hpp"
#include "src/devices/configurable.hpp"
#include "src/devices/hardwaredevice.hpp"
#include "src/ui/tabs/devicetab.hpp"
#include "src/ui/views/scopetriggercontrolview.hpp"
#include "src/ui/views/viewhelper.hpp"

using std::dynamic_pointer_cast;
using std::static_pointer_cast;

namespace sv {
namespace ui {
namespace tabs {

OscilloscopeTab::OscilloscopeTab(Session &session,
		shared_ptr<sv::devices::HardwareDevice> device, QWidget *parent) :
	DeviceTab(session, device, parent)
{
	// The scope screen is not part of the saved settings yet: always build
	// the default layout.
	setup_ui();
}

void OscilloscopeTab::setup_ui()
{
	auto hw_device = static_pointer_cast<sv::devices::HardwareDevice>(device_);

	// Device control(s)
	for (const auto &c_pair : hw_device->configurable_map()) {
		auto configurable = c_pair.second;
		if (!configurable->is_controllable())
			continue;

		auto configurable_views = views::viewhelper::get_views_for_configurable(
			session_, configurable);
		for (const auto &configurable_view : configurable_views) {
			add_view(configurable_view, Qt::BottomDockWidgetArea);
		}
	}

	// Scope screen with the latest frame of all channels
	auto scope_device =
		dynamic_pointer_cast<sv::devices::OscilloscopeDevice>(device_);
	if (scope_device) {
		auto *plot_view = new ui::views::ScopePlotView(session_, scope_device);
		add_view(plot_view, Qt::TopDockWidgetArea);
	}
}

} // namespace tabs
} // namespace ui
} // namespace sv
