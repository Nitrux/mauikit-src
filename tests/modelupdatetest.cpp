#include "../src/utils/model_template/mauilist.h"
#include "../src/utils/model_template/mauimodel.h"

#include <QGuiApplication>
#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

// MauiList originally contained only these bases. Its size must remain compatible
// with applications and QML plugins compiled against that exported layout.
class OriginalMauiListLayout : public QObject, public QQmlParserStatus {};
static_assert(sizeof(MauiList) == sizeof(OriginalMauiListLayout), "MauiList ABI size changed");
static_assert(alignof(MauiList) == alignof(OriginalMauiListLayout), "MauiList ABI alignment changed");

class TestList : public MauiList
{
public:
    FMH::MODEL_LIST rows{{{FMH::MODEL_KEY::LABEL, QStringLiteral("first")}},
                         {{FMH::MODEL_KEY::LABEL, QStringLiteral("second")}}};
    const FMH::MODEL_LIST &items() const override { return rows; }
    void reconcile(const FMH::MODEL_LIST &next) { reconcileItems(rows, next, FMH::MODEL_KEY::PATH); }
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
    void emptyFilterAcceptsAllRows()
    {
        TestList list;
        MauiModel model;
        model.setList(&list);
        QCOMPARE(model.rowCount(), 2);
        model.setFilter(QStringLiteral("^second$"));
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.mappedToSource(0), 1);
        model.clearFilters();
        QCOMPARE(model.rowCount(), 2);
        model.setFilterRole(FMH::MODEL_KEY::LABEL);
        model.setFilter(QStringLiteral("^first$"));
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.mappedToSource(0), 0);
        model.clearFilters();
        QCOMPARE(model.rowCount(), 2);
    }

    void reconciliationPreservesPersistentRows()
    {
        auto item = [](const QString &path, const QString &label) {
            return FMH::MODEL{{FMH::MODEL_KEY::PATH, path}, {FMH::MODEL_KEY::LABEL, label}};
        };
        TestList list;
        list.rows = {item("a", "A"), item("b", "B"), item("c", "C"), item("d", "D")};
        MauiModel model;
        model.setList(&list);
        auto *source = model.sourceModel();
        QAbstractItemModelTester tester(source, QAbstractItemModelTester::FailureReportingMode::Fatal);
        QPersistentModelIndex kept(source->index(2, 0));
        QPersistentModelIndex removed(source->index(1, 0));
        QSignalSpy resets(source, &QAbstractItemModel::modelReset);
        QSignalSpy moves(source, &QAbstractItemModel::rowsMoved);
        const FMH::MODEL_LIST next{item("c", "Changed"), item("new", "New"), item("a", "A")};
        list.reconcile(next);
        QCOMPARE(list.rows, next);
        QCOMPARE(resets.count(), 0);
        QCOMPARE(moves.count(), 1);
        QVERIFY(kept.isValid());
        QCOMPARE(kept.row(), 0);
        QCOMPARE(kept.data(FMH::MODEL_KEY::LABEL).toString(), QStringLiteral("Changed"));
        QVERIFY(!removed.isValid());
        list.reconcile({});
        QVERIFY(!kept.isValid());
        QCOMPARE(source->rowCount(), 0);
        QCOMPARE(resets.count(), 0);
    }

    void duplicateIdentitiesUseAReset()
    {
        TestList list;
        list.rows = {{{FMH::MODEL_KEY::PATH, "same"}}, {{FMH::MODEL_KEY::PATH, "same"}}};
        MauiModel model;
        model.setList(&list);
        QSignalSpy resets(model.sourceModel(), &QAbstractItemModel::modelReset);
        const FMH::MODEL_LIST next{{{FMH::MODEL_KEY::PATH, "next"}}};
        list.reconcile(next);
        QCOMPARE(resets.count(), 1);
        QCOMPARE(list.rows, next);
    }

    void lookupCachesStayWithTheirLists()
    {
        TestList first;
        TestList second;
        QCOMPARE(first.find(QStringLiteral("first")), 0);
        QCOMPARE(second.find(QStringLiteral("first")), 0);
        first.change(0, QStringLiteral("changed"));
        QCOMPARE(first.find(QStringLiteral("first")), -1);
        QCOMPARE(second.find(QStringLiteral("first")), 0);
        first.clear();
        QCOMPARE(first.find(QStringLiteral("second")), -1);
        QCOMPARE(second.find(QStringLiteral("second")), 1);
    }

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
