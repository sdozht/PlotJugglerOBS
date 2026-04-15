/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "yaxis_definitions.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QXmlStreamReader>
#include <algorithm>
#include <cmath>

#ifdef PJ_HAS_LOCAL_QZIPREADER
#include <QtGui/private/qzipreader_p.h>
#endif

namespace
{
struct ParsedCell
{
  int column = -1;
  QString value;
};

int columnFromCellRef(const QString& cell_ref)
{
  int result = 0;
  for (const QChar ch : cell_ref)
  {
    if (!ch.isLetter())
    {
      break;
    }
    result = (result * 26) + (ch.toUpper().unicode() - QChar('A').unicode() + 1);
  }
  return result - 1;
}

QString readInlineString(QXmlStreamReader& xml)
{
  QString text;
  while (xml.readNextStartElement())
  {
    if (xml.name() == "t")
    {
      text += xml.readElementText();
    }
    else
    {
      xml.skipCurrentElement();
    }
  }
  return text;
}

QStringList parseSharedStrings(const QByteArray& xml_data)
{
  QStringList output;
  if (xml_data.isEmpty())
  {
    return output;
  }

  QXmlStreamReader xml(xml_data);
  while (!xml.atEnd())
  {
    xml.readNext();
    if (!xml.isStartElement() || xml.name() != "si")
    {
      continue;
    }

    QString text;
    while (xml.readNextStartElement())
    {
      if (xml.name() == "t")
      {
        text += xml.readElementText();
      }
      else if (xml.name() == "r")
      {
        while (xml.readNextStartElement())
        {
          if (xml.name() == "t")
          {
            text += xml.readElementText();
          }
          else
          {
            xml.skipCurrentElement();
          }
        }
      }
      else
      {
        xml.skipCurrentElement();
      }
    }
    output.push_back(text);
  }

  return output;
}

ParsedCell parseCell(QXmlStreamReader& xml, const QStringList& shared_strings)
{
  ParsedCell cell;
  const auto attributes = xml.attributes();
  cell.column = columnFromCellRef(attributes.value("r").toString());
  const QString cell_type = attributes.value("t").toString();

  while (xml.readNextStartElement())
  {
    if (xml.name() == "v")
    {
      const QString raw = xml.readElementText();
      if (cell_type == "s")
      {
        bool ok = false;
        const int index = raw.toInt(&ok);
        if (ok && index >= 0 && index < shared_strings.size())
        {
          cell.value = shared_strings[index];
        }
      }
      else
      {
        cell.value = raw;
      }
    }
    else if (xml.name() == "is")
    {
      cell.value = readInlineString(xml);
    }
    else
    {
      xml.skipCurrentElement();
    }
  }

  return cell;
}

QString firstWorksheetPath(const QByteArray& workbook_xml, const QByteArray& rels_xml)
{
  QString relation_id;

  QXmlStreamReader workbook_reader(workbook_xml);
  while (!workbook_reader.atEnd())
  {
    workbook_reader.readNext();
    if (!workbook_reader.isStartElement() || workbook_reader.name() != "sheet")
    {
      continue;
    }

    for (const auto& attr : workbook_reader.attributes())
    {
      if (attr.qualifiedName() == "r:id" || attr.name() == "id")
      {
        relation_id = attr.value().toString();
        break;
      }
    }
    if (!relation_id.isEmpty())
    {
      break;
    }
  }

  if (relation_id.isEmpty())
  {
    return "xl/worksheets/sheet1.xml";
  }

  QXmlStreamReader rels_reader(rels_xml);
  while (!rels_reader.atEnd())
  {
    rels_reader.readNext();
    if (!rels_reader.isStartElement() || rels_reader.name() != "Relationship")
    {
      continue;
    }

    const auto attributes = rels_reader.attributes();
    if (attributes.value("Id").toString() == relation_id)
    {
      QString target = attributes.value("Target").toString();
      if (target.startsWith('/'))
      {
        target.remove(0, 1);
      }
      if (!target.startsWith("xl/"))
      {
        target.prepend("xl/");
      }
      return target;
    }
  }

  return "xl/worksheets/sheet1.xml";
}
}  // namespace

YAxisDefinitions& YAxisDefinitions::instance()
{
  static YAxisDefinitions manager;
  return manager;
}

YAxisDefinitions::ReloadResult YAxisDefinitions::reloadFromDefaultLocation(QString* error_message)
{
  _definitions.clear();
  _source_path.clear();

  const QString filename = findDefinitionFile();
  if (filename.isEmpty())
  {
    return ReloadResult::NotFound;
  }

  return loadWorkbook(filename, error_message);
}

bool YAxisDefinitions::hasDefinition(const QString& series_name) const
{
  return definitionForSeries(series_name) != nullptr;
}

QString YAxisDefinitions::labelForValue(const QString& series_name, double value) const
{
  if (const auto* definition = definitionForSeries(series_name))
  {
    for (const auto& entry : *definition)
    {
      if (sameNumericValue(entry.value, value))
      {
        return entry.label;
      }
    }
  }
  return {};
}

QVector<double> YAxisDefinitions::tickValues(const QString& series_name) const
{
  QVector<double> ticks;
  if (const auto* definition = definitionForSeries(series_name))
  {
    ticks.reserve(definition->size());
    for (const auto& entry : *definition)
    {
      ticks.push_back(entry.value);
    }
  }
  return ticks;
}

QString YAxisDefinitions::sourceFilePath() const
{
  return _source_path;
}

