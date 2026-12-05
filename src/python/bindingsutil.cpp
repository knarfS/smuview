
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

#include <QVariant>
#include <pybind11/pybind11.h>
#include <pybind11/detail/common.h>

#include "bindingsutil.hpp"
#include "src/data/datautil.hpp"
#include "src/data/properties/baseproperty.hpp"
#include "src/devices/configurable.hpp"
#include "src/devices/deviceutil.hpp"

namespace py = pybind11;

namespace sv {
namespace python {
namespace bindingsutil {

namespace {

py::type_error bad_type(const py::object &value, const std::string &key_name,
	const std::string &expected)
{
	return py::type_error("Config key " + key_name + " expects " + expected +
		", got " + std::string(py::str(py::type::of(value).attr("__name__"))));
}

template<typename T>
T try_cast(const py::object &value, const std::string &key_name,
	const std::string &expected)
{
	try {
		return value.cast<T>();
	}
	catch (const py::cast_error &) {
		throw bad_type(value, key_name, expected);
	}
}

} // namespace

void configurable_set_config(
	const devices::Configurable &configurable,
	devices::ConfigKey config_key,
	py::object value)
{
	const auto ck_name =
		sv::devices::deviceutil::format_config_key(config_key).toStdString();
	const auto property = configurable.get_property(config_key);
	if (property == nullptr)
		throw py::value_error("No property for " + ck_name + " found");

	QVariant qvar;
	switch (property->data_type()) {
	case sv::data::DataType::Int32:
		if (!py::isinstance<py::int_>(value) || py::isinstance<py::bool_>(value))
			throw bad_type(value, ck_name, "int");
		qvar = value.cast<int32_t>();
		break;
	case sv::data::DataType::UInt32:
		if (!py::isinstance<py::int_>(value) || py::isinstance<py::bool_>(value))
			throw bad_type(value, ck_name, "int");
		qvar = value.cast<uint32_t>();
		break;
	case sv::data::DataType::UInt64:
		if (!py::isinstance<py::int_>(value) || py::isinstance<py::bool_>(value))
			throw bad_type(value, ck_name, "int");
		qvar = QVariant(static_cast<qulonglong>(value.cast<uint64_t>()));
		break;
	case sv::data::DataType::Double:
		if ((!py::isinstance<py::float_>(value) && !py::isinstance<py::int_>(value)) ||
				py::isinstance<py::bool_>(value))
			throw bad_type(value, ck_name, "float");
		qvar = value.cast<double>();
		break;
	case sv::data::DataType::String:
		if (!py::isinstance<py::str>(value))
			throw bad_type(value, ck_name, "str");
		qvar = QString::fromStdString(value.cast<std::string>());
		break;
	case sv::data::DataType::Bool:
		if (!py::isinstance<py::bool_>(value))
			throw bad_type(value, ck_name, "bool");
		qvar = value.cast<bool>();
		break;
	case sv::data::DataType::MQ:
		qvar = QVariant::fromValue(try_cast<sv::data::measured_quantity_t>(
			value, ck_name, "tuple[Quantity, set[QuantityFlag]]"));
		break;
	case sv::data::DataType::RationalPeriod:
	case sv::data::DataType::RationalVolt: {
		const auto rational = try_cast<sv::data::rational_t>(
			value, ck_name, "tuple[int, int]");
		if (rational.second == 0)
			throw py::value_error("Config key " + ck_name + ": denominator must not be 0");
		qvar = QVariant::fromValue(rational);
		break;
	}
	case sv::data::DataType::UInt64Range: {
		const auto range = try_cast<sv::data::uint64_range_t>(
			value, ck_name, "tuple[int, int]");
		if (range.first > range.second)
			throw py::value_error("Config key " + ck_name + ": low must be <= high");
		qvar = QVariant::fromValue(range);
		break;
	}
	case sv::data::DataType::DoubleRange: {
		const auto range = try_cast<sv::data::double_range_t>(
			value, ck_name, "tuple[float, float]");
		if (range.first > range.second)
			throw py::value_error("Config key " + ck_name + ": low must be <= high");
		qvar = QVariant::fromValue(range);
		break;
	}
	default:
		throw py::type_error("Config key " + ck_name + ": unknown data type");
	}

	property->change_value(qvar);
}

} // namespace bindingsutil
} // namespace python
} // namespace sv
