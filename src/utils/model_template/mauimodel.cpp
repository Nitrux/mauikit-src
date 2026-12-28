/*
 * <one line to give the program's name and a brief idea of what it does.>
 * Copyright (C) 2019  camilo <chiguitar@unal.edu.co>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "mauimodel.h"
#include "mauilist.h"
#include <QDebug>
#include <utility>
#include <QDateTime>
#include <QRegularExpression>

MauiModel::MauiModel(QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_model(new PrivateAbstractListModel(this))
{

}

QVariantMap MauiModel::get(const int &index) const
{
    QVariantMap res;
    if (index >= this->rowCount() || index < 0)
        return res;

    const auto roleNames = this->roleNames();
    for (const auto &role : roleNames)
        res.insert(role, this->index(index, 0).data(FMH::MODEL_NAME_KEY[role]).toString());

    return res;
}

QVariantList MauiModel::getAll() const
{
    QVariantList res;
    for (auto i = 0; i < this->rowCount(); i++)
        res << this->get(i);

    return res;
}

void MauiModel::setFilter(const QString &filter)
{
    if (this->m_filter == filter)
        return;


    this->m_filter = filter;
    this->setFilterRegularExpression(this->m_filter);
    Q_EMIT this->filterChanged(this->m_filter);

}

const QString MauiModel::getFilter() const
{
    return this->m_filter;
}

void MauiModel::setFilters(const QStringList& filters)
{
    if (this->m_filters == filters)
        return;
    
    this->m_filters = filters;
    QString rx;
    for( int i = 0; i < m_filters.count(); ++i )
    {
        QString filter = QRegularExpression::escape( m_filters.at(i) );
        if( i > 0 )
            rx += '|';
        rx += filter;
    }
    QRegularExpression reg(rx, filterCaseSensitivity() == Qt::CaseSensitivity::CaseInsensitive ? QRegularExpression::CaseInsensitiveOption : QRegularExpression::NoPatternOption);
//    reg.setCaseSensitivity(filterCaseSensitivity());
    this->setFilterRegularExpression(reg);
    Q_EMIT this->filtersChanged(this->m_filters);
}

const QStringList MauiModel::getFilters() const
{
    return m_filters;
}

void MauiModel::clearFilters()
{   
    this->m_filter.clear();
    this->m_filters.clear();
    this->setFilterFixedString("");
    this->setFilterRegularExpression("");
    Q_EMIT this->filtersChanged(this->m_filters);
    Q_EMIT this->filterChanged(this->m_filter);
    
}

void MauiModel::PrivateAbstractListModel::reset()
{
    m_updateTimer.stop();
    m_pendingUpdates.clear();
    this->beginResetModel();
    this->endResetModel();    
}

QString MauiModel::getFilterRoleName() const
{
    return m_filter;
}

void MauiModel::setSortOrder(const Qt::SortOrder &sortOrder)
{
    if (this->m_sortOrder == sortOrder)
        return;

    this->m_sortOrder = sortOrder;
    Q_EMIT this->sortOrderChanged(this->m_sortOrder);
    this->sort(0, this->m_sortOrder);
}

Qt::SortOrder MauiModel::getSortOrder() const
{
    return this->m_sortOrder;
}

void MauiModel::setSort(const QString &sort)
{
    if (this->m_sort == sort)
        return;

    this->m_sort = sort;
    Q_EMIT this->sortChanged(this->m_sort);
    this->setSortRole(FMH::MODEL_NAME_KEY[sort]);
    // Use invalidate() instead of sort() because when dynamicSortFilter is
    // enabled, Qt's sort(column, order) early-returns when column and order
    // are unchanged — ignoring a role change from setSortRole above.
    // invalidate() clears the proxy mapping, forcing a full rebuild that
    // honours the newly set sort role.
    this->invalidate();
}

QString MauiModel::getSort() const
{
    return this->m_sort;
}

int MauiModel::count() const
{
    return this->rowCount();
}

int MauiModel::mappedFromSource(const int &index) const
{
    return this->mapFromSource(this->m_model->index(index, 0)).row();
}

int MauiModel::mappedToSource(const int &index) const
{
    return this->mapToSource(this->index(index, 0)).row();
}

void MauiModel::setFilterRoleName(QString filter)
{
    if (m_filterRoleName == filter)
        return;

    m_filterRoleName = filter;
    Q_EMIT filterRoleNameChanged(m_filterRoleName);
    this->setFilterRole(FMH::MODEL_NAME_KEY[m_filterRoleName]);
}

bool MauiModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    // Layout changes rebuild the proxy mapping even for an unfiltered view.
    if (filterRegularExpression().pattern().isEmpty())
        return true;

    if (this->filterRole() != Qt::DisplayRole) {
        QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
        const auto data = this->sourceModel()->data(index, this->filterRole()).toString();
        return data.contains(this->filterRegularExpression());
    }

    const auto roleNames = this->sourceModel()->roleNames();
    for (const auto &role : roleNames) {
        QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
        const auto data = this->sourceModel()->data(index, FMH::MODEL_NAME_KEY[role]).toString();
        if (data.contains(this->filterRegularExpression()))
            return true;
        else
            continue;
    }

    return false;
}

bool MauiModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    if (this->sortRole() == FMH::MODEL_KEY::SIZE) {
        bool leftOk = false;
        bool rightOk = false;
        const qint64 leftSize = this->sourceModel()->data(source_left, this->sortRole()).toLongLong(&leftOk);
        const qint64 rightSize = this->sourceModel()->data(source_right, this->sortRole()).toLongLong(&rightOk);

        if (leftOk && rightOk)
            return leftSize < rightSize;
    }

    return QSortFilterProxyModel::lessThan(source_left, source_right);
}

MauiList *MauiModel::getList() const
{
    return this->m_list;
}

void MauiModel::PrivateAbstractListModel::flushUpdates()
{
    m_updateTimer.stop();
    const auto pending = std::exchange(m_pendingUpdates, {});
    auto it = pending.cbegin();
    while (it != pending.cend())
    {
        const int first = it.key();
        int last = first;
        auto roles = it.value();
        std::sort(roles.begin(), roles.end());
        ++it;
        while (it != pending.cend() && it.key() == last + 1)
        {
            auto nextRoles = it.value();
            std::sort(nextRoles.begin(), nextRoles.end());
            if (roles != nextRoles)
                break;
            last = it.key();
            ++it;
        }
        if (first >= 0 && last < rowCount())
            Q_EMIT dataChanged(index(first, 0), index(last, 0), roles);
    }
}

void MauiModel::PrivateAbstractListModel::setUpList()
{
    m_updateTimer.stop();
    m_pendingUpdates.clear();
    beginResetModel();

    if (m_model->getList())
        m_model->getList()->disconnect(this);

    if (m_model->getList()) {
        connect(m_model->getList(), &MauiList::preItemsInserted, this, [this](int first, int last) {
            flushUpdates();
            beginInsertRows({}, first, last);
        }, Qt::DirectConnection);
        connect(m_model->getList(), &MauiList::preItemsRemoved, this, [this](int first, int last) {
            flushUpdates();
            beginRemoveRows({}, first, last);
        }, Qt::DirectConnection);
        connect(m_model->getList(), &MauiList::preItemsReordered, this, [this]() {
            flushUpdates();
            Q_EMIT layoutAboutToBeChanged({}, QAbstractItemModel::VerticalSortHint);
        }, Qt::DirectConnection);
        connect(m_model->getList(), &MauiList::postItemsReordered, this, [this](const QVector<int> &newRows) {
            // Include indexes created by proxies and selections during layoutAboutToBeChanged.
            const auto previous = persistentIndexList();
            QModelIndexList next;
            next.reserve(previous.size());
            for (const auto &oldIndex : previous)
                next.append(index(newRows.at(oldIndex.row()), oldIndex.column()));
            changePersistentIndexList(previous, next);
            Q_EMIT layoutChanged({}, QAbstractItemModel::VerticalSortHint);
        }, Qt::DirectConnection);
        connect(m_model->getList(), &MauiList::preItemMoved, this, [this](int from, int to) {
            flushUpdates();
            beginMoveRows({}, from, from, {}, from < to ? to + 1 : to);
        }, Qt::DirectConnection);
        connect(m_model->getList(), &MauiList::postItemMoved, this, [this]() { endMoveRows(); }, Qt::DirectConnection);
        connect(
            m_model->getList(),
            &MauiList::preItemAppendedAt,
            this,
            [this](int index) {
                flushUpdates();
                beginInsertRows(QModelIndex(), index, index);
            },
            Qt::DirectConnection);

        connect(
            m_model->getList(),
            &MauiList::preItemAppended,
            this,
            [this]() {
                const int index = m_model->getList()->getCount();
                flushUpdates();
                beginInsertRows(QModelIndex(), index, index);
            },
            Qt::DirectConnection);

        connect(
            m_model->getList(),
            &MauiList::preItemsAppended,
            this,
            [this](uint count) {
                const int index = m_model->getList()->getCount();
                flushUpdates();
                beginInsertRows(QModelIndex(), index, index + count - 1);
            },
            Qt::DirectConnection);

        connect(
            m_model->getList(),
            &MauiList::postItemAppended,
            this,
            [this]() {
                endInsertRows();
            },
            Qt::DirectConnection);

        connect(
            m_model->getList(),
            &MauiList::preItemRemoved,
            this,
            [this](int index) {
                flushUpdates();
                beginRemoveRows(QModelIndex(), index, index);
            },
            Qt::DirectConnection);

        connect(
            m_model->getList(),
            &MauiList::postItemRemoved,
            this,
            [this]() {
                endRemoveRows();
            },
            Qt::DirectConnection);

        connect(
            m_model->getList(),
            &MauiList::updateModel,
            this,
            [this](int index, QVector<int> roles) {
                const auto sourceIndex = this->index(index, 0);
                if (!sourceIndex.isValid()) {
                    return;
                }

                auto existing = m_pendingUpdates.find(index);
                if (existing == m_pendingUpdates.end())
                    m_pendingUpdates.insert(index, roles);
                else if (roles.isEmpty())
                    existing.value().clear();
                else if (!existing.value().isEmpty())
                    for (const auto role : roles)
                        if (!existing.value().contains(role))
                            existing.value().append(role);
                m_updateTimer.start();
            },
            Qt::DirectConnection);

        connect(
            m_model->getList(),
            &MauiList::preListChanged,
            this,
            [this]() {
                m_updateTimer.stop();
                m_pendingUpdates.clear();
                beginResetModel();
            },
            Qt::DirectConnection);

        connect(
            m_model->getList(),
            &MauiList::postListChanged,
            this,
            [this]() {
                endResetModel();
            },
            Qt::DirectConnection);
        
        connect(
            m_model->getList(),
                &MauiList::itemMoved,
                this, [this](int from, int to) {
                    const bool changed = !m_pendingUpdates.isEmpty();
                    m_pendingUpdates.clear();
                    m_updateTimer.stop();
                    m_model->move(from, to);
                    if (changed && rowCount() > 0)
                        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0));
                }, Qt::DirectConnection);
    }

    endResetModel();
}

void MauiModel::setList(MauiList *value)
{
    if(value && value != this->m_list)
    {
        MauiList *oldList = this->m_list;
        this->m_list = value;
        this->m_list->modelHooked();

        // Disconnect old list before setUpList so stale connections are cleaned up.
        if (oldList && oldList != value)
        {
            oldList->disconnect(this->m_model);
        }

        this->m_model->setUpList();
        Q_EMIT this->listChanged();

        this->setSourceModel(this->m_model);
        this->setDynamicSortFilter(true);
    }
}

MauiModel::PrivateAbstractListModel::PrivateAbstractListModel(MauiModel *model)
    : QAbstractListModel(model)
    , m_model(model)
{
    m_updateTimer.setParent(this);
    m_updateTimer.setSingleShot(true);
    connect(&m_updateTimer, &QTimer::timeout, this, &PrivateAbstractListModel::flushUpdates);

    connect(
        this,
        &QAbstractListModel::rowsInserted,
        this,
        [this](QModelIndex, int, int) {
            if (m_model->getList()) {
                Q_EMIT this->m_model->countChanged();
            }
        },
        Qt::DirectConnection);

    connect(
        this,
        &QAbstractListModel::rowsRemoved,
        this,
        [this](QModelIndex, int, int) {
            if (m_model->getList()) {
                Q_EMIT this->m_model->countChanged();
            }
        },
        Qt::DirectConnection);
}

int MauiModel::PrivateAbstractListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid() || !m_model->getList())
    {        
        return 0;
    }    
        
    return m_model->getList()->getCount();
}
    

QVariant MauiModel::PrivateAbstractListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || !m_model->getList())
        return QVariant();

    auto value = m_model->getList()->getItem(index.row()).value(static_cast<FMH::MODEL_KEY>(role));

    if (role == FMH::MODEL_KEY::ADDDATE || role == FMH::MODEL_KEY::DATE || role == FMH::MODEL_KEY::MODIFIED || role == FMH::MODEL_KEY::RELEASEDATE) {
        const auto date = QDateTime::fromString(value, Qt::TextDate);
        if (date.isValid())
            return date;
    }

    return value;
}

bool MauiModel::PrivateAbstractListModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    Q_UNUSED(index);
    Q_UNUSED(value);
    Q_UNUSED(role);

    return false;
}

Qt::ItemFlags MauiModel::PrivateAbstractListModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    return Qt::ItemIsEditable; // FIXME: Implement me!
}

QHash<int, QByteArray> MauiModel::PrivateAbstractListModel::roleNames() const
{
    static const auto names = [] {
        QHash<int, QByteArray> roles;
        roles.reserve(FMH::MODEL_NAME.size());
        for (auto it = FMH::MODEL_NAME.cbegin(); it != FMH::MODEL_NAME.cend(); ++it)
            roles.insert(it.key(), it.value().toUtf8());
        return roles;
    }();
    return names;
}

bool MauiModel::move(const int &index, const int &to)
{
    if(index == to)
        return false;
    
    if(index>=0 && index< count())
    {
        if(to >= count() || to < 0)
            return false;
        
        beginMoveRows(QModelIndex(), index, index, QModelIndex(), index < to ? to+1 : to);
        endMoveRows();
    }
    
    return true;
}

/*!
 * Must be reimplemented, because moving rows should be possible
 * \brief ListModel::moveRows
 * \param sourceParent
 * \param sourceRow
 * \param count
 * \param destinationParent
 * \param destinationChild
 * \return
 */
bool MauiModel::moveRows(const QModelIndex &sourceParent, int sourceRow, int count, const QModelIndex &destinationParent, int destinationChild) {
    if (sourceRow < 0
        //|| sourceRow + count - 1 >= rowCount(sourceParent)
        || destinationChild <= 0
        //|| destinationChild > rowCount(destinationParent)
        || sourceRow == destinationChild - 1
        || count <= 0) {
        return false;
        }
        
        return true;
}

bool MauiModel::moveRow(const QModelIndex &sourceParent, int sourceRow, const QModelIndex &destinationParent, int destinationChild) {
    
    return true;
}
