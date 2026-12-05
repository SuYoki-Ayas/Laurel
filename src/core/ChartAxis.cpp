#include "core/ChartAxis.h"

#include <QDateTime>
#include <QSet>
#include <QTime>

#include <algorithm>

namespace laurel::chartaxis {

bool needsYearInLabels(const QVector<QDate> &examDates)
{
    QSet<QString> seenMonthDays;
    for (const QDate &date : examDates) {
        if (!date.isValid())
            continue;
        const QString monthDay = date.toString(QStringLiteral("MM-dd"));
        if (seenMonthDays.contains(monthDay))
            return true;
        seenMonthDays.insert(monthDay);
    }
    return false;
}

DateAxis buildDateAxis(const QVector<QDate> &examDates, double minGap)
{
    DateAxis axis;

    QVector<QDate> dates;
    dates.reserve(examDates.size());
    for (const QDate &date : examDates) {
        if (date.isValid())
            dates.append(date);
    }
    if (dates.isEmpty())
        return axis;

    std::sort(dates.begin(), dates.end());
    dates.erase(std::unique(dates.begin(), dates.end()), dates.end());

    axis.first = dates.first();
    axis.last = dates.last();

    // Points sit at noon; the axis spans whole days so the first and last
    // points keep some breathing room instead of hugging the plot edge.
    const double startMs =
        static_cast<double>(QDateTime(axis.first, QTime(0, 0)).toMSecsSinceEpoch());
    const double spanMs =
        static_cast<double>(QDateTime(axis.last.addDays(1), QTime(0, 0)).toMSecsSinceEpoch())
        - startMs;

    QVector<DateLabel> all;
    all.reserve(dates.size());
    const QString format = needsYearInLabels(dates) ? QStringLiteral("yy-MM-dd")
                                                    : QStringLiteral("MM-dd");
    for (const QDate &date : dates) {
        DateLabel label;
        const double ms = static_cast<double>(QDateTime(date, QTime(12, 0)).toMSecsSinceEpoch());
        label.pos = spanMs > 0.0 ? (ms - startMs) / spanMs : 0.5;
        label.text = date.toString(format);
        all.append(label);
    }

    if (minGap <= 0.0 || all.size() < 3) {
        axis.labels = all;
        return axis;
    }

    // Thin the middle so neighbouring labels do not overlap, but always keep
    // the first and last dates: they are the axis bounds the reader cares about.
    axis.labels.reserve(all.size());
    axis.labels.append(all.first());
    const double lastPos = all.last().pos;
    for (int i = 1; i < all.size() - 1; ++i) {
        if (all.at(i).pos - axis.labels.last().pos >= minGap
            && lastPos - all.at(i).pos >= minGap) {
            axis.labels.append(all.at(i));
        }
    }
    axis.labels.append(all.last());
    return axis;
}

} // namespace laurel::chartaxis