QString YAxisDefinitions::findDefinitionFile() const
{
  const QString file_name = "yaxisdef.xlsx";
  const QString current_file = QDir::current().absoluteFilePath(file_name);
  if (QFileInfo::exists(current_file))
  {
    return current_file;
  }

  const QString app_file =
      QDir(QCoreApplication::applicationDirPath()).absoluteFilePath(file_name);
  if (QFileInfo::exists(app_file))
  {
    return app_file;
  }

  return {};
}

YAxisDefinitions::ReloadResult YAxisDefinitions::loadWorkbook(const QString& filename,
                                                              QString* error_message)
{
#ifndef PJ_HAS_LOCAL_QZIPREADER
  Q_UNUSED(filename);
  if (error_message)
  {
    *error_message = QObject::tr("QZipReader is not available in this build.");
  }
  return ReloadResult::Error;
#else
  QZipReader zip(filename);
  if (!zip.exists() || !zip.isReadable())
  {
    if (error_message)
    {
      *error_message = QObject::tr("Failed to open yaxisdef.xlsx.");
    }
    return ReloadResult::Error;
  }

  const QStringList shared_strings = parseSharedStrings(zip.fileData("xl/sharedStrings.xml"));
  const QByteArray workbook_xml = zip.fileData("xl/workbook.xml");
  const QByteArray workbook_rels = zip.fileData("xl/_rels/workbook.xml.rels");
  const QString worksheet_path = firstWorksheetPath(workbook_xml, workbook_rels);
  const QByteArray sheet_xml = zip.fileData(worksheet_path);

  if (sheet_xml.isEmpty())
  {
    if (error_message)
    {
      *error_message = QObject::tr("The first worksheet in yaxisdef.xlsx could not be read.");
    }
    return ReloadResult::Error;
  }

  QHash<QString, QVector<EnumEntry>> parsed_definitions;
  QXmlStreamReader xml(sheet_xml);

  while (!xml.atEnd())
  {
    xml.readNext();
    if (!xml.isStartElement() || xml.name() != "row")
    {
      continue;
    }

    QHash<int, QString> row_cells;
    while (xml.readNextStartElement())
    {
      if (xml.name() == "c")
      {
        const auto cell = parseCell(xml, shared_strings);
        if (cell.column >= 0)
        {
          row_cells.insert(cell.column, cell.value.trimmed());
        }
      }
      else
      {
        xml.skipCurrentElement();
      }
    }

    const QString variable_name = row_cells.value(0).trimmed();
    const QString value_text = row_cells.value(1).trimmed();
    const QString label_text = row_cells.value(2).trimmed();

    if (variable_name.isEmpty() || value_text.isEmpty() || label_text.isEmpty())
    {
      continue;
    }

    bool ok = false;
    const double numeric_value = QLocale::c().toDouble(value_text, &ok);
    if (!ok)
    {
      continue;
    }

    const QString key = normalizeKey(variable_name);
    auto& entries = parsed_definitions[key];
    auto existing = std::find_if(entries.begin(), entries.end(), [numeric_value](const EnumEntry& entry) {
      return sameNumericValue(entry.value, numeric_value);
    });

    if (existing != entries.end())
    {
      existing->label = label_text;
    }
    else
    {
      entries.push_back({ numeric_value, label_text });
    }
  }

  if (xml.hasError())
  {
    if (error_message)
    {
      *error_message = QObject::tr("Failed to parse worksheet data in yaxisdef.xlsx.");
    }
    return ReloadResult::Error;
  }

  if (parsed_definitions.isEmpty())
  {
    if (error_message)
    {
      *error_message = QObject::tr("No valid variable definitions were found in yaxisdef.xlsx.");
    }
    return ReloadResult::Error;
  }

  for (auto it = parsed_definitions.begin(); it != parsed_definitions.end(); ++it)
  {
    std::sort(it.value().begin(), it.value().end(),
              [](const EnumEntry& lhs, const EnumEntry& rhs) { return lhs.value < rhs.value; });
  }

  _definitions = std::move(parsed_definitions);
  _source_path = filename;
  return ReloadResult::Loaded;
#endif
}

QString YAxisDefinitions::normalizeKey(const QString& key)
{
  return key.trimmed();
}

QString YAxisDefinitions::leafSeriesName(const QString& series_name)
{
  const int slash_index = series_name.lastIndexOf('/');
  return (slash_index >= 0) ? series_name.mid(slash_index + 1) : series_name;
}

std::optional<QString> YAxisDefinitions::matchKey(const QString& series_name) const
{
  const QString full_key = normalizeKey(series_name);
  if (_definitions.contains(full_key))
  {
    return full_key;
  }

  const QString leaf_key = normalizeKey(leafSeriesName(series_name));
  if (_definitions.contains(leaf_key))
  {
    return leaf_key;
  }

  return std::nullopt;
}

const QVector<YAxisDefinitions::EnumEntry>* YAxisDefinitions::definitionForSeries(
    const QString& series_name) const
{
  const auto match = matchKey(series_name);
  if (!match)
  {
    return nullptr;
  }

  const auto it = _definitions.find(match.value());
  return (it == _definitions.end()) ? nullptr : &it.value();
}

bool YAxisDefinitions::sameNumericValue(double lhs, double rhs)
{
  const double scale = std::max({ 1.0, std::abs(lhs), std::abs(rhs) });
  return std::abs(lhs - rhs) <= (1e-6 * scale);
}
