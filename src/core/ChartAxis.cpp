#include "core/ChartAxis.h"

#include <QDateTime>
#include <QTime>

#include <algorithm>

namespace laurel::chartaxis {

DateAxis buildDateAxis(const QVector<QDate> &examDates)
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

    axis.labels.reserve(dates.size());
    for (const QDate &date : dates) {
        DateLabel label;
        const double ms = static_cast<double>(QDateTime(date, QTime(12, 0)).toMSecsSinceEpoch());
        label.pos = spanMs > 0.0 ? (ms - startMs) / spanMs : 0.5;
        label.text = date.toString(QStringLiteral("MM-dd"));
        axis.labels.append(label);
    }
    return axis;
}

} // namespace laurel::chartaxis
