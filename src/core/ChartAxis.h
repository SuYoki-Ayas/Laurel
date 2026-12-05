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

/// True when the dates contain the same month/day in two different years, i.e.
/// "MM-dd" alone would print the same text for different exams.
bool needsYearInLabels(const QVector<QDate> &examDates);

/// Builds exactly one label per distinct exam date so the chart never shows the
/// repeated dates that the automatic DateTimeAxis ticks produce. Days carrying
/// several exams keep a single centred label.
///
/// Labels use "MM-dd"; when `needsYearInLabels()` reports a month/day repeat
/// they switch to "yy-MM-dd" so cross-year exams stay distinguishable.
///
/// @param minGap minimal distance between two kept labels, in axis units (0–1).
///               Labels closer together than this are thinned out so dense exam
///               dates do not overlap; the first and last dates are always
///               kept. Pass 0 to keep every label.
DateAxis buildDateAxis(const QVector<QDate> &examDates, double minGap = 0.0);

} // namespace laurel::chartaxis
