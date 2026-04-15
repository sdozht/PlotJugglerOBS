/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "categorical_state_item.h"

#include <QFontMetrics>
#include <QPainter>
#include <QtMath>
#include <algorithm>
#include "PlotJuggler/plotdatabase.h"
#include "qwt_painter.h"
#include "qwt_scale_map.h"
#include "yaxis_definitions.h"

namespace
{
constexpr int kBarPaddingY = 2;
constexpr int kBarPaddingX = 4;
constexpr int kBarSpacing = 3;

CategoricalStateItem::DisplaySettings& settingsStorage()
{
  static CategoricalStateItem::DisplaySettings settings;
  return settings;
}
}

CategoricalStateItem::CategoricalStateItem(const PJ::PlotData& data, QString series_name)
  : _data(data), _series_name(std::move(series_name))
{
  setRenderHint(QwtPlotItem::RenderAntialiased, true);
  setZ(50.0);
}

void CategoricalStateItem::setDisplaySettings(const DisplaySettings& settings)
{
  settingsStorage() = settings;
}

CategoricalStateItem::DisplaySettings CategoricalStateItem::displaySettings()
{
  return settingsStorage();
}

QRectF CategoricalStateItem::boundingRect() const
{
  QRectF br = QwtPlotItem::boundingRect();
  auto range_x = _data.rangeX();
  if (range_x)
  {
    br.setLeft(range_x->min);
    br.setRight(range_x->max);
  }
  return br;
}

void CategoricalStateItem::draw(QPainter* painter, const QwtScaleMap& xMap, const QwtScaleMap&,
                                const QRectF& canvasRect) const
{
  if (_data.size() == 0)
  {
    return;
  }

  const double time_offset = _time_offset ? *_time_offset : 0.0;
  const double visible_left = xMap.invTransform(canvasRect.left());
  const double visible_right = xMap.invTransform(canvasRect.right());

  const auto settings = displaySettings();
  QFont font = painter->font();
  if (settings.font_size > 0)
  {
    font.setPointSize(settings.font_size);
  }
  const QFontMetrics metrics(font);
  const int bar_height = std::max(settings.bar_height, metrics.height() + (kBarPaddingY * 2));
  const qreal top =
      (settings.position == BarPosition::TOP)
          ? (canvasRect.top() + (_stack_index * (bar_height + kBarSpacing)))
          : (canvasRect.bottom() - ((_stack_index + 1) * bar_height) -
             (_stack_index * kBarSpacing));

  if (top >= canvasRect.bottom() || (top + bar_height) <= canvasRect.top())
  {
    return;
  }

  painter->save();
  painter->setClipRect(canvasRect);
  painter->setFont(font);

  int index = 0;
  while (index < static_cast<int>(_data.size()))
  {
    const auto& point = _data[index];
    const QString label =
        YAxisDefinitions::instance().labelForValue(_series_name, point.y).trimmed();
    if (label.isEmpty())
    {
      index++;
      continue;
    }

    int next_index = index + 1;
    while (next_index < static_cast<int>(_data.size()))
    {
      const QString next_label =
          YAxisDefinitions::instance().labelForValue(_series_name, _data[next_index].y).trimmed();
      if (next_label != label)
      {
        break;
      }
      next_index++;
    }

    const double segment_start = point.x - time_offset;
    const double segment_end =
        (next_index < static_cast<int>(_data.size())) ? (_data[next_index].x - time_offset)
                                                      : visible_right;

    if (segment_end > visible_left && segment_start < visible_right)
    {
      const qreal x1 = xMap.transform(std::max(segment_start, visible_left));
      const qreal x2 = xMap.transform(std::min(segment_end, visible_right));
      QRectF rect(x1, top, x2 - x1, bar_height);
      rect = rect.normalized();

      if (rect.width() > 1.0)
      {
        const QColor fill = colorForLabel(label);
        painter->setPen(Qt::NoPen);
        QwtPainter::fillRect(painter, rect, fill);

        painter->setPen(QPen(fill.darker(135), 1.0));
        painter->drawRect(rect.adjusted(0.5, 0.5, -0.5, -0.5));

        QRectF text_rect = rect.adjusted(kBarPaddingX, kBarPaddingY, -kBarPaddingX, -kBarPaddingY);
        if (text_rect.width() > metrics.horizontalAdvance(label) * 0.35)
        {
          painter->setPen(textColorForFill(fill));
          painter->drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, label);
        }
      }
    }

    index = next_index;
  }

  painter->restore();
}

QColor CategoricalStateItem::colorForLabel(const QString& label) const
{
  QVariant color_attr = _data.attribute(PJ::COLOR_HINT);
  QColor base = color_attr.isValid() ? color_attr.value<QColor>() : QColor("#1f77b4");
  int base_hue = base.hslHue();
  if (base_hue < 0)
  {
    base_hue = 210;
  }

  const uint hash = qHash(label);
  const int hue = (base_hue + static_cast<int>(hash % 179)) % 360;
  const int saturation = 135 + static_cast<int>((hash >> 8) % 70);
  const int lightness = 105 + static_cast<int>((hash >> 16) % 60);
  QColor color = QColor::fromHsl(hue, std::clamp(saturation, 90, 220),
                                 std::clamp(lightness, 80, 180), 215);
  return color;
}

QColor CategoricalStateItem::textColorForFill(const QColor& fill)
{
  return (qGray(fill.rgb()) < 140) ? QColor(Qt::white) : QColor(Qt::black);
}
