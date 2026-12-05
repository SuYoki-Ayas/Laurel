#include <QtTest>

#include "core/ChartAxis.h"

using namespace laurel;

class ChartAxisTest : public QObject
{
    Q_OBJECT

private slots:
    void buildsOneLabelPerDate();
    void mergesExamsOnTheSameDay();
    void ignoresOrderAndInvalidDates();
    void centresSingleDate();
    void handlesNoDates();
    void thinsLabelsCloserThanMinGap();
    void keepsBothEndsWhenSpaceIsTight();
    void addsYearWhenMonthDayRepeats();
    void keepsShortFormatWhenMonthDaysAreUnique();
};

void ChartAxisTest::buildsOneLabelPerDate()
{
    const chartaxis::DateAxis axis = chartaxis::buildDateAxis(
        {QDate(2026, 11, 9), QDate(2026, 11, 11), QDate(2026, 11, 10)});

    QCOMPARE(axis.first, QDate(2026, 11, 9));
    QCOMPARE(axis.last, QDate(2026, 11, 11));
    QCOMPARE(axis.labels.size(), 3);
    QCOMPARE(axis.labels.at(0).text, QStringLiteral("11-09"));
    QCOMPARE(axis.labels.at(1).text, QStringLiteral("11-10"));
    QCOMPARE(axis.labels.at(2).text, QStringLiteral("11-11"));

    // Axis spans 11-09 00:00 .. 11-12 00:00 (three days), points sit at noon.
    QVERIFY(qAbs(axis.labels.at(0).pos - 1.0 / 6.0) < 1e-9);
    QVERIFY(qAbs(axis.labels.at(1).pos - 0.5) < 1e-9);
    QVERIFY(qAbs(axis.labels.at(2).pos - 5.0 / 6.0) < 1e-9);
}

void ChartAxisTest::mergesExamsOnTheSameDay()
{
    const chartaxis::DateAxis axis = chartaxis::buildDateAxis(
        {QDate(2026, 3, 1), QDate(2026, 3, 1), QDate(2026, 3, 4)});

    QCOMPARE(axis.labels.size(), 2);
    QCOMPARE(axis.labels.at(0).text, QStringLiteral("03-01"));
    QCOMPARE(axis.labels.at(1).text, QStringLiteral("03-04"));
}

void ChartAxisTest::ignoresOrderAndInvalidDates()
{
    const chartaxis::DateAxis axis = chartaxis::buildDateAxis(
        {QDate(2026, 5, 20), QDate(), QDate(2026, 2, 1)});

    QCOMPARE(axis.first, QDate(2026, 2, 1));
    QCOMPARE(axis.last, QDate(2026, 5, 20));
    QCOMPARE(axis.labels.size(), 2);
    QCOMPARE(axis.labels.at(0).text, QStringLiteral("02-01"));
    QCOMPARE(axis.labels.at(1).text, QStringLiteral("05-20"));
    QVERIFY(axis.labels.at(0).pos < axis.labels.at(1).pos);
    QVERIFY(axis.labels.at(1).pos < 1.0);
}

void ChartAxisTest::centresSingleDate()
{
    const chartaxis::DateAxis axis = chartaxis::buildDateAxis({QDate(2026, 9, 4)});

    QCOMPARE(axis.first, QDate(2026, 9, 4));
    QCOMPARE(axis.last, QDate(2026, 9, 4));
    QCOMPARE(axis.labels.size(), 1);
    QVERIFY(qAbs(axis.labels.at(0).pos - 0.5) < 1e-9);
}

void ChartAxisTest::handlesNoDates()
{
    const chartaxis::DateAxis axis = chartaxis::buildDateAxis({});

    QVERIFY(axis.labels.isEmpty());
    QVERIFY(!axis.first.isValid());
    QVERIFY(!axis.last.isValid());
}

void ChartAxisTest::thinsLabelsCloserThanMinGap()
{
    const chartaxis::DateAxis axis = chartaxis::buildDateAxis(
        {QDate(2026, 1, 1), QDate(2026, 1, 2), QDate(2026, 1, 3), QDate(2026, 1, 4),
         QDate(2026, 1, 5)},
        0.35);

    // Positions are 0.1 / 0.3 / 0.5 / 0.7 / 0.9: 01-02 and 01-04 are too close
    // to their neighbours, so only 01-01, 01-03 and 01-05 survive.
    QCOMPARE(axis.labels.size(), 3);
    QCOMPARE(axis.labels.at(0).text, QStringLiteral("01-01"));
    QCOMPARE(axis.labels.at(1).text, QStringLiteral("01-03"));
    QCOMPARE(axis.labels.at(2).text, QStringLiteral("01-05"));

    for (int i = 1; i < axis.labels.size(); ++i)
        QVERIFY(axis.labels.at(i).pos - axis.labels.at(i - 1).pos >= 0.35);
}

void ChartAxisTest::keepsBothEndsWhenSpaceIsTight()
{
    // Two dates six days apart land 0.1 and 0.9; the requested gap cannot be
    // met at all, but the axis bounds must still be labelled.
    const chartaxis::DateAxis axis = chartaxis::buildDateAxis(
        {QDate(2026, 2, 1), QDate(2026, 2, 6)}, 2.0);

    QCOMPARE(axis.labels.size(), 2);
    QCOMPARE(axis.labels.at(0).text, QStringLiteral("02-01"));
    QCOMPARE(axis.labels.at(1).text, QStringLiteral("02-06"));
}

void ChartAxisTest::addsYearWhenMonthDayRepeats()
{
    const QVector<QDate> dates = {QDate(2026, 1, 5), QDate(2026, 8, 1), QDate(2027, 1, 5)};
    QVERIFY(chartaxis::needsYearInLabels(dates));

    const chartaxis::DateAxis axis = chartaxis::buildDateAxis(dates, 0.0);
    QCOMPARE(axis.labels.size(), 3);
    QCOMPARE(axis.labels.at(0).text, QStringLiteral("26-01-05"));
    QCOMPARE(axis.labels.at(1).text, QStringLiteral("26-08-01"));
    QCOMPARE(axis.labels.at(2).text, QStringLiteral("27-01-05"));
}

void ChartAxisTest::keepsShortFormatWhenMonthDaysAreUnique()
{
    const QVector<QDate> dates = {QDate(2026, 12, 31), QDate(2027, 1, 1)};
    QVERIFY(!chartaxis::needsYearInLabels(dates));

    const chartaxis::DateAxis axis = chartaxis::buildDateAxis(dates, 0.0);
    QCOMPARE(axis.labels.at(0).text, QStringLiteral("12-31"));
    QCOMPARE(axis.labels.at(1).text, QStringLiteral("01-01"));
}

QTEST_MAIN(ChartAxisTest)
#include "tst_chart_axis.moc"
