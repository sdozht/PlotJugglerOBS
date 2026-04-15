/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef YAXIS_DEFINITIONS_H
#define YAXIS_DEFINITIONS_H

#include <QHash>
#include <QString>
#include <QVector>
#include <optional>

class YAxisDefinitions
{
public:
  enum class ReloadResult
  {
    Loaded,
    NotFound,
    Error
  };

  static YAxisDefinitions& instance();

  ReloadResult reloadFromDefaultLocation(QString* error_message = nullptr);

  bool hasDefinition(const QString& series_name) const;
  QString labelForValue(const QString& series_name, double value) const;
  QVector<double> tickValues(const QString& series_name) const;
  QString sourceFilePath() const;

private:
  struct EnumEntry
  {
    double value = 0.0;
    QString label;
  };

  YAxisDefinitions() = default;

  QString findDefinitionFile() const;
  ReloadResult loadWorkbook(const QString& filename, QString* error_message);
  static QString normalizeKey(const QString& key);
  static QString leafSeriesName(const QString& series_name);
  std::optional<QString> matchKey(const QString& series_name) const;
  const QVector<EnumEntry>* definitionForSeries(const QString& series_name) const;
  static bool sameNumericValue(double lhs, double rhs);

  QString _source_path;
  QHash<QString, QVector<EnumEntry>> _definitions;
};

#endif  // YAXIS_DEFINITIONS_H
