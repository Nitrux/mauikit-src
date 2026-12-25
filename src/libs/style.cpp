#include "style.h"
#include <QCoreApplication>
#include <QGuiApplication>
#include <QFileInfo>
#include <QImageReader>
#include <QIcon>
#include <QSettings>
#include <QSet>
#include <QStyle>
#include <QApplication>
#include <QFontDatabase>
#include <QStyleHints>
#include <QWindow>
#include <QWidget>
#include <QMainWindow>
#include <QToolBar>
#include <MauiMan4/mauimanutils.h>
#include <MauiMan4/thememanager.h>

Q_GLOBAL_STATIC(Style, styleInstance)

void Style::styleChanged()
{
    // It should be safe to use qApp->style() unguarded here, because the signal
    // will only have been connected if qApp is a QApplication.
    
    Q_ASSERT(qobject_cast<QApplication *>(QCoreApplication::instance()));
    
    auto *style = qApp->style();
    if (!style || QCoreApplication::closingDown()) {
        return;
    }

    Q_ASSERT(style != sender());

    connect(style, &QObject::destroyed, this, &Style::styleChanged);

    m_currentIconTheme = QIcon::themeName();
    Q_EMIT currentIconThemeChanged(m_currentIconTheme);
    
    m_monospacedFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    Q_EMIT monospacedFontChanged();
}

