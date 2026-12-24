#pragma once
#include <QObject>
#include <QString>

#include "mauikit_export.h"

/**
 * @brief Interface for services whose implementation depends on the platform.
 *
 * Platform backends implement input-device capability queries and
 * appearance information. A service may be unavailable on a particular
 * platform; callers should not assume every backend provides an interactive
 * implementation.
 */
class MAUIKIT_EXPORT AbstractPlatform : public QObject
{
    Q_OBJECT

    /** Whether the platform currently reports a dark appearance. */
    Q_PROPERTY(bool darkModeEnabled READ darkModeEnabled NOTIFY darkModeEnabledChanged)

public:
    explicit AbstractPlatform(QObject *parent = nullptr);

public Q_SLOTS:

    /** Returns whether the platform reports an available physical keyboard. */
    virtual bool hasKeyboard() = 0;

    /** Returns whether the platform reports an available pointing device. */
    virtual bool hasMouse() = 0;

    /**
     * Platform hook for posting a notification.
     *
     * The base implementation does nothing. Backends that support this hook
     * may use @p icon as a themed icon name and @p imageUrl as an image source.
     */
    virtual void notify(const QString &title, const QString &message, const QString &icon, const QString &imageUrl);

    virtual bool darkModeEnabled() = 0;

Q_SIGNALS:
    void hasKeyboardChanged();
    void hasMouseChanged();
    void darkModeEnabledChanged();
};
