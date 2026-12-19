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

MauiList::MauiList(QObject *parent)
    : QObject(parent)
{
    auto invalidate = [this]() { m_lookupIndexes.clear(); };
    connect(this, &MauiList::preListChanged, this, invalidate);
    connect(this, &MauiList::postListChanged, this, invalidate);
    connect(this, &MauiList::preItemAppended, this, invalidate);
    connect(this, &MauiList::preItemsAppended, this, invalidate);
    connect(this, &MauiList::preItemAppendedAt, this, invalidate);
    connect(this, &MauiList::postItemAppended, this, invalidate);
    connect(this, &MauiList::preItemRemoved, this, invalidate);
    connect(this, &MauiList::postItemRemoved, this, invalidate);
    connect(this, &MauiList::updateModel, this, [this](int, const QVector<int> &roles) {
        if (roles.isEmpty())
            m_lookupIndexes.clear();
        else
            for (const int role : roles)
                m_lookupIndexes.remove(role);
    });
    connect(this, &MauiList::itemMoved, this, invalidate);
    connect(this, &MauiList::countChanged, this, invalidate);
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

int MauiList::indexOf(const FMH::MODEL_KEY &key, const QString &value) const
{
    auto index = m_lookupIndexes.constFind(int(key));
    if (index == m_lookupIndexes.cend())
    {
        QHash<QString, int> rows;
        const auto &list = items();
        for (int row = 0; row < list.size(); ++row)
        {
            const auto value = list.at(row).value(key);
            if (!rows.contains(value))
                rows.insert(value, row);
        }
        index = m_lookupIndexes.insert(int(key), std::move(rows));
    }
    return index.value().value(value, -1);
}
