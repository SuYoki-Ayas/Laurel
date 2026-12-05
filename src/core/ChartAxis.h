#pragma once

#include <QDate>
#include <QString>
#include <QVector>

namespace laurel::chartaxis {

/// One x-axis tick of the trend chart: where it sits along the axis (0–1) and
/// the text drawn underneath.
struct DateLabel
{
    double pos = 0.0;
    QString text;
};

/// Labels plus the axis range they were computed for.
struct DateAxis
{
    QDate first;    ///< Earliest exam date; the axis starts here at 00:00.
    QDate last;     ///< Latest exam date; the axis ends at `last + 1 day` 00:00.
    QVector<DateLabel> labels;
};

/// Builds exactly one label per distinct exam date so the chart never shows the
/// repeated dates that the automatic DateTimeAxis ticks produce. Days carrying
/// several exams keep a single centred label.
DateAxis buildDateAxis(const QVector<QDate> &examDates);

} // namespace laurel::chartaxis
