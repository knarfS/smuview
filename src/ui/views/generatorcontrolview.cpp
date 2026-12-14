/*
 * This file is part of the SmuView project.
 *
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

#include <memory>

#include <QFormLayout>
#include <QSettings>
#include <QUuid>

#include "generatorcontrolview.hpp"
#include "src/session.hpp"
#include "src/settingsmanager.hpp"
#include "src/util.hpp"
#include "src/data/properties/baseproperty.hpp"
#include "src/devices/basedevice.hpp"
#include "src/devices/configurable.hpp"
#include "src/ui/datatypes/boolbutton.hpp"
#include "src/ui/datatypes/doublespinbox.hpp"
#include "src/ui/datatypes/stringcombobox.hpp"

using std::shared_ptr;
using sv::devices::ConfigKey;

namespace sv {
namespace ui {
namespace views {

GeneratorControlView::GeneratorControlView(Session &session,
		shared_ptr<sv::devices::Configurable> configurable,
		QUuid uuid, QWidget *parent) :
	BaseView(session, uuid, parent),
	configurable_(configurable),
	enable_button_(nullptr),
	waveform_box_(nullptr),
	frequency_spin_(nullptr),
	amplitude_spin_(nullptr),
	offset_spin_(nullptr),
	duty_spin_(nullptr)
{
	id_ = "generatorcontrol:" + util::format_uuid(uuid_);

	setup_ui();
}

QString GeneratorControlView::title() const
{
	return tr("Generator") + " " + configurable_->display_name();
}

void GeneratorControlView::setup_ui()
{
	QFormLayout *layout = new QFormLayout();

	if (auto prop = configurable_->get_property(ConfigKey::Enabled)) {
		enable_button_ = new ui::datatypes::BoolButton(prop, true, true);
		layout->addRow(tr("Output"), enable_button_);
	}
	if (auto prop = configurable_->get_property(ConfigKey::PatternMode)) {
		waveform_box_ = new ui::datatypes::StringComboBox(prop, true, true);
		layout->addRow(tr("Waveform"), waveform_box_);
	}
	if (auto prop = configurable_->get_property(ConfigKey::OutputFrequency)) {
		frequency_spin_ = new ui::datatypes::DoubleSpinBox(prop, true, true);
		layout->addRow(tr("Frequency"), frequency_spin_);
	}
	if (auto prop = configurable_->get_property(ConfigKey::Amplitude)) {
		amplitude_spin_ = new ui::datatypes::DoubleSpinBox(prop, true, true);
		// The sigrok key has no unit; the generator works in volts peak-peak.
		amplitude_spin_->setSuffix(" Vpp");
		layout->addRow(tr("Amplitude"), amplitude_spin_);
	}
	if (auto prop = configurable_->get_property(ConfigKey::Offset)) {
		offset_spin_ = new ui::datatypes::DoubleSpinBox(prop, true, true);
		offset_spin_->setSuffix(" V");
		layout->addRow(tr("Offset"), offset_spin_);
	}
	if (auto prop = configurable_->get_property(ConfigKey::DutyCycle)) {
		duty_spin_ = new ui::datatypes::DoubleSpinBox(prop, true, true);
		layout->addRow(tr("Duty cycle"), duty_spin_);
	}

	this->central_widget_->setLayout(layout);
}

void GeneratorControlView::save_settings(QSettings &settings,
	shared_ptr<sv::devices::BaseDevice> origin_device) const
{
	BaseView::save_settings(settings, origin_device);
	SettingsManager::save_configurable(configurable_, settings, origin_device);
}

GeneratorControlView *GeneratorControlView::init_from_settings(
	Session &session, QSettings &settings, QUuid uuid,
	shared_ptr<sv::devices::BaseDevice> origin_device)
{
	auto configurable = SettingsManager::restore_configurable(
		session, settings, origin_device);
	if (configurable)
		return new GeneratorControlView(session, configurable, uuid);
	return nullptr;
}

} // namespace views
} // namespace ui
} // namespace sv
