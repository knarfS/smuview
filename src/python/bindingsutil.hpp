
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

#ifndef PYTHON_BINDINGSUTIL_HPP
#define PYTHON_BINDINGSUTIL_HPP

#include <pybind11/pytypes.h>

#include "src/devices/deviceenums.hpp"

namespace py = pybind11;

namespace sv {

namespace devices {
class Configurable;
}

namespace python {
namespace bindingsutil {

/**
 * Check if the driver is a power supply or a electronic load.
 *
 * @param sr_driver The sigrok Driver to check.
 *
 * @return true, if the driver is a power supply or a electronic load.
 */
void configurable_set_config(
	const sv::devices::Configurable &configurable,
	sv::devices::ConfigKey config_key,
	py::object value);

} // namespace bindingsutil
} // namespace python
} // namespace sv

#endif // PYTHON_BINDINGSUTIL_HPP
