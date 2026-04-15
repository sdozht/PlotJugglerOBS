/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "plotzoomer.h"
#include <QMouseEvent>
#include <QApplication>
#include <QSettings>
#include <QPen>
#include <limits>

#include "qwt_plot_zoomer.h"
#include "qwt_scale_map.h"
#include "qwt_plot.h"
#include "PlotJuggler/svg_util.h"

PlotZoomer::PlotZoomer(QWidget* canvas)
  : QwtPlotZoomer(canvas, false)
  , _mouse_pressed(false)
  , _zoom_enabled(false)
  , _keep_aspect_ratio(false)
{
  this->setTrackerMode(AlwaysOff);
}

void PlotZoomer::setAxisLocked(int axis, bool locked)
{
  if (axis == QwtPlot::xBottom)
  {
    _lock_x_axis = locked;
  }
  else if (axis == QwtPlot::yLeft)
  {
    _lock_y_axis = locked;
  }
}

void PlotZoomer::widgetMousePressEvent(QMouseEvent* me)
{
  _mouse_pressed = false;
  auto patterns = this->mousePattern();
  for (QwtEventPattern::MousePattern& pattern : patterns)
  {
    if (this->mouseMatch(pattern, me))
    {
      _mouse_pressed = true;
      // this->setTrackerMode(AlwaysOn);
      _initial_pos = me->pos();
    }
    break;
  }
  QwtPlotPicker::widgetMousePressEvent(me);
}

void PlotZoomer::widgetMouseMoveEvent(QMouseEvent* me)
{
  if (_mouse_pressed)
  {
    auto patterns = this->mousePattern();
    for (QwtEventPattern::MousePattern& pattern : patterns)
    {
      QRect rect(me->pos(), _initial_pos);
      QRectF zoomRect = invTransform(rect.normalized());

      if (zoomRect.width() > minZoomSize().width() && zoomRect.height() > minZoomSize().height())
      {
        if (!_zoom_enabled)
        {
          QSettings settings;
          QString theme = settings.value("Preferences::theme", "light").toString();
          const QPixmap& pixmap = LoadSvg(":/resources/svg/zoom_in.svg", theme);
          QCursor zoom_cursor(pixmap.scaled(24, 24));

          _zoom_enabled = true;
          this->setRubberBand(RectRubberBand);
          this->setTrackerMode(AlwaysOff);
          QPen pen(parentWidget()->palette().foreground().color(), 1, Qt::DashLine);
          this->setRubberBandPen(pen);
          QApplication::setOverrideCursor(zoom_cursor);
        }
      }
      else if (_zoom_enabled)
      {
        _zoom_enabled = false;
        this->setRubberBand(NoRubberBand);
        QApplication::restoreOverrideCursor();
      }
      break;
    }
  }
  QwtPlotPicker::widgetMouseMoveEvent(me);
}

void PlotZoomer::widgetMouseReleaseEvent(QMouseEvent* me)
{
  _mouse_pressed = false;
  if (_zoom_enabled)
  {
    QApplication::restoreOverrideCursor();
    _zoom_enabled = false;
  }
  QwtPlotPicker::widgetMouseReleaseEvent(me);
  this->setTrackerMode(AlwaysOff);
}

bool PlotZoomer::accept(QPolygon& pa) const
{
  QApplication::restoreOverrideCursor();

  if (pa.count() < 2)
  {
    return false;
  }

  QRect rect = QRect(pa[0], pa[int(pa.count()) - 1]);
  QRectF zoomRect = invTransform(rect.normalized());

  if (zoomRect.width() < minZoomSize().width() && zoomRect.height() < minZoomSize().height())
  {
    return false;
  }
  return QwtPlotZoomer::accept(pa);
}

void PlotZoomer::zoom(const QRectF& zoomRect)
{
  QRectF rect = zoomRect;
  auto* current_plot = plot();
  if (current_plot)
  {
    if (_lock_x_axis)
    {
      const auto map = current_plot->canvasMap(QwtPlot::xBottom);
      rect.setLeft(map.s1());
      rect.setRight(map.s2());
    }
    if (_lock_y_axis)
    {
      const auto map = current_plot->canvasMap(QwtPlot::yLeft);
      rect.setBottom(map.s1());
      rect.setTop(map.s2());
    }
  }

  if (_keep_aspect_ratio)
  {
    const QRectF cr = canvas()->contentsRect();
    const double canvas_ratio = std::abs(cr.width() / cr.height());
    const double width = std::abs(rect.width());
    const double height = std::abs(rect.height());
    if (canvas_ratio > std::numeric_limits<double>::epsilon() &&
        width > std::numeric_limits<double>::epsilon() &&
        height > std::numeric_limits<double>::epsilon())
    {
      double adjusted_width = width;
      double adjusted_height = height;
      if (_lock_x_axis && !_lock_y_axis)
      {
        adjusted_height = adjusted_width / canvas_ratio;
      }
      else if (_lock_y_axis && !_lock_x_axis)
      {
        adjusted_width = adjusted_height * canvas_ratio;
      }
      else
      {
        const double zoom_ratio = adjusted_width / adjusted_height;
        if (zoom_ratio < canvas_ratio)
        {
          adjusted_width = adjusted_height * canvas_ratio;
        }
        else
        {
          adjusted_height = adjusted_width / canvas_ratio;
        }
      }

      const double center_x = 0.5 * (rect.left() + rect.right());
      const double center_y = 0.5 * (rect.bottom() + rect.top());
      rect.setLeft(center_x - (adjusted_width * 0.5));
      rect.setRight(center_x + (adjusted_width * 0.5));
      rect.setBottom(center_y - (adjusted_height * 0.5));
      rect.setTop(center_y + (adjusted_height * 0.5));
    }
  }
  QwtPlotZoomer::zoom(rect);
}

QSizeF PlotZoomer::minZoomSize() const
{
  return QSizeF(scaleRect().width() * 0.02, scaleRect().height() * 0.02);
}
