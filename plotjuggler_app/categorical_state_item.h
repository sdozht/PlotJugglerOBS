/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef CATEGORICAL_STATE_ITEM_H
#define CATEGORICAL_STATE_ITEM_H

#include <QColor>
#include "qwt_plot_item.h"
#include "PlotJuggler/plotdata.h"

class CategoricalStateItem : public QwtPlotItem
{
public:
  enum class BarPosition
  {
    TOP,
    BOTTOM
  };

  struct DisplaySettings
  {
    BarPosition position = BarPosition::TOP;
    int bar_height = 22;
    int font_size = 9;
  };

  CategoricalStateItem(const PJ::PlotData& data, QString series_name);
  ~CategoricalStateItem() override = default;

  static void setDisplaySettings(const DisplaySettings& settings);
  static DisplaySettings displaySettings();

  void setTimeOffset(double* time_offset)
  {
    _time_offset = time_offset;
  }

  void setStackIndex(int stack_index)
  {
    _stack_index = stack_index;
  }

  QRectF boundingRect() const override;
  void draw(QPainter* painter, const QwtScaleMap& xMap, const QwtScaleMap& yMap,
            const QRectF& canvasRect) const override;

private:
  QColor colorForLabel(const QString& label) const;
  static QColor textColorForFill(const QColor& fill);

  const PJ::PlotData& _data;
  QString _series_name;
  double* _time_offset = nullptr;
  int _stack_index = 0;
};

#endif  // CATEGORICAL_STATE_ITEM_H