Style::Style(QObject *parent) : QObject(parent)
    ,m_iconSizes (new GroupSizes(8,16, 22, 32, 48, 64, 128, this))
    ,m_space( new GroupSizes(4, 6, 8, 16, 24, 32, 40, this))
    ,m_fontSizes(new GroupSizes(this))
    ,m_units(new Units(this))
    ,m_accentColor(QColor("#26c6da"))
    ,m_themeSettings( new MauiMan::ThemeManager(this))
{
    qGuiApp->installEventFilter(this);

    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme)
            {
                if(m_styleType_blocked)
                    return;

                // A platform hint must not replace Auto with the built-in Light/Dark palettes.
                const auto oldStyleType = styleType();
                unsetStyeType();
                if (oldStyleType == styleType())
                    Q_EMIT styleTypeChanged(styleType());
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::styleTypeChanged, this, [this](int type)
            {
                if(m_styleType_blocked)
                    return;

                const auto oldStyleType = styleType();
                m_styleType = static_cast<Style::StyleType>(type);
                if (oldStyleType != styleType())
                    Q_EMIT styleTypeChanged(styleType());
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::adaptiveColorSchemeEnabledChanged, this, [this](bool)
            {
                if (m_styleType_blocked == false)
                    Q_EMIT styleTypeChanged(styleType());
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::adaptiveColorSchemeSourceChanged, this, [this](const QString &source)
            {
                if (m_adaptiveColorSchemeSource_blocked == false)
                    Q_EMIT adaptiveColorSchemeSourceChanged(source);
                if (m_styleType_blocked == false)
                    Q_EMIT styleTypeChanged(styleType());
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::accentColorChanged, this, [this](const QColor &color)
            {
                m_accentColor = color;
                Q_EMIT this->accentColorChanged(m_accentColor);
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::borderRadiusChanged, this, [this](uint radius)
            {
                m_radiusV = radius;
                Q_EMIT this->radiusVChanged(m_radiusV);
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::iconSizeChanged, this, [this](uint size)
            {
                m_iconSize = size;
                Q_EMIT this->iconSizeChanged(m_iconSize);
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::paddingSizeChanged, this, [this](uint size)
            {
                m_defaultPadding = size;
                Q_EMIT this->defaultPaddingChanged();
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::marginSizeChanged, this, [this](uint size)
            {
                m_contentMargins = size;
                Q_EMIT this->contentMarginsChanged();
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::spacingSizeChanged, this, [this](uint size)
            {
                m_defaultSpacing = size;
                Q_EMIT this->defaultSpacingChanged();
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::enableEffectsChanged, this, [this](bool value)
            {
                m_enableEffects = value;
                Q_EMIT this->enableEffectsChanged(m_enableEffects);
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::enableEffectsChanged, this, [this](bool value)
            {
                m_enableEffects = value;
                Q_EMIT this->enableEffectsChanged(m_enableEffects);
            });

    connect(m_themeSettings, &MauiMan::ThemeManager::scrollBarOnLeftChanged, this, [this](bool value)
            {
                m_scrollBarOnLeft = value;
                Q_EMIT this->scrollBarOnLeftChanged(m_scrollBarOnLeft);
            });

    if(MauiManUtils::instance()->serverRunning())
    {
        connect(m_themeSettings, &MauiMan::ThemeManager::iconThemeChanged, this, [this](QString name)
                {
                    m_currentIconTheme = name;
                    Q_EMIT currentIconThemeChanged(m_currentIconTheme);
                });
    }else
    {
      //        //to be able to check and icon theme change rely on the style being reset, this not even works on Plasma, so do we need it?
      //       QStyle *style = qApp->style();
      //       if (style)
      //       {
      //           connect(style, &QObject::destroyed, this, &Style::styleChanged);
      //       }
    }

    m_defaultFont = qGuiApp->font();
    m_monospacedFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    setFontSizes();

    m_radiusV = m_themeSettings->borderRadius();
    m_iconSize = m_themeSettings->iconSize();
    m_accentColor = m_themeSettings->accentColor();

    m_contentMargins = m_themeSettings->marginSize();
    m_defaultPadding = m_themeSettings->paddingSize();
    m_defaultSpacing = m_themeSettings->spacingSize();
    m_scrollBarOnLeft = m_themeSettings->scrollBarOnLeft();

    m_currentIconTheme = QIcon::themeName();

           //TODO Use new Qt6 StyelHint properties for this

           //For Maui Session we want to use MauiMan
           //Hold this back until a stable maui session is released
           // if(!MauiManUtils::instance()->serverRunning())
           // {
           //     switch(QGuiApplication::styleHints()->colorScheme())
           //     {
           //     case Qt::ColorScheme::Unknown:
           //         m_styleType = static_cast<Style::StyleType>(m_themeSettings->styleType());
           //         break;
           //     case Qt::ColorScheme::Light:
           //         m_styleType = Style::StyleType::Light;
           //         break;
           //     case Qt::ColorScheme::Dark:
           //         m_styleType = Style::StyleType::Dark;
           //         break;
           //     }
           // }
           // else

    int styleType = m_themeSettings->styleType();
    if (qEnvironmentVariableIsSet("MAUI_STYLE_TYPE"))
    {
        auto type = qgetenv("MAUI_STYLE_TYPE");

        bool ok; // This boolean will indicate if the conversion was successful
        int intValue = type.toInt(&ok);
        if (ok) {
            if(intValue >=0 && intValue <= 3)
            {
                styleType = intValue;
            }
        }
    }

    m_styleType = static_cast<Style::StyleType>(styleType);

    m_enableEffects = m_themeSettings->enableEffects();
}

void Style::setFontSizes()
{

    m_defaultFontSize = m_defaultFont.pointSize () > 0 ? m_defaultFont.pointSize () : m_defaultFont.pixelSize();

    m_fontSizes->m_tiny = m_defaultFontSize-2;
    m_fontSizes->m_small = m_defaultFontSize-1;
    m_fontSizes->m_medium = m_defaultFontSize;
    m_fontSizes->m_big = m_defaultFontSize+1;
    m_fontSizes->m_large = m_defaultFontSize+2;
    m_fontSizes->m_huge = m_defaultFontSize+3;
    m_fontSizes->m_enormous = m_defaultFontSize+4;

    m_h1Font.setPointSize(m_fontSizes->m_enormous);
    m_h1Font.setWeight(QFont::Black);
    m_h1Font.setBold(true);

    m_h2Font.setPointSize(m_fontSizes->m_big);
    m_h2Font.setWeight(QFont::DemiBold);
    // m_h2Font.setBold(false);
}

void Style::setRadiusV(const uint& radius)
{
    if(m_radiusV == radius)
    {
        return;
    }

    m_radiusV = radius;
    Q_EMIT radiusVChanged(m_radiusV);
}

bool Style::enableEffects() const
{
    return m_enableEffects;
}

bool Style::translucencyAvailable() const
{
    return m_translucencyAvailable;
}

void Style::setTranslucencyAvailable(const bool &value)
{
    if(value == m_translucencyAvailable)
    {
        return;
    }

    m_translucencyAvailable = value;
    Q_EMIT this->translucencyAvailableChanged(m_translucencyAvailable);
}


Style *Style::qmlAttachedProperties(QObject *object)
{
    Q_UNUSED(object)
    return Style::instance();
}

Style *Style::instance()
{
    return styleInstance();
}

int getClosest(int, int, int);

// Returns element closest to target in arr[]
int findClosest(int arr[], int n, int target)
{
    // Corner cases
    if (target <= arr[0])
        return arr[0];
    if (target >= arr[n - 1])
        return arr[n - 1];

           // Doing binary search
    int i = 0, j = n, mid = 0;
    while (i < j) {
        mid = (i + j) / 2;

        if (arr[mid] == target)
            return arr[mid];

        /* If target is less than array element,
         *        then search in left */
        if (target < arr[mid]) {

            // If target is greater than previous
            // to mid, return closest of two
            if (mid > 0 && target > arr[mid - 1])
                return getClosest(arr[mid - 1],
                                  arr[mid], target);

            /* Repeat for left half */
            j = mid;
        }

               // If target is greater than mid
        else {
            if (mid < n - 1 && target < arr[mid + 1])
                return getClosest(arr[mid],
                                  arr[mid + 1], target);
            // update i
            i = mid + 1;
        }
    }

           // Only single element left after search
    return arr[mid];
}

// Method to compare which one is the more close.
// We find the closest by taking the difference
// between the target and both values. It assumes
// that val2 is greater than val1 and target lies
// between these two.
int getClosest(int val1, int val2,
               int target)
{
    if (target - val1 >= val2 - target)
        return val2;
    else
        return val1;
}


QString Style::toastIcon(const QString &name) const
{
    // Never use small monochrome sections for toasts, even when the same icon exists at several sizes.
    const QString fallback = QStringLiteral("dialog-information");
    const QString requested = name.startsWith(QStringLiteral("dialog-")) && !name.contains(QLatin1Char('/'))
        && !name.endsWith(QStringLiteral("-symbolic")) ? name : fallback;
    const auto paths = QIcon::themeSearchPaths();
    QStringList themes{QIcon::themeName()};
    QSet<QString> visited;
    QString information;
    while (!themes.isEmpty()) {
        const QString theme = themes.takeFirst();
        if (theme.isEmpty() || visited.contains(theme))
            continue;
        visited.insert(theme);
        QString match;
        int bestSize = 0;
        for (const auto &path : paths) {
            const QString base = path + QLatin1Char('/') + theme + QLatin1Char('/');
            QSettings index(base + QStringLiteral("index.theme"), QSettings::IniFormat);
            themes.append(index.value(QStringLiteral("Icon Theme/Inherits")).toStringList());
            const auto sections = index.value(QStringLiteral("Icon Theme/Directories")).toStringList();
            for (const auto &section : sections) {
                const int size = index.value(section + QStringLiteral("/Size")).toInt();
                if (size < 32 || index.value(section + QStringLiteral("/Context")).toString() != QStringLiteral("Status"))
                    continue;
                const QString dir = base + section + QLatin1Char('/');
                for (const auto &suffix : {QStringLiteral(".svg"), QStringLiteral(".png"), QStringLiteral(".svgz")}) {
                    if (information.isEmpty() && QFileInfo::exists(dir + fallback + suffix))
                        information = dir + fallback + suffix;
                    if ((bestSize == 0 || size < bestSize) && QFileInfo::exists(dir + requested + suffix)) {
                        match = dir + requested + suffix;
                        bestSize = size;
                    }
                }
            }
        }
        if (!match.isEmpty())
            return match;
    }
    return information;
}

int Style::mapToIconSizes(const int &size)
{
    int values[] = {8, 16, 22, 32, 48, 64, 128};
    int n = sizeof(values) / sizeof(values[0]);
    return findClosest (values, n, size);
}

GroupSizes::GroupSizes(const uint tiny, const uint small, const uint medium, const uint big, const uint large, const uint huge, const uint enormous, QObject *parent) : QObject(parent)
    ,m_tiny(tiny)
    ,m_small(small)
    ,m_medium(medium)
    ,m_big(big)
    ,m_large(large)
    ,m_huge(huge)
    ,m_enormous(enormous)

{

}

GroupSizes::GroupSizes(QObject* parent) : QObject(parent)
{
}


QVariant Style::adaptiveColorSchemeSource() const
{
    if (m_adaptiveColorSchemeSource_blocked)
        return m_adaptiveColorSchemeSource;
    return m_themeSettings->adaptiveColorSchemeSource();
}

void Style::setAdaptiveColorSchemeSource(const QVariant& source)
{
    const auto oldStyleType = styleType();
    const bool emptySource = source.isValid() == false || (source.canConvert<QString>() && source.toString().isEmpty());
    if (emptySource)
    {
        m_adaptiveColorSchemeSource_blocked = false;
        m_adaptiveColorSchemeSource = QVariant();
        Q_EMIT adaptiveColorSchemeSourceChanged(m_themeSettings->adaptiveColorSchemeSource());
        if (oldStyleType != styleType())
            Q_EMIT styleTypeChanged(styleType());
        return;
    }

    const bool wasBlocked = m_adaptiveColorSchemeSource_blocked;
    m_adaptiveColorSchemeSource_blocked = true;
    if (wasBlocked && source == m_adaptiveColorSchemeSource)
        return;

    m_adaptiveColorSchemeSource = source;
    Q_EMIT adaptiveColorSchemeSourceChanged(m_adaptiveColorSchemeSource);
    if (oldStyleType != styleType())
        Q_EMIT styleTypeChanged(styleType());
}

void Style::unsetAdaptiveColorSchemeSource()
{
    const auto oldStyleType = styleType();
    m_adaptiveColorSchemeSource_blocked = false;
    m_adaptiveColorSchemeSource = QVariant();
    Q_EMIT adaptiveColorSchemeSourceChanged(m_themeSettings->adaptiveColorSchemeSource());
    if (oldStyleType != styleType())
        Q_EMIT styleTypeChanged(styleType());
}

QColor Style::accentColor() const
{
    return m_accentColor;
}

void Style::setAccentColor(const QColor& color)
{
    m_accentColor_blocked = true;

    if(m_accentColor == color)
    {
        return;
    }

    m_accentColor = color;
    Q_EMIT accentColorChanged(m_accentColor);
}

void Style::unsetAccentColor()
{
    m_accentColor_blocked = false;
    m_accentColor = m_themeSettings->accentColor();
    Q_EMIT accentColorChanged(m_accentColor);
}

Style::StyleType Style::styleType() const
{
    if (m_styleType_blocked)
        return m_styleType;

    if (m_adaptiveColorSchemeSource_blocked && m_adaptiveColorSchemeSource.isValid())
    {
        if (m_adaptiveColorSchemeSource.canConvert<QString>() == false || m_adaptiveColorSchemeSource.toString().isEmpty() == false)
            return Style::StyleType::Adaptive;
    }

    const QString globalSource = m_themeSettings->adaptiveColorSchemeSource();
    if (m_themeSettings->adaptiveColorSchemeEnabled()
        && QFileInfo(globalSource).isFile()
        && QFileInfo(globalSource).isReadable()
        && QImageReader(globalSource).canRead())
        return Style::StyleType::Adaptive;

    return m_styleType;
}

void Style::setStyleType(const Style::StyleType &type)
{
    const auto oldStyleType = styleType();
    m_styleType_blocked = true;
    m_styleType = type;

    if (oldStyleType != styleType())
        Q_EMIT styleTypeChanged(styleType());
}

void Style::unsetStyeType()
{
    m_styleType_blocked = false;
    int styleType = m_themeSettings->styleType();
    if (qEnvironmentVariableIsSet("MAUI_STYLE_TYPE"))
    {
        auto type = qgetenv("MAUI_STYLE_TYPE");

        bool ok; // This boolean will indicate if the conversion was successful
        int intValue = type.toInt(&ok);
        if (ok) {
            if(intValue >=0 && intValue <= 3)
            {
                styleType = intValue;
            }
        }
    }

    const auto oldStyleType = this->styleType();
    m_styleType = static_cast<Style::StyleType>(styleType);
    if (oldStyleType != this->styleType())
        Q_EMIT styleTypeChanged(this->styleType());
}

Units::Units(QObject *parent) : QObject(parent)
    , m_fontMetrics(QFontMetricsF(QGuiApplication::font()))
    , m_gridUnit(m_fontMetrics.height())
    , m_veryLongDuration(400)
    , m_longDuration(200)
    , m_shortDuration(100)
    , m_veryShortDuration(50)
    , m_humanMoment(2000)
    , m_toolTipDelay(700)
{

}

uint Style::iconSize() const
{
    return m_iconSize;
}

QString Style::currentIconTheme() const
{
    return m_currentIconTheme;
}

bool Style::menusHaveIcons() const
{
    return !qApp->testAttribute(Qt::AA_DontShowIconsInMenus);
}

uint Style::scrollBarPolicy() const
{
    return 1;
}

bool Style::scrollBarOnLeft() const
{
    return m_scrollBarOnLeft;
}

bool Style::playSounds() const
{
    return true;
}

bool Style::eventFilter(QObject *watched, QEvent *event)
{
    // qDebug() << "EVENT HAPPENED" << event->type();

    if (watched == qGuiApp && event->type() == QEvent::ApplicationFontChange) {
        m_defaultFont = qGuiApp->font();
        setFontSizes();
        Q_EMIT defaultFontChanged();
        Q_EMIT fontSizesChanged();
        Q_EMIT h1FontChanged();
        Q_EMIT h2FontChanged();
        Q_EMIT monospacedFontChanged();

        return QObject::eventFilter(watched, event);
    }

    if (event->type() == QEvent::StyleChange || event->type() == QEvent::WindowActivate) {

        if(m_currentIconTheme != QIcon::themeName())
        {

            m_currentIconTheme = QIcon::themeName();
            Q_EMIT currentIconThemeChanged( m_currentIconTheme);
        }
        return QObject::eventFilter(watched, event);
    }

    return QObject::eventFilter(watched, event);
}
