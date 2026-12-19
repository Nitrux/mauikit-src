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

#include "mauilist.h"
#include <QDebug>
#include <QSet>
#include <QVariant>

namespace
{
constexpr auto lookupCacheProperty = "_mauikit_list_lookup_cache";

// Keep cache storage out of MauiList's exported layout: applications subclass it.
class LookupCache final : public QObject
{
public:
    explicit LookupCache(QObject *parent) : QObject(parent) {}
    QHash<int, QHash<QString, int>> indexes;
};

LookupCache *lookupCache(const MauiList *list)
{
    return static_cast<LookupCache *>(list->property(lookupCacheProperty).value<QObject *>());
}
}

MauiList::MauiList(QObject *parent)
    : QObject(parent)
{
    auto *cache = new LookupCache(this);
    setProperty(lookupCacheProperty, QVariant::fromValue(static_cast<QObject *>(cache)));
    auto invalidate = [cache]() { cache->indexes.clear(); };
    connect(this, &MauiList::preListChanged, this, invalidate);
    connect(this, &MauiList::postListChanged, this, invalidate);
    connect(this, &MauiList::preItemAppended, this, invalidate);
    connect(this, &MauiList::preItemsAppended, this, invalidate);
    connect(this, &MauiList::preItemAppendedAt, this, invalidate);
    connect(this, &MauiList::postItemAppended, this, invalidate);
    connect(this, &MauiList::preItemRemoved, this, invalidate);
    connect(this, &MauiList::postItemRemoved, this, invalidate);
    connect(this, &MauiList::updateModel, this, [cache](int, const QVector<int> &roles) {
        if (roles.isEmpty())
            cache->indexes.clear();
        else
            for (const int role : roles)
                cache->indexes.remove(role);
    });
    connect(this, &MauiList::itemMoved, this, invalidate);
    connect(this, &MauiList::countChanged, this, invalidate);
    connect(this, &MauiList::preItemsInserted, this, invalidate);
    connect(this, &MauiList::preItemsRemoved, this, invalidate);
    connect(this, &MauiList::preItemMoved, this, invalidate);
    connect(this, &MauiList::postItemMoved, this, invalidate);
}

int MauiList::getCount() const
{
    return this->items().count(); 
}

QVariantMap MauiList::get(const int &index) const
{    
    return FMH::toMap(this->getItem(index));    
}

FMH::MODEL MauiList::getItem(const int &index) const
{
    if (index >= 0 && this->getCount() > 0 && index < this->getCount()) {
        return this->items()[index];
    }
    
    return FMH::MODEL();
}

bool MauiList::exists(const FMH::MODEL_KEY &key, const QString &value) const
{
    return this->indexOf(key, value) >= 0;
}

void MauiList::invalidateLookupIndexes() const
{
    lookupCache(this)->indexes.clear();
}

int MauiList::indexOf(const FMH::MODEL_KEY &key, const QString &value) const
{
    auto &indexes = lookupCache(this)->indexes;
    auto index = indexes.constFind(int(key));
    if (index == indexes.cend())
    {
        QHash<QString, int> rows;
        const auto &list = items();
        for (int row = 0; row < list.size(); ++row)
        {
            const auto value = list.at(row).value(key);
            if (!rows.contains(value))
                rows.insert(value, row);
        }
        index = indexes.insert(int(key), std::move(rows));
    }
    return index.value().value(value, -1);
}

void MauiList::reconcileItems(FMH::MODEL_LIST &current, const FMH::MODEL_LIST &replacement, FMH::MODEL_KEY identity)
{
    if (current == replacement)
        return;
    QHash<QString, int> positions;
    QSet<QString> wanted;
    bool unique = true;
    for (int row = 0; row < current.size(); ++row)
    {
        const auto key = current.at(row).value(identity);
        if (key.isEmpty() || positions.contains(key))
            unique = false;
        positions.insert(key, row);
    }
    for (const auto &item : replacement)
    {
        const auto key = item.value(identity);
        if (key.isEmpty() || wanted.contains(key))
            unique = false;
        wanted.insert(key);
    }
    const auto previousCount = current.size();
    if (!unique)
    {
        Q_EMIT preListChanged();
        current = replacement;
        Q_EMIT postListChanged();
    }
    else
    {
        // Remove contiguous runs from the end so earlier row numbers stay valid.
        for (int last = current.size() - 1; last >= 0; )
        {
            if (wanted.contains(current.at(last).value(identity)))
            {
                --last;
                continue;
            }
            int first = last;
            while (first > 0 && !wanted.contains(current.at(first - 1).value(identity)))
                --first;
            Q_EMIT preItemsRemoved(first, last);
            current.remove(first, last - first + 1);
            Q_EMIT postItemRemoved();
            last = first - 1;
        }
        positions.clear();
        for (int row = 0; row < current.size(); ++row)
            positions.insert(current.at(row).value(identity), row);
        for (int row = 0; row < replacement.size(); ++row)
        {
            const auto key = replacement.at(row).value(identity);
            const int from = positions.value(key, -1);
            if (from < 0)
            {
                int last = row;
                while (last + 1 < replacement.size() && !positions.contains(replacement.at(last + 1).value(identity)))
                    ++last;
                Q_EMIT preItemsInserted(row, last);
                current.insert(row, last - row + 1, FMH::MODEL());
                for (int next = row; next <= last; ++next)
                    current[next] = replacement.at(next);
                Q_EMIT postItemAppended();
                for (int next = row; next < current.size(); ++next)
                    positions.insert(current.at(next).value(identity), next);
                row = last;
                continue;
            }
            if (from != row)
            {
                Q_EMIT preItemMoved(from, row);
                current.move(from, row);
                Q_EMIT postItemMoved();
                for (int next = row; next <= from; ++next)
                    positions.insert(current.at(next).value(identity), next);
            }
            const auto &next = replacement.at(row);
            auto &previous = current[row];
            if (previous == next)
                continue;
            QVector<int> roles;
            for (auto it = previous.cbegin(); it != previous.cend(); ++it)
                if (!next.contains(it.key()) || next.value(it.key()) != it.value())
                    roles.append(it.key());
            for (auto it = next.cbegin(); it != next.cend(); ++it)
                if (!previous.contains(it.key()))
                    roles.append(it.key());
            previous = next;
            Q_EMIT updateModel(row, roles);
        }
    }
    invalidateLookupIndexes();
    if (previousCount != current.size())
        Q_EMIT countChanged();
}
