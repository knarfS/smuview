/*
 * This file is part of the SmuView project.
 *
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

#include <memory>

#include <QImageWriter>
#include <QFileDialog>
#include <QSettings>
#include <QString>
#include <QToolButton>
#include <QUuid>
#include <QVBoxLayout>
#include <qwt_plot_renderer.h>

#include "baseplotview.hpp"
#include "src/session.hpp"
#include "src/devices/basedevice.hpp"
#include "src/ui/dialogs/plotconfigdialog.hpp"
#include "src/ui/dialogs/plotdiffmarkerdialog.hpp"
#include "src/ui/views/baseview.hpp"
#include "src/ui/widgets/plot/curve.hpp"
#include "src/ui/widgets/plot/plot.hpp"
#include "src/ui/widgets/plot/basecurvedata.hpp"

using std::shared_ptr;

Q_DECLARE_METATYPE(sv::ui::widgets::plot::Curve *)

namespace sv {
namespace ui {
namespace views {

BasePlotView::BasePlotView(Session &session, QUuid uuid, QWidget *parent) :
	BaseView(session, uuid, parent),
	action_add_marker_(new QAction(this)),
	action_add_diff_marker_(new QAction(this)),
	action_zoom_best_fit_(new QAction(this)),
	action_add_curve_(new QAction(this)),
	action_save_(new QAction(this)),
	action_config_plot_(new QAction(this))
{
	setup_ui();
	setup_toolbar();
	connect_signals();

	plot_->start();
}

void BasePlotView::setup_ui()
{
	QVBoxLayout *layout = new QVBoxLayout();

	plot_ = new widgets::plot::Plot(session_);
	plot_->set_update_mode(widgets::plot::PlotUpdateMode::Additive);
	plot_->set_plot_interval(200); // 200ms

	layout->addWidget(plot_);

	this->central_widget_->setLayout(layout);
}

void BasePlotView::setup_toolbar()
{
	add_marker_menu_ = new QMenu();
	update_add_marker_menu();

	add_marker_button_ = new QToolButton();
	add_marker_button_->setText(tr("Add marker"));
	add_marker_button_->setIcon(
		QIcon::fromTheme("snap-orthogonal",
		QIcon(":/icons/snap-orthogonal.png")));
	add_marker_button_->setMenu(add_marker_menu_);
	add_marker_button_->setPopupMode(QToolButton::MenuButtonPopup);

	action_add_diff_marker_->setText(tr("Add diff-marker"));
	action_add_diff_marker_->setIcon(
		QIcon::fromTheme("snap-guideline",
		QIcon(":/icons/snap-guideline.png")));
	action_add_diff_marker_->setDisabled(true);
	connect(action_add_diff_marker_, &QAction::triggered,
		this, &BasePlotView::on_action_add_diff_marker_triggered);

	action_zoom_best_fit_->setText(tr("Best fit"));
	action_zoom_best_fit_->setIcon(
		QIcon::fromTheme("zoom-fit-best",
		QIcon(":/icons/zoom-fit-best.png")));
	connect(action_zoom_best_fit_, &QAction::triggered,
		this, &BasePlotView::on_action_zoom_best_fit_triggered);

	action_add_curve_->setText(tr("Add Curve"));
	action_add_curve_->setIcon(
		QIcon::fromTheme("office-chart-line",
		QIcon(":/icons/office-chart-line.png")));
	connect(action_add_curve_, &QAction::triggered,
		this, &BasePlotView::on_action_add_curve_triggered);

	action_save_->setText(tr("Save"));
	action_save_->setIcon(
		QIcon::fromTheme("document-save",
		QIcon(":/icons/document-save.png")));
	connect(action_save_, &QAction::triggered,
		this, &BasePlotView::on_action_save_triggered);

	action_config_plot_->setText(tr("Configure Plot"));
	action_config_plot_->setIcon(
		QIcon::fromTheme("configure",
		QIcon(":/icons/configure.png")));
	connect(action_config_plot_, &QAction::triggered,
		this, &BasePlotView::on_action_config_plot_triggered);

	toolbar_ = new QToolBar("Plot Toolbar");
	toolbar_->addWidget(add_marker_button_);
	toolbar_->addAction(action_add_diff_marker_);
	toolbar_->addSeparator();
	toolbar_->addAction(action_zoom_best_fit_);
	toolbar_->addSeparator();
	toolbar_->addAction(action_add_curve_);
	toolbar_->addSeparator();
	toolbar_->addAction(action_save_);
	toolbar_->addSeparator();
	toolbar_->addAction(action_config_plot_);
	this->addToolBar(Qt::TopToolBarArea, toolbar_);
}

void BasePlotView::update_add_marker_menu()
{
	// First remove all existing actions
	const auto actions = add_marker_menu_->actions();
	for (QAction *action : actions) {
		disconnect(action, &QAction::triggered,
			this, &BasePlotView::on_action_add_marker_triggered);
		add_marker_menu_->removeAction(action);
		delete action;
	}

	// One "add marker" action for each curve
	for (const auto &[_, curve] : plot_->curve_map()) {
		QAction *action = new QAction(this);
		action->setText(curve->name());
		action->setData(QVariant::fromValue(curve));
		connect(action, &QAction::triggered,
			this, &BasePlotView::on_action_add_marker_triggered);
		add_marker_menu_->addAction(action);

		// When the name of a curve is changed, we also need to rebuild
		// the marker menu.
		// Connecting the signal here is not nice but easy.
		connect(curve, &widgets::plot::Curve::name_changed,
			this, &BasePlotView::update_add_marker_menu,
			Qt::UniqueConnection);
	}
}

void BasePlotView::connect_signals()
{
	connect(plot_, &ui::widgets::plot::Plot::curve_added,
		this, &BasePlotView::update_add_marker_menu);
	connect(plot_, &ui::widgets::plot::Plot::curve_removed,
		this, &BasePlotView::update_add_marker_menu);
}


bool BasePlotView::set_curve_name(const string &curve_id, const QString &name)
{
	if (plot_->curve_map().count(curve_id) == 0)
		return false;

	plot_->curve_map()[curve_id]->set_name(name);
	return true;
}


bool BasePlotView::set_curve_color(const string &curve_id, const QColor &color)
{
	if (plot_->curve_map().count(curve_id) == 0)
		return false;

	plot_->curve_map()[curve_id]->set_color(color);
	return true;
}

void BasePlotView::save_settings(QSettings &settings,
	shared_ptr<sv::devices::BaseDevice> origin_device) const
{
	BaseView::save_settings(settings, origin_device);

	settings.setValue("markers_label_alignment",
		plot_->markers_label_alignment());
}

void BasePlotView::restore_settings(QSettings &settings,
	shared_ptr<sv::devices::BaseDevice> origin_device)
{
	BaseView::restore_settings(settings, origin_device);

	if (settings.contains("markers_label_alignment")) {
		plot_->set_markers_label_alignment(
			settings.value("markers_label_alignment").toInt());
	}
}

void BasePlotView::on_action_add_marker_triggered()
{
	QAction *action = qobject_cast<QAction *>(sender());
	if (action)
		plot_->add_marker(action->data().value<widgets::plot::Curve *>());

	if (plot_->marker_curve_map().size() >= 2)
		action_add_diff_marker_->setDisabled(false);
	else
		action_add_diff_marker_->setDisabled(true);
}

void BasePlotView::on_action_add_diff_marker_triggered()
{
	dialogs::PlotDiffMarkerDialog dlg(plot_, this);
	dlg.exec();
}

void BasePlotView::on_action_zoom_best_fit_triggered()
{
	plot_->set_all_axis_locked(false);
}

void BasePlotView::on_action_save_triggered()
{
	QString filter("SVG Image (*.svg);;PDF File (*.pdf)");
	const auto supported_formats = QImageWriter::supportedImageFormats();
	for (const auto &supported : supported_formats) {
		filter += ";;" + supported.toUpper() + " Image (*." + supported + ")";
	}
	QString *selected_filter = new QString("SVG Image (*.svg)");
	QString file_name = QFileDialog::getSaveFileName(this,
		tr("Save Plot"), QDir::homePath(), filter, selected_filter);
	delete selected_filter;
	if (file_name.length() <= 0)
		return;

	// TODO
	QSizeF size(300, 300);
	int resolution = 90;
	QwtPlotRenderer renderer;
	renderer.renderDocument(plot_, file_name, size, resolution);
}

void BasePlotView::on_action_config_plot_triggered()
{
	dialogs::PlotConfigDialog dlg(plot_, plot_type_, this);
	dlg.exec();
}

} // namespace views
} // namespace ui
} // namespace sv
