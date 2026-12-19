#include "../src/utils/model_template/mauilist.h"
#include "../src/utils/model_template/mauimodel.h"

#include <QGuiApplication>
#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

class TestList : public MauiList
{
public:
    FMH::MODEL_LIST rows{{{FMH::MODEL_KEY::LABEL, QStringLiteral("first")}},
                         {{FMH::MODEL_KEY::LABEL, QStringLiteral("second")}}};
    const FMH::MODEL_LIST &items() const override { return rows; }
    int find(const QString &value) const { return indexOf(FMH::MODEL_KEY::LABEL, value); }
    void change(int row, const QString &value)
    {
        rows[row][FMH::MODEL_KEY::LABEL] = value;
        Q_EMIT updateModel(row, {FMH::MODEL_KEY::LABEL});
    }
    void removeFirst()
    {
        Q_EMIT preItemRemoved(0);
        rows.removeFirst();
        Q_EMIT postItemRemoved();
    }
    void clear()
    {
        Q_EMIT preListChanged();
        rows.clear();
        Q_EMIT postListChanged();
    }
};

class ModelUpdateTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void lookupFollowsChangesAndRemovals()
    {
        TestList list;
        QCOMPARE(list.find(QStringLiteral("second")), 1);
        list.change(0, QStringLiteral("second"));
        QCOMPARE(list.find(QStringLiteral("second")), 0);
        QCOMPARE(list.find(QStringLiteral("first")), -1);
        list.removeFirst();
        QCOMPARE(list.find(QStringLiteral("second")), 0);
        list.clear();
        QCOMPARE(list.find(QStringLiteral("second")), -1);
    }

    void adjacentChangesArePublishedTogether()
    {
        TestList list;
        MauiModel model;
        model.setList(&list);
        auto *source = model.sourceModel();
        QAbstractItemModelTester tester(source, QAbstractItemModelTester::FailureReportingMode::Fatal);
        QSignalSpy changed(source, &QAbstractItemModel::dataChanged);
        list.change(0, QStringLiteral("changed first"));
        list.change(1, QStringLiteral("changed second"));
        QTRY_COMPARE(changed.count(), 1);
        QCOMPARE(qvariant_cast<QModelIndex>(changed.first().at(0)).row(), 0);
        QCOMPARE(qvariant_cast<QModelIndex>(changed.first().at(1)).row(), 1);
    }

    void pendingChangesRespectStructuralOperations()
    {
        TestList list;
        MauiModel model;
        model.setList(&list);
        auto *source = model.sourceModel();
        QAbstractItemModelTester tester(source, QAbstractItemModelTester::FailureReportingMode::Fatal);
        QSignalSpy changed(source, &QAbstractItemModel::dataChanged);
        list.change(1, QStringLiteral("kept"));
        list.removeFirst();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(source->rowCount(), 1);
        list.change(0, QStringLiteral("removed by reset"));
        list.clear();
        QCoreApplication::processEvents();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(source->rowCount(), 0);
    }


};

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    ModelUpdateTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "modelupdatetest.moc"
