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

#ifndef UI_VIEWS_GENERATORCONTROLVIEW_HPP
#define UI_VIEWS_GENERATORCONTROLVIEW_HPP

#include <memory>

#include <QSettings>
#include <QUuid>

#include "src/ui/views/baseview.hpp"

using std::shared_ptr;

namespace sv {

class Session;

namespace devices {
class BaseDevice;
class Configurable;
}

namespace ui {

namespace datatypes {
class BoolButton;
class DoubleSpinBox;
class StringComboBox;
}

namespace views {

/**
 * Control of a built-in function generator (e.g. of a scope): output on/off,
 * waveform, frequency, amplitude, offset and duty cycle.
 */
class GeneratorControlView : public BaseView
{
	Q_OBJECT

public:
	GeneratorControlView(Session& session,
		shared_ptr<sv::devices::Configurable> configurable,
		QUuid uuid = QUuid(),
		QWidget* parent = nullptr);

	QString title() const override;

	void save_settings(QSettings &settings,
		shared_ptr<sv::devices::BaseDevice> origin_device = nullptr) const override;
	static GeneratorControlView *init_from_settings(
		Session &session, QSettings &settings, QUuid uuid,
		shared_ptr<sv::devices::BaseDevice> origin_device);

private:
	shared_ptr<sv::devices::Configurable> configurable_;

	ui::datatypes::BoolButton *enable_button_;
	ui::datatypes::StringComboBox *waveform_box_;
	ui::datatypes::DoubleSpinBox *frequency_spin_;
	ui::datatypes::DoubleSpinBox *amplitude_spin_;
	ui::datatypes::DoubleSpinBox *offset_spin_;
	ui::datatypes::DoubleSpinBox *duty_spin_;

	void setup_ui();

};

} // namespace views
} // namespace ui
} // namespace sv

#endif // UI_VIEWS_GENERATORCONTROLVIEW_HPP
