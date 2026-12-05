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

QTEST_MAIN(ChartAxisTest)
#include "tst_chart_axis.moc"
