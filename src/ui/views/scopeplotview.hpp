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

#ifndef UI_VIEWS_SCOPEPLOTVIEW_HPP
#define UI_VIEWS_SCOPEPLOTVIEW_HPP

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <QAction>
#include <QLabel>
#include <QSettings>
#include <QTimer>
#include <QToolBar>
#include <QUuid>

#include "src/ui/views/baseview.hpp"

using std::map;
using std::set;
using std::shared_ptr;
using std::string;
using std::vector;

class QwtLegend;
class QwtPlot;
class QwtPlotCurve;
class QwtPlotGrid;
class QwtPlotMarker;

namespace sv {

class Session;

namespace devices {
class BaseDevice;
class OscilloscopeDevice;
struct ScopeFrame;
}

namespace ui {
namespace views {

/**
 * Oscilloscope screen: the latest frame of all channels against the time
 * from the trigger, with Run / Single / Stop and basic measurements.
 */
class ScopePlotView : public BaseView
{
	Q_OBJECT

public:
	ScopePlotView(Session &session,
		shared_ptr<sv::devices::OscilloscopeDevice> device,
		QUuid uuid = QUuid(),
		QWidget *parent = nullptr);

	QString title() const override;

private:
	/** Measurements of one channel, summed over the frames shown. */
	struct MeasureSum
	{
		double vpp = 0, mean = 0, rms = 0, freq = 0;
		size_t count = 0, freq_count = 0;
	};

	shared_ptr<sv::devices::OscilloscopeDevice> device_;
	QwtPlot *plot_;
	QwtLegend *legend_;
	QwtPlotGrid *grid_;
	QwtPlotMarker *trigger_time_marker_;
	QwtPlotMarker *trigger_level_marker_;
	map<string, QwtPlotCurve *> curves_;
	set<string> hidden_channels_;
	vector<string> measure_order_;
	map<string, MeasureSum> measure_sums_;
	int64_t last_measure_time_;
	QToolBar *toolbar_;
	QAction *run_action_;
	QAction *single_action_;
	QAction *stop_action_;
	QAction *autoscale_action_;
	QLabel *status_label_;
	QLabel *measure_label_;
	QTimer *refresh_timer_;
	uint64_t shown_frame_;
	int64_t last_fps_time_;
	uint64_t last_fps_frame_;
	double fps_;

	void setup_ui();
	void setup_toolbar();
	QwtPlotCurve *curve_for(const string &name, size_t index);
	double channel_range(const string &name) const;
	double trigger_level(string &source) const;
	void show_frame(const sv::devices::ScopeFrame &frame);
	void show_measurements();

private Q_SLOTS:
	void on_refresh();
	void on_run_mode_changed();

};

} // namespace views
} // namespace ui
} // namespace sv

#endif // UI_VIEWS_SCOPEPLOTVIEW_HPP
