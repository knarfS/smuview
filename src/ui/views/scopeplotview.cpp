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

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <vector>

#include <QDateTime>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QPen>
#include <QVBoxLayout>

#include <qwt_legend.h>
#include <qwt_legend_label.h>
#include <qwt_plot.h>
#include <qwt_plot_canvas.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_marker.h>
#include <qwt_scale_div.h>
#include <qwt_scale_engine.h>
#include <qwt_text.h>

#include "scopeplotview.hpp"
#include "src/session.hpp"
#include "src/util.hpp"
#include "src/channels/basechannel.hpp"
#include "src/data/datautil.hpp"
#include "src/data/properties/baseproperty.hpp"
#include "src/data/properties/doubleproperty.hpp"
#include "src/data/properties/rationalproperty.hpp"
#include "src/data/properties/stringproperty.hpp"
#include "src/devices/configurable.hpp"
#include "src/devices/oscilloscopedevice.hpp"

using std::dynamic_pointer_cast;
using std::vector;
using sv::devices::ConfigKey;
using sv::devices::ScopeFrame;
using sv::devices::ScopeRunMode;

namespace sv {
namespace ui {
namespace views {

namespace {

/** Divisions on the screen, as on a bench scope. */
const int HORIZ_DIVS = 10;
const int VERT_DIVS = 8;
/** Points per curve after min/max decimation. */
const size_t MAX_POINTS = 4000;
/** Interval of the measurement readout, averaged over the frames in it. */
const int64_t MEASURE_INTERVAL_MS = 250;

const QColor channel_colors[] = {
	QColor(0xf5, 0xd0, 0x2a),	// CH1: yellow
	QColor(0x2a, 0xc8, 0xf5),	// CH2: cyan
	QColor(0xf5, 0x5a, 0xc8),	// CH3: magenta
	QColor(0x5a, 0xf5, 0x6e),	// CH4: green
};

/** Engineering prefix for a time span: scale factor and unit. */
void time_unit(double span, double &factor, QString &unit)
{
	if (span >= 1) {
		factor = 1; unit = "s";
	} else if (span >= 1e-3) {
		factor = 1e3; unit = "ms";
	} else if (span >= 1e-6) {
		factor = 1e6; unit = QString::fromUtf8("µs");
	} else {
		factor = 1e9; unit = "ns";
	}
}

QString format_si(double value, const QString &unit, int digits = 4)
{
	const double a = std::fabs(value);
	QString prefix;
	double v = value;
	if (a >= 1e6) {
		v = value / 1e6; prefix = "M";
	} else if (a >= 1e3) {
		v = value / 1e3; prefix = "k";
	} else if (a >= 1 || a == 0) {
		prefix = "";
	} else if (a >= 1e-3) {
		v = value * 1e3; prefix = "m";
	} else if (a >= 1e-6) {
		v = value * 1e6; prefix = QString::fromUtf8("µ");
	} else {
		v = value * 1e9; prefix = "n";
	}
	return QString("%1 %2%3").arg(v, 0, 'g', digits).arg(prefix, unit);
}

/**
 * A value with an SI prefix and a fixed number of significant digits,
 * keeping trailing zeros so that the readout does not change width.
 */
QString format_fixed(double value, const QString &unit, int digits = 4)
{
	if (!std::isfinite(value))
		return QString("---");
	const double a = std::fabs(value);
	static const struct { double scale; const char *prefix; } prefixes[] = {
		{ 1e6, "M" }, { 1e3, "k" }, { 1, "" }, { 1e-3, "m" }, { 1e-6, "\u00b5" },
	};
	double scale = 1e-9;
	QString prefix("n");
	for (const auto &p : prefixes) {
		if (a >= p.scale * 0.9995) {
			scale = p.scale;
			prefix = QString::fromUtf8(p.prefix);
			break;
		}
	}
	if (a == 0) {
		scale = 1;
		prefix = "";
	}
	const double v = value / scale;
	const int int_digits = std::fabs(v) >= 1
		? static_cast<int>(std::floor(std::log10(std::fabs(v) * 1.0005))) + 1 : 1;
	const int decimals = std::max(0, digits - int_digits);
	return QString("%1 %2%3").arg(v, 0, 'f', decimals).arg(prefix, unit);
}

struct Measurement
{
	double vmin, vmax, mean, rms, freq;
};

/**
 * Measure a record. Below min_hyst (volts) of swing there is no frequency,
 * so that the noise of an open input gives none.
 */
Measurement measure(const vector<float> &s, double samplerate,
	double min_hyst)
{
	Measurement m { 0, 0, 0, 0, 0 };
	if (s.empty())
		return m;
	double sum = 0, sum2 = 0;
	float lo = s[0], hi = s[0];
	for (float v : s) {
		sum += v;
		sum2 += static_cast<double>(v) * v;
		lo = std::min(lo, v);
		hi = std::max(hi, v);
	}
	m.vmin = lo;
	m.vmax = hi;
	m.mean = sum / s.size();
	m.rms = std::sqrt(sum2 / s.size());

	// Frequency from rising crossings of the mid level, with hysteresis.
	const double mid = (hi + lo) / 2;
	const double hyst = std::max((hi - lo) * 0.1, min_hyst);
	if (samplerate <= 0 || hi - lo <= 2 * hyst)
		return m;
	bool armed = false;
	int64_t first = -1, last = -1;
	size_t count = 0;
	for (size_t i = 0; i < s.size(); i++) {
		if (s[i] < mid - hyst) {
			armed = true;
		} else if (armed && s[i] > mid + hyst) {
			armed = false;
			if (first < 0)
				first = static_cast<int64_t>(i);
			else
				count++;
			last = static_cast<int64_t>(i);
		}
	}
	if (count > 0 && last > first)
		m.freq = samplerate * count / static_cast<double>(last - first);
	return m;
}

} // namespace

ScopePlotView::ScopePlotView(Session &session,
		shared_ptr<sv::devices::OscilloscopeDevice> device,
		QUuid uuid, QWidget *parent) :
	BaseView(session, uuid, parent),
	device_(device),
	last_measure_time_(0),
	shown_frame_(0),
	last_fps_time_(0),
	last_fps_frame_(0),
	fps_(0)
{
	id_ = "scopeplot:" + util::format_uuid(uuid_);

	setup_ui();
	setup_toolbar();

	refresh_timer_ = new QTimer(this);
	connect(refresh_timer_, &QTimer::timeout, this, &ScopePlotView::on_refresh);
	refresh_timer_->start(30);
	connect(device_.get(), &sv::devices::OscilloscopeDevice::run_mode_changed,
		this, &ScopePlotView::on_run_mode_changed, Qt::QueuedConnection);
	on_run_mode_changed();
}

QString ScopePlotView::title() const
{
	return tr("Scope") + " " + device_->short_name();
}

void ScopePlotView::setup_ui()
{
	auto *layout = new QVBoxLayout();
	layout->setContentsMargins(2, 2, 2, 2);

	plot_ = new QwtPlot();
	plot_->setCanvasBackground(QColor(0x14, 0x16, 0x1a));
	plot_->setAxisTitle(QwtPlot::yLeft, tr("Voltage (V)"));
	plot_->setAxisTitle(QwtPlot::xBottom, tr("Time"));
	plot_->setAutoReplot(false);
	plot_->setMinimumHeight(300);

	grid_ = new QwtPlotGrid();
	grid_->setMajorPen(QPen(QColor(0x50, 0x55, 0x5c), 0, Qt::DotLine));
	grid_->setMinorPen(QPen(QColor(0x2c, 0x30, 0x35), 0, Qt::DotLine));
	grid_->enableXMin(false);
	grid_->enableYMin(false);
	grid_->attach(plot_);

	trigger_time_marker_ = new QwtPlotMarker();
	trigger_time_marker_->setLineStyle(QwtPlotMarker::VLine);
	trigger_time_marker_->setLinePen(QPen(QColor(0xff, 0x80, 0x30), 1,
		Qt::DashLine));
	trigger_time_marker_->setXValue(0);
	trigger_time_marker_->attach(plot_);
	trigger_time_marker_->hide();

	trigger_level_marker_ = new QwtPlotMarker();
	trigger_level_marker_->setLineStyle(QwtPlotMarker::HLine);
	trigger_level_marker_->setLinePen(QPen(QColor(0xff, 0x80, 0x30), 1,
		Qt::DashLine));
	trigger_level_marker_->attach(plot_);
	trigger_level_marker_->hide();

	// Click a channel in the legend to show or hide it: channels with the
	// same signal lie on top of each other.
	legend_ = new QwtLegend();
	legend_->setDefaultItemMode(QwtLegendData::Checkable);
	legend_->setToolTip(tr("Click a channel to show or hide it"));
	plot_->insertLegend(legend_, QwtPlot::TopLegend);
	connect(legend_, &QwtLegend::checked, this,
		[this](const QVariant &info, bool on, int) {
			QwtPlotItem *item = plot_->infoToItem(info);
			if (!item)
				return;
			const string name = item->title().text().toStdString();
			if (on)
				hidden_channels_.erase(name);
			else
				hidden_channels_.insert(name);
			item->setVisible(on);
			plot_->replot();
		});

	layout->addWidget(plot_, 1);

	measure_label_ = new QLabel();
	measure_label_->setTextFormat(Qt::RichText);
	measure_label_->setTextInteractionFlags(Qt::TextSelectableByMouse);
	measure_label_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
	layout->addWidget(measure_label_);

	this->central_widget_->setLayout(layout);
}

void ScopePlotView::setup_toolbar()
{
	toolbar_ = new QToolBar(tr("Scope Toolbar"));
	toolbar_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

	run_action_ = new QAction(tr("Run"), this);
	run_action_->setCheckable(true);
	run_action_->setIcon(QIcon::fromTheme("media-playback-start",
		QIcon(":/icons/media-playback-start.png")));
	connect(run_action_, &QAction::triggered, this, [this]() {
		device_->set_run_mode(ScopeRunMode::Run);
	});
	toolbar_->addAction(run_action_);

	single_action_ = new QAction(tr("Single"), this);
	single_action_->setCheckable(true);
	single_action_->setIcon(QIcon::fromTheme("media-skip-forward",
		QIcon(":/icons/media-skip-forward.png")));
	connect(single_action_, &QAction::triggered, this, [this]() {
		device_->set_run_mode(ScopeRunMode::Single);
	});
	toolbar_->addAction(single_action_);

	stop_action_ = new QAction(tr("Stop"), this);
	stop_action_->setCheckable(true);
	stop_action_->setIcon(QIcon::fromTheme("media-playback-stop",
		QIcon(":/icons/media-playback-stop.png")));
	connect(stop_action_, &QAction::triggered, this, [this]() {
		device_->set_run_mode(ScopeRunMode::Stop);
	});
	toolbar_->addAction(stop_action_);

	toolbar_->addSeparator();
	autoscale_action_ = new QAction(tr("Autoscale Y"), this);
	autoscale_action_->setCheckable(true);
	autoscale_action_->setToolTip(
		tr("Scale the voltage axis to the signal instead of the input range"));
	connect(autoscale_action_, &QAction::toggled, this, [this]() {
		shown_frame_ = 0;	// Redraw the frame with the new scale.
	});
	toolbar_->addAction(autoscale_action_);

	toolbar_->addSeparator();
	status_label_ = new QLabel(tr("Waiting for data"));
	toolbar_->addWidget(status_label_);

	this->addToolBar(Qt::TopToolBarArea, toolbar_);
}

void ScopePlotView::on_run_mode_changed()
{
	const ScopeRunMode mode = device_->run_mode();
	run_action_->setChecked(mode == ScopeRunMode::Run);
	single_action_->setChecked(mode == ScopeRunMode::Single);
	stop_action_->setChecked(mode == ScopeRunMode::Stop);
}

QwtPlotCurve *ScopePlotView::curve_for(const string &name, size_t index)
{
	const auto it = curves_.find(name);
	if (it != curves_.end())
		return it->second;

	auto *curve = new QwtPlotCurve(QString::fromStdString(name));
	curve->setPen(QPen(channel_colors[index % 4], 1));
	curve->setRenderHint(QwtPlotItem::RenderAntialiased, false);
	curve->setPaintAttribute(QwtPlotCurve::FilterPoints, true);
	curve->setLegendAttribute(QwtPlotCurve::LegendShowLine, true);
	// CH1 on top, as on a bench scope.
	curve->setZ(100 - static_cast<double>(index));
	curve->attach(plot_);
	curve->setVisible(hidden_channels_.count(name) == 0);
	curves_[name] = curve;
	auto *label = qobject_cast<QwtLegendLabel *>(
		legend_->legendWidget(plot_->itemToInfo(curve)));
	if (label)
		label->setChecked(curve->isVisible());
	return curve;
}

/** Full scale (+/-) of a channel's input range, from its V/div. */
double ScopePlotView::channel_range(const string &name) const
{
	const auto configurables = device_->configurable_map();
	const auto it = configurables.find(name);
	if (it == configurables.end() || !it->second)
		return 0;
	auto prop = dynamic_pointer_cast<data::properties::RationalProperty>(
		it->second->get_property(ConfigKey::VDiv));
	if (!prop || !prop->is_getable())
		return 0;
	const auto vdiv = prop->rational_value();
	if (vdiv.second == 0)
		return 0;
	return static_cast<double>(vdiv.first) / vdiv.second * VERT_DIVS / 2;
}

/** Trigger level in volts and the trigger source; NaN without a trigger. */
double ScopePlotView::trigger_level(string &source) const
{
	const auto configurables = device_->configurable_map();
	const auto it = configurables.find("");
	if (it == configurables.end() || !it->second)
		return std::numeric_limits<double>::quiet_NaN();
	auto src = it->second->get_property(ConfigKey::TriggerSource);
	auto lvl = dynamic_pointer_cast<data::properties::DoubleProperty>(
		it->second->get_property(ConfigKey::TriggerLevel));
	if (!src || !lvl || !src->is_getable() || !lvl->is_getable())
		return std::numeric_limits<double>::quiet_NaN();
	source = src->value().toString().toStdString();
	if (source.empty() || source == "none")
		return std::numeric_limits<double>::quiet_NaN();
	return lvl->double_value();
}

void ScopePlotView::on_refresh()
{
	auto frame = device_->last_frame();
	if (!frame || frame->number == shown_frame_)
		return;

	const int64_t now = QDateTime::currentMSecsSinceEpoch();
	if (last_fps_time_ == 0) {
		last_fps_time_ = now;
		last_fps_frame_ = frame->number;
	} else if (now - last_fps_time_ >= 1000) {
		fps_ = (frame->number - last_fps_frame_) * 1000.0 /
			(now - last_fps_time_);
		last_fps_time_ = now;
		last_fps_frame_ = frame->number;
	}

	shown_frame_ = frame->number;
	show_frame(*frame);
}

void ScopePlotView::show_frame(const ScopeFrame &frame)
{
	const double rate = frame.samplerate > 0
		? static_cast<double>(frame.samplerate) : 1.0;
	size_t length = 0;
	for (const auto &name : frame.channel_names)
		length = std::max(length, frame.samples.at(name).size());
	if (length == 0)
		return;

	// Time axis: zero at the trigger, else at the first sample.
	const int64_t t0_index = frame.trigger_index >= 0 ? frame.trigger_index : 0;
	double t_start = -t0_index / rate;
	double t_end = (static_cast<int64_t>(length) - t0_index) / rate;
	// Keep the screen fixed to the configured record: the scope may have
	// fewer pre-trigger samples than asked for, right after arming.
	if (frame.trigger_index >= 0) {
		const auto configurables = device_->configurable_map();
		const auto it = configurables.find("");
		if (it != configurables.end() && it->second) {
			auto len_prop = it->second->get_property(ConfigKey::LimitSamples);
			auto pos_prop = dynamic_pointer_cast<data::properties::DoubleProperty>(
				it->second->get_property(ConfigKey::HorizTriggerPos));
			if (len_prop && pos_prop && len_prop->is_getable() &&
					pos_prop->is_getable() && pos_prop->is_listable() &&
					pos_prop->max() <= 1) {
				const double n = len_prop->value().toDouble();
				const double pre = std::round(n * pos_prop->double_value());
				if (n > 0) {
					t_start = -pre / rate;
					t_end = (n - pre) / rate;
				}
			}
		}
	}
	double factor;
	QString unit;
	time_unit(t_end - t_start, factor, unit);

	double range = 0, ymin = 0, ymax = 0;
	bool first = true;
	for (auto &c : curves_)
		c.second->hide();

	size_t index = 0;
	for (const auto &name : frame.channel_names) {
		const auto &s = frame.samples.at(name);
		auto *curve = curve_for(name, index);
		++index;
		if (s.empty())
			continue;

		// Min/max decimation keeps the peaks of long records.
		QVector<QPointF> points;
		const size_t n = s.size();
		if (n <= MAX_POINTS) {
			points.reserve(static_cast<int>(n));
			for (size_t i = 0; i < n; i++)
				points.append(QPointF(
					(static_cast<double>(i) - t0_index) / rate * factor, s[i]));
		} else {
			const size_t bins = MAX_POINTS / 2;
			points.reserve(static_cast<int>(2 * bins));
			for (size_t b = 0; b < bins; b++) {
				const size_t i0 = b * n / bins, i1 = (b + 1) * n / bins;
				size_t imin = i0, imax = i0;
				for (size_t i = i0 + 1; i < i1; i++) {
					if (s[i] < s[imin])
						imin = i;
					if (s[i] > s[imax])
						imax = i;
				}
				const size_t ia = std::min(imin, imax), ib = std::max(imin, imax);
				points.append(QPointF(
					(static_cast<double>(ia) - t0_index) / rate * factor, s[ia]));
				points.append(QPointF(
					(static_cast<double>(ib) - t0_index) / rate * factor, s[ib]));
			}
		}
		curve->setSamples(points);
		curve->setVisible(hidden_channels_.count(name) == 0);

		// Hysteresis of at least 1 % of the input range (a quarter division).
		const double ch_range = channel_range(name);
		const Measurement m = measure(s, frame.samplerate, ch_range * 0.01);
		if (first) {
			ymin = m.vmin;
			ymax = m.vmax;
			first = false;
		} else {
			ymin = std::min(ymin, m.vmin);
			ymax = std::max(ymax, m.vmax);
		}
		range = std::max(range, ch_range);

		if (measure_sums_.find(name) == measure_sums_.end())
			measure_order_.push_back(name);
		auto &sum = measure_sums_[name];
		sum.vpp += m.vmax - m.vmin;
		sum.mean += m.mean;
		sum.rms += m.rms;
		sum.count++;
		if (m.freq > 0) {
			sum.freq += m.freq;
			sum.freq_count++;
		}
	}

	// Average the readout over a few frames: per frame it is unreadable.
	const int64_t now = QDateTime::currentMSecsSinceEpoch();
	if (now - last_measure_time_ >= MEASURE_INTERVAL_MS) {
		last_measure_time_ = now;
		show_measurements();
	}

	// Voltage axis: the input range, or the signal with a margin.
	if (autoscale_action_->isChecked() || range <= 0) {
		const double span = std::max(ymax - ymin, 1e-3);
		ymin -= span * 0.1;
		ymax += span * 0.1;
		plot_->setAxisAutoScale(QwtPlot::yLeft, false);
		plot_->setAxisScale(QwtPlot::yLeft, ymin, ymax);
	} else {
		plot_->setAxisScale(QwtPlot::yLeft, -range, range, range / (VERT_DIVS / 2));
	}

	const double x0 = t_start * factor, x1 = t_end * factor;
	plot_->setAxisMaxMajor(QwtPlot::xBottom, HORIZ_DIVS);
	plot_->setAxisScale(QwtPlot::xBottom, x0, x1);
	plot_->setAxisTitle(QwtPlot::xBottom,
		frame.trigger_index >= 0
			? tr("Time from trigger (%1)").arg(unit)
			: tr("Time (%1)").arg(unit));

	trigger_time_marker_->setVisible(frame.trigger_index >= 0);
	string source;
	const double level = trigger_level(source);
	trigger_level_marker_->setVisible(!std::isnan(level));
	if (!std::isnan(level))
		trigger_level_marker_->setYValue(level);

	status_label_->setText(tr("Frame %1  |  %2 samples @ %3  |  %4 frames/s")
		.arg(frame.number)
		.arg(length)
		.arg(format_si(rate, "Sa/s"))
		.arg(fps_, 0, 'f', 1));

	plot_->replot();
}

void ScopePlotView::show_measurements()
{
	QString html("<table cellspacing='0' cellpadding='1'><tr><td></td>");
	for (const auto &h : { tr("Vpp"), tr("Freq"), tr("Mean"), tr("RMS") })
		html += QString("<td align='right'>&nbsp;&nbsp;%1</td>").arg(h);
	html += "</tr>";

	size_t index = 0;
	for (const auto &name : measure_order_) {
		const QColor color = channel_colors[index++ % 4];
		auto &sum = measure_sums_[name];
		if (sum.count == 0)
			continue;
		const double n = static_cast<double>(sum.count);
		const QString freq = sum.freq_count > 0
			? format_fixed(sum.freq / sum.freq_count, "Hz", 6)
			: QString("---");
		html += QString("<tr><td><b style='color:%1'>%2</b></td>")
			.arg(color.darker(130).name(),
				QString::fromStdString(name).toHtmlEscaped());
		for (const auto &v : { format_fixed(sum.vpp / n, "V"), freq,
				format_fixed(sum.mean / n, "V"), format_fixed(sum.rms / n, "V") })
			html += QString("<td align='right'>&nbsp;&nbsp;%1</td>")
				.arg(QString(v).replace(' ', "&nbsp;"));
		html += "</tr>";
		sum = MeasureSum();
	}
	html += "</table>";
	measure_label_->setText(html);
}

} // namespace views
} // namespace ui
} // namespace sv
