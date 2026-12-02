/*
 * SPDX-FileCopyrightText: 2017 by Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2021 Arjen Hiemstra <ahiemstra@heimr.nl>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "basictheme_p.h"

#include <QCoreApplication>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QPalette>
#include <QStandardPaths>
#include <QTimer>

#include <KColorScheme>
#include <KConfigGroup>
#include <KConfigWatcher>
#include <KSharedConfig>

#include "libs/style.h"
#include "imagecolors.h"
#include "colorutils.h"

namespace MauiKit
{
BasicThemeDefinition::BasicThemeDefinition(QObject *parent)
    : QObject(parent)
    ,m_imgColors(new ImageColors(this))
{
    auto style = Style::instance();
    m_configWatcher = KConfigWatcher::create(KSharedConfig::openConfig());
    connect(m_configWatcher.data(), &KConfigWatcher::configChanged, this, [this, style](const KConfigGroup &group)
    {
        const QString name = group.name();
        if (style->styleType() != Style::StyleType::Auto
            || (!name.startsWith(QStringLiteral("Colors:"))
                && !name.startsWith(QStringLiteral("ColorEffects:"))
                && name != QStringLiteral("General")
                && name != QStringLiteral("KDE")))
            return;

        setSystemPaletteColors();
        Q_EMIT changed();
    });

    // Palette changes must also work when the platform theme keeps a stale QPalette.
    const QString configDirectory = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString globalsPath = configDirectory + QStringLiteral("/kdeglobals");
    auto *paletteWatcher = new QFileSystemWatcher(this);
    auto *paletteReloadTimer = new QTimer(this);
    paletteReloadTimer->setSingleShot(true);
    paletteReloadTimer->setInterval(150);
    const auto schedulePaletteReload = [paletteReloadTimer] { paletteReloadTimer->start(); };
    connect(paletteWatcher, &QFileSystemWatcher::fileChanged, paletteReloadTimer, schedulePaletteReload);
    connect(paletteWatcher, &QFileSystemWatcher::directoryChanged, paletteReloadTimer, [paletteWatcher, paletteReloadTimer, globalsPath] {
        if (QFile::exists(globalsPath) && !paletteWatcher->files().contains(globalsPath))
            paletteReloadTimer->start();
    });
    connect(paletteReloadTimer, &QTimer::timeout, this, [this, style, paletteWatcher, globalsPath] {
        // Atomic replacement removes the old file watch.
        if (QFile::exists(globalsPath) && !paletteWatcher->files().contains(globalsPath))
            paletteWatcher->addPath(globalsPath);
        if (style->styleType() == Style::StyleType::Auto) {
            setSystemPaletteColors();
            Q_EMIT changed();
        }
    });
    if (QFileInfo(configDirectory).isDir())
        paletteWatcher->addPath(configDirectory);
    if (QFile::exists(globalsPath))
        paletteWatcher->addPath(globalsPath);

    connect(style, &Style::styleTypeChanged, this, [this, style](Style::StyleType type)
            {
                switch(type)
                {
                case Style::StyleType::Light:
                {
                    setLightColors();
                    break;
                }
                case Style::StyleType::Dark:
                {
                    setDarkColors();
                    break;
                }
                case Style::StyleType::TrueBlack:
                {
                    setTrueBlackColors();
                    break;
                }
                case Style::StyleType::Inverted:
                {
                    setTrueBlackColors(true);
                    break;
                }
                case Style::StyleType::Adaptive:
                {
                    m_imgColors->setSource(style->adaptiveColorSchemeSource());
                    break;
                }
                case Style::StyleType::Auto:
                default:
                {
                    setSystemPaletteColors();
                    break;
                }
                }

                Q_EMIT this->changed();
            });

    connect(style, &Style::accentColorChanged, this, [this, style](QColor)
            {
                switch(style->styleType())
                {
                case Style::StyleType::Light:
                {
                    setLightColors();
                    break;
                }
                case Style::StyleType::Dark:
                {
                    setDarkColors();
                    break;
                }
                case Style::StyleType::TrueBlack:
                case Style::StyleType::Inverted:
                case Style::StyleType::Auto:
                case Style::StyleType::Adaptive:
                default:
                {
                    break;
                }
                }

                Q_EMIT this->changed();
            });

    connect(style, &Style::adaptiveColorSchemeSourceChanged, this, [this, style](QVariant source)
            {
                if(style->styleType() == Style::StyleType::Adaptive)
                {
                    m_imgColors->setSource(source);
                }
            });

    connect(m_imgColors, &ImageColors::paletteChanged, this, [this, style]()
            {
                switch (style->styleType())
                {
                case Style::StyleType::Light:
                    setLightColors();
                    break;
                case Style::StyleType::Dark:
                    setDarkColors();
                    break;
                case Style::StyleType::TrueBlack:
                    setTrueBlackColors();
                    break;
                case Style::StyleType::Inverted:
                    setTrueBlackColors(true);
                    break;
                case Style::StyleType::Adaptive:
                    setAdaptiveColors();
                    break;
                case Style::StyleType::Auto:
                default:
                    setSystemPaletteColors();
                    break;
                }
                Q_EMIT this->changed();
            });

    if (qGuiApp) {
        qGuiApp->installEventFilter(this);
    }

    switch(style->styleType())
    {
    case Style::StyleType::Light:
    {
        setLightColors();
        break;
    }
    case Style::StyleType::Dark:
    {
        setDarkColors();
        break;
    }
    case Style::StyleType::Adaptive:
    {
        m_imgColors->setSource(style->adaptiveColorSchemeSource());
        break;
    }
    case Style::StyleType::TrueBlack:
    {
        setTrueBlackColors();
        break;
    }
    case Style::StyleType::Inverted:
    {
        setTrueBlackColors(true);
        break;
    }
    case Style::StyleType::Auto:
    default:
    {
        setSystemPaletteColors();
        break;
    }
    }
}

bool BasicThemeDefinition::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == qGuiApp && event->type() == QEvent::ApplicationPaletteChange) {
        auto style = Style::instance();
        if (style->styleType() == Style::StyleType::Auto) {
            setSystemPaletteColors();
            Q_EMIT changed();
        }
    }

    return QObject::eventFilter(watched, event);
}

void BasicThemeDefinition::setSystemPaletteColors()
{
    const QString colorSchemePath = QCoreApplication::instance()->property("KDE_COLOR_SCHEME_PATH").toString();
    const KSharedConfigPtr config = colorSchemePath.isEmpty()
        ? KSharedConfig::openConfig()
        : KSharedConfig::openConfig(colorSchemePath);
    config->reparseConfiguration();
    const QPalette palette = KConfigGroup(config, QStringLiteral("Colors:Window")).exists()
        ? KColorScheme::createApplicationPalette(config)
        : QGuiApplication::palette();
    const KColorScheme header(QPalette::Active, KColorScheme::Header, config);

    textColor = palette.color(QPalette::ColorRole::WindowText);
    disabledTextColor = palette.color(QPalette::ColorRole::PlaceholderText);

    highlightColor = palette.color(QPalette::ColorRole::Highlight);
    highlightedTextColor = palette.color(QPalette::ColorRole::HighlightedText);

    backgroundColor = palette.color(QPalette::ColorRole::Window);

    ColorUtils cu;
    const auto isDark = cu.brightnessForColor(backgroundColor) == ColorUtils::Dark;

    activeBackgroundColor = highlightColor;
    alternateBackgroundColor = isDark ? palette.color(QPalette::ColorRole::AlternateBase).lighter(104) : palette.color(QPalette::ColorRole::AlternateBase).darker(104);

    hoverColor = palette.color(isDark ? QPalette::ColorRole::Midlight : QPalette::ColorRole::Mid);
    focusColor = highlightColor;

    activeTextColor = highlightColor;

    buttonTextColor = palette.color(QPalette::ColorRole::ButtonText);
    buttonBackgroundColor = palette.color(QPalette::ColorRole::Button);
    buttonAlternateBackgroundColor = isDark ? buttonBackgroundColor.lighter(104) : buttonBackgroundColor.darker(104);
    buttonHoverColor = palette.color(isDark ? QPalette::ColorRole::Midlight : QPalette::ColorRole::Mid);
    buttonFocusColor = highlightColor;

    viewTextColor = palette.color(QPalette::ColorRole::Text);
    viewBackgroundColor = palette.color(QPalette::ColorRole::Base);
    viewAlternateBackgroundColor = isDark ? viewBackgroundColor.lighter(104) : viewBackgroundColor.darker(104);
    viewHoverColor = palette.color(isDark ? QPalette::ColorRole::Midlight : QPalette::ColorRole::Mid);
    viewFocusColor = highlightColor;

    selectionTextColor = palette.color(QPalette::ColorRole::HighlightedText);
    selectionBackgroundColor = highlightColor;
    selectionAlternateBackgroundColor = isDark ? highlightColor.lighter() : highlightColor.darker();
    selectionHoverColor = isDark ? highlightColor.darker() : highlightColor.lighter();
    selectionFocusColor = highlightColor;

    headerTextColor = header.foreground().color();
    headerBackgroundColor = header.background().color();
    headerAlternateBackgroundColor = header.background(KColorScheme::AlternateBackground).color();
    headerHoverColor = header.decoration(KColorScheme::HoverColor).color();
    headerFocusColor = header.decoration(KColorScheme::HoverColor).color();


    complementaryTextColor = palette.color(QPalette::ColorRole::BrightText);
    complementaryBackgroundColor = palette.color(QPalette::ColorRole::Shadow);
    complementaryAlternateBackgroundColor = palette.color(QPalette::ColorRole::Dark);
    complementaryHoverColor = palette.color(QPalette::ColorRole::Mid);
    complementaryFocusColor = highlightColor;

    linkColor = palette.color(QPalette::ColorRole::Link);
    linkBackgroundColor =  palette.color(QPalette::ColorRole::Light);
    visitedLinkColor =  palette.color(QPalette::ColorRole::LinkVisited);
    visitedLinkBackgroundColor =  palette.color(QPalette::ColorRole::Light);

    negativeTextColor = isDark ? QColor{"#dac7cb"} : QColor{"#B42333"};
    negativeBackgroundColor = QColor{"#DA4453"};
    neutralTextColor = QColor{"#fafafa"};
    neutralBackgroundColor = QColor{"#F67400"};
    positiveTextColor = QColor{"#fafafa"};
    positiveBackgroundColor = QColor{"#27AE60"};

    tooltipTextColor = QColor{"#fafafa"};
    tooltipBackgroundColor = QColor{"#333"};
    tooltipAlternateBackgroundColor = tooltipBackgroundColor.darker();
    tooltipHoverColor = QColor{"#000"};
    tooltipFocusColor = QColor{"#000"};
}

void BasicThemeDefinition::setTrueBlackColors( bool inverted )
{
    QColor color1{"#ffffff"};
    QColor color2{"#000000"};

    textColor = inverted ? color2 : color1;
    disabledTextColor = textColor;

    highlightColor = inverted ? color2 : color1;
    highlightedTextColor = inverted ? color1 : color2;

    backgroundColor = inverted ? color1 : color2;
    activeBackgroundColor = highlightColor;
    alternateBackgroundColor = backgroundColor;
    hoverColor = backgroundColor;
    focusColor = highlightColor;

    activeTextColor = highlightColor;

    buttonTextColor = textColor;
    buttonBackgroundColor = backgroundColor;
    buttonAlternateBackgroundColor = buttonBackgroundColor;
    buttonHoverColor = buttonBackgroundColor;
    buttonFocusColor = buttonBackgroundColor;

    viewTextColor = textColor;
    viewBackgroundColor = backgroundColor;
    viewAlternateBackgroundColor = viewBackgroundColor;
    viewHoverColor = viewBackgroundColor;
    viewFocusColor = highlightColor;

    selectionTextColor = highlightedTextColor;
    selectionBackgroundColor = highlightColor;
    selectionAlternateBackgroundColor = selectionBackgroundColor;
    selectionHoverColor = selectionBackgroundColor;
    selectionFocusColor = highlightColor;

    complementaryTextColor = highlightedTextColor;
    complementaryBackgroundColor = highlightColor;
    complementaryAlternateBackgroundColor = complementaryBackgroundColor;
    complementaryHoverColor = complementaryBackgroundColor;
    complementaryFocusColor = highlightColor;

    headerTextColor = textColor;
    headerBackgroundColor = backgroundColor;
    headerAlternateBackgroundColor = headerBackgroundColor;
    headerHoverColor = headerBackgroundColor;
    headerFocusColor = highlightColor;

    linkColor = QColor{"#21b9ff"};
    linkBackgroundColor = QColor{"#21b9ff"};
    visitedLinkColor = QColor{"#ff17d4"};
    visitedLinkBackgroundColor = QColor{"#ff17d4"};

    negativeTextColor = QColor{"#DA4453"};
    negativeBackgroundColor = backgroundColor;
    neutralTextColor = QColor{"#F67400"};
    neutralBackgroundColor = backgroundColor;
    positiveTextColor = QColor{"#27AE60"};
    positiveBackgroundColor = backgroundColor;

    tooltipTextColor = textColor;
    tooltipBackgroundColor = backgroundColor;
    tooltipAlternateBackgroundColor = tooltipBackgroundColor;
    tooltipHoverColor = tooltipBackgroundColor;
    tooltipFocusColor = tooltipBackgroundColor;
}

void BasicThemeDefinition::setDarkColors()
{
    ColorUtils cu;

    textColor = DarkColor::textColor;
    disabledTextColor = DarkColor::disabledTextColor;

    highlightColor = Style::instance()->accentColor();
    const auto isDark = cu.brightnessForColor(highlightColor) == ColorUtils::Dark;

    highlightedTextColor = isDark ? QColor{"#eff0f1"} : QColor{"#232323"};

    backgroundColor = cu.tintWithAlpha(DarkColor::backgroundColor, highlightColor, 0.02);
    activeBackgroundColor = highlightColor;
    alternateBackgroundColor = cu.tintWithAlpha(DarkColor::alternateBackgroundColor, highlightColor, 0.02);
    hoverColor = cu.tintWithAlpha(DarkColor::hoverColor, highlightColor, 0.02);
    focusColor = highlightColor;

    activeTextColor = highlightColor;

    buttonTextColor = textColor;
    buttonBackgroundColor = cu.tintWithAlpha(DarkColor::buttonBackgroundColor, highlightColor, 0.02);
    buttonAlternateBackgroundColor = cu.tintWithAlpha(DarkColor::buttonAlternateBackgroundColor, highlightColor, 0.02);
    buttonHoverColor =  cu.tintWithAlpha(DarkColor::buttonHoverColor, highlightColor, 0.02);
    buttonFocusColor = highlightColor;

    viewTextColor = textColor;
    viewBackgroundColor = cu.tintWithAlpha(DarkColor::viewBackgroundColor, highlightColor, 0.02);
    viewAlternateBackgroundColor = cu.tintWithAlpha(DarkColor::viewAlternateBackgroundColor, highlightColor, 0.02);
    viewHoverColor =  cu.tintWithAlpha(DarkColor::viewHoverColor, highlightColor, 0.02);
    viewFocusColor = highlightColor;

    selectionTextColor = QColor{"#fcfcfc"};
    selectionBackgroundColor = highlightColor;
    selectionAlternateBackgroundColor = selectionBackgroundColor.darker();
    selectionHoverColor = selectionBackgroundColor.lighter();
    selectionFocusColor = highlightColor;

    complementaryTextColor = QColor{"#eff0f1"};
    complementaryBackgroundColor = cu.tintWithAlpha(QColor{"#31363b"}, highlightColor, 0.03);
    complementaryAlternateBackgroundColor = complementaryBackgroundColor.darker();
    complementaryHoverColor = complementaryBackgroundColor.lighter();
    complementaryFocusColor = highlightColor;

    headerTextColor = textColor;
    headerBackgroundColor =  cu.tintWithAlpha(DarkColor::headerBackgroundColor, highlightColor, 0.04);
    headerAlternateBackgroundColor = cu.tintWithAlpha(DarkColor::headerAlternateBackgroundColor, highlightColor, 0.02);
    headerHoverColor = DarkColor::hoverColor;
    headerFocusColor = highlightColor;

    linkColor = QColor{"#21b9ff"};
    linkBackgroundColor = QColor{"#21b9ff"};
    visitedLinkColor = QColor{"#ff17d4"};
    visitedLinkBackgroundColor = QColor{"#ff17d4"};

    negativeTextColor = QColor{"#fafafa"};
    negativeBackgroundColor = QColor{"#DA4453"};
    neutralTextColor = QColor{"#fafafa"};
    neutralBackgroundColor = QColor{"#F67400"};
    positiveTextColor = QColor{"#fafafa"};
    positiveBackgroundColor = QColor{"#27AE60"};

    tooltipTextColor = QColor{"#fafafa"};
    tooltipBackgroundColor = QColor{"#333"};
    tooltipAlternateBackgroundColor = tooltipBackgroundColor.darker();
    tooltipHoverColor = QColor{"#000"};
    tooltipFocusColor = QColor{"#000"};
}

void BasicThemeDefinition::setLightColors()
{
    ColorUtils cu;

    textColor = LightColor::textColor;
    disabledTextColor = LightColor::disabledTextColor;

    highlightColor = Style::instance()->accentColor();
    //         backgroundColor = QColor{"#efefef"};
    const auto isDark = cu.brightnessForColor(highlightColor) == ColorUtils::Dark;
    highlightedTextColor = isDark ? QColor{"#eff0f1"} : QColor{"#232323"};

    backgroundColor = cu.tintWithAlpha(LightColor::backgroundColor, highlightColor, 0.02);
    activeBackgroundColor = highlightColor;
    alternateBackgroundColor = cu.tintWithAlpha(LightColor::alternateBackgroundColor, highlightColor, 0.02);

    hoverColor = LightColor::hoverColor;
    focusColor = highlightColor;

    activeTextColor = highlightColor;

    buttonTextColor = textColor;
    buttonBackgroundColor = cu.tintWithAlpha(LightColor::buttonBackgroundColor, highlightColor, 0.03);
    buttonAlternateBackgroundColor = LightColor::buttonAlternateBackgroundColor;
    buttonHoverColor = cu.tintWithAlpha(LightColor::buttonHoverColor, highlightColor, 0.02);
    buttonFocusColor = highlightColor;

    viewTextColor = QColor{"#333333"};
    viewBackgroundColor = cu.tintWithAlpha(LightColor::viewBackgroundColor, highlightColor, 0.02);
    viewAlternateBackgroundColor =cu.tintWithAlpha(LightColor::viewAlternateBackgroundColor, highlightColor, 0.02);
    viewHoverColor = cu.tintWithAlpha(LightColor::viewHoverColor, highlightColor, 0.02);
    viewFocusColor = highlightColor;

    selectionTextColor = QColor{"#eff0f1"};
    selectionBackgroundColor = highlightColor;
    selectionAlternateBackgroundColor = selectionBackgroundColor.darker(120);
    selectionHoverColor = selectionBackgroundColor.lighter(120);
    selectionFocusColor = highlightColor;

    complementaryTextColor = QColor{"#eff0f1"};
    complementaryBackgroundColor = cu.tintWithAlpha(QColor{"#31363b"}, highlightColor, 0.03);
    complementaryAlternateBackgroundColor = complementaryBackgroundColor.darker(120);
    complementaryHoverColor = complementaryBackgroundColor.lighter(120);
    complementaryFocusColor = highlightColor;

    headerTextColor = textColor;
    headerBackgroundColor = cu.tintWithAlpha(LightColor::headerBackgroundColor, highlightColor, 0.04);
    headerAlternateBackgroundColor = cu.tintWithAlpha(LightColor::headerAlternateBackgroundColor, highlightColor, 0.02);
    headerHoverColor = LightColor::hoverColor;
    headerFocusColor = highlightColor;

    linkColor = QColor{"#21b9ff"};
    linkBackgroundColor = QColor{"#21b9ff"};
    visitedLinkColor = QColor{"#ff17d4"};
    visitedLinkBackgroundColor = QColor{"#ff17d4"};

    negativeTextColor = QColor{"#fafafa"};
    negativeBackgroundColor = QColor{"#DA4453"};
    neutralTextColor = QColor{"#fafafa"};
    neutralBackgroundColor = QColor{"#F67400"};
    positiveTextColor = QColor{"#fafafa"};
    positiveBackgroundColor = QColor{"#27AE60"};

    tooltipTextColor = QColor{"#fafafa"};
    tooltipBackgroundColor = QColor{"#333"};
    tooltipAlternateBackgroundColor = tooltipBackgroundColor.darker();
    tooltipHoverColor = QColor{"#000"};
    tooltipFocusColor = QColor{"#000"};
}

void BasicThemeDefinition::setAdaptiveColors()
{
    const auto palette = AdaptivePalette::fromImageData(m_imgColors->imageData());
    if (palette.valid == false)
    {
        setSystemPaletteColors();
        return;
    }

    textColor = palette.textColor;
    disabledTextColor = palette.disabledTextColor;
    highlightColor = palette.highlightColor;
    highlightedTextColor = palette.highlightedTextColor;
    backgroundColor = palette.backgroundColor;
    alternateBackgroundColor = palette.alternateBackgroundColor;
    focusColor = palette.focusColor;
    hoverColor = palette.hoverColor;
    activeTextColor = palette.activeTextColor;
    activeBackgroundColor = palette.activeBackgroundColor;
    linkColor = palette.linkColor;
    linkBackgroundColor = palette.linkBackgroundColor;
    visitedLinkColor = palette.visitedLinkColor;
    visitedLinkBackgroundColor = palette.visitedLinkBackgroundColor;
    negativeTextColor = palette.negativeTextColor;
    negativeBackgroundColor = palette.negativeBackgroundColor;
    neutralTextColor = palette.neutralTextColor;
    neutralBackgroundColor = palette.neutralBackgroundColor;
    positiveTextColor = palette.positiveTextColor;
    positiveBackgroundColor = palette.positiveBackgroundColor;

    buttonTextColor = palette.buttonTextColor;
    buttonBackgroundColor = palette.buttonBackgroundColor;
    buttonAlternateBackgroundColor = palette.buttonAlternateBackgroundColor;
    buttonHoverColor = palette.buttonHoverColor;
    buttonFocusColor = palette.buttonFocusColor;

    viewTextColor = palette.viewTextColor;
    viewBackgroundColor = palette.viewBackgroundColor;
    viewAlternateBackgroundColor = palette.viewAlternateBackgroundColor;
    viewHoverColor = palette.viewHoverColor;
    viewFocusColor = palette.viewFocusColor;

    selectionTextColor = palette.selectionTextColor;
    selectionBackgroundColor = palette.selectionBackgroundColor;
    selectionAlternateBackgroundColor = palette.selectionAlternateBackgroundColor;
    selectionHoverColor = palette.selectionHoverColor;
    selectionFocusColor = palette.selectionFocusColor;

    tooltipTextColor = palette.tooltipTextColor;
    tooltipBackgroundColor = palette.tooltipBackgroundColor;
    tooltipAlternateBackgroundColor = palette.tooltipAlternateBackgroundColor;
    tooltipHoverColor = palette.tooltipHoverColor;
    tooltipFocusColor = palette.tooltipFocusColor;

    complementaryTextColor = palette.complementaryTextColor;
    complementaryBackgroundColor = palette.complementaryBackgroundColor;
    complementaryAlternateBackgroundColor = palette.complementaryAlternateBackgroundColor;
    complementaryHoverColor = palette.complementaryHoverColor;
    complementaryFocusColor = palette.complementaryFocusColor;

    headerTextColor = palette.headerTextColor;
    headerBackgroundColor = palette.headerBackgroundColor;
    headerAlternateBackgroundColor = palette.headerAlternateBackgroundColor;
    headerHoverColor = palette.headerHoverColor;
    headerFocusColor = palette.headerFocusColor;
}

void BasicThemeDefinition::syncToQml(Platform::PlatformTheme *object)
{
    auto item = qobject_cast<QQuickItem *>(object->parent());
    if (item && qmlAttachedPropertiesObject<Platform::PlatformTheme>(item, false) == object) {
        Q_EMIT sync(item);
    }
}

BasicThemeInstance::BasicThemeInstance(QObject *parent)
    : QObject(parent)
{
}

BasicThemeDefinition &BasicThemeInstance::themeDefinition()
{
    if (m_themeDefinition) {
        return *m_themeDefinition;
    }

    m_themeDefinition = std::make_unique<BasicThemeDefinition>();

    connect(m_themeDefinition.get(), &BasicThemeDefinition::changed, this, &BasicThemeInstance::onDefinitionChanged);

    return *m_themeDefinition;
}

void BasicThemeInstance::onDefinitionChanged()
{
    for (auto watcher : std::as_const(watchers))
    {
        watcher->sync();
    }
}

Q_GLOBAL_STATIC(BasicThemeInstance, basicThemeInstance)

BasicTheme::BasicTheme(QObject *parent)
    : PlatformTheme(parent)
{
    basicThemeInstance()->watchers.append(this);
    sync();
}

BasicTheme::~BasicTheme()
{
    basicThemeInstance()->watchers.removeOne(this);
}

void BasicTheme::sync()
{
    auto &definition = basicThemeInstance()->themeDefinition();

    // Batch the setters below: each one opens its own change tracker, so without an outer
    // one this item emitted colorsChanged once per colour (up to 25 times per sync).
    Platform::PlatformThemeChangeTracker tracker{this};

    switch (colorSet())
    {
    case BasicTheme::Button:
        setTextColor(tint(definition.buttonTextColor));
        setBackgroundColor(tint(definition.buttonBackgroundColor));
        setAlternateBackgroundColor(tint(definition.buttonAlternateBackgroundColor));
        setHoverColor(tint(definition.buttonHoverColor));
        setFocusColor(tint(definition.buttonFocusColor));
        break;
    case BasicTheme::View:
        setTextColor(tint(definition.viewTextColor));
        setBackgroundColor(tint(definition.viewBackgroundColor));
        setAlternateBackgroundColor(tint(definition.viewAlternateBackgroundColor));
        setHoverColor(tint(definition.viewHoverColor));
        setFocusColor(tint(definition.viewFocusColor));
        break;
    case BasicTheme::Selection:
        setTextColor(tint(definition.selectionTextColor));
        setBackgroundColor(tint(definition.selectionBackgroundColor));
        setAlternateBackgroundColor(tint(definition.selectionAlternateBackgroundColor));
        setHoverColor(tint(definition.selectionHoverColor));
        setFocusColor(tint(definition.selectionFocusColor));
        break;
    case BasicTheme::Tooltip:
        setTextColor(tint(definition.tooltipTextColor));
        setBackgroundColor(tint(definition.tooltipBackgroundColor));
        setAlternateBackgroundColor(tint(definition.tooltipAlternateBackgroundColor));
        setHoverColor(tint(definition.tooltipHoverColor));
        setFocusColor(tint(definition.tooltipFocusColor));
        break;
    case BasicTheme::Complementary:
        setTextColor(tint(definition.complementaryTextColor));
        setBackgroundColor(tint(definition.complementaryBackgroundColor));
        setAlternateBackgroundColor(tint(definition.complementaryAlternateBackgroundColor));
        setHoverColor(tint(definition.complementaryHoverColor));
        setFocusColor(tint(definition.complementaryFocusColor));
        break;
    case BasicTheme::Header:
        setTextColor(tint(definition.headerTextColor));
        setBackgroundColor(tint(definition.headerBackgroundColor));
        setAlternateBackgroundColor(tint(definition.headerAlternateBackgroundColor));
        setHoverColor(tint(definition.headerHoverColor));
        setFocusColor(tint(definition.headerFocusColor));
        break;
    case BasicTheme::Window:
    default:
        setTextColor(tint(definition.textColor));
        setBackgroundColor(tint(definition.backgroundColor));
        setAlternateBackgroundColor(tint(definition.alternateBackgroundColor));
        setHoverColor(tint(definition.hoverColor));
        setFocusColor(tint(definition.focusColor));
        break;
    }

    setDisabledTextColor(tint(definition.disabledTextColor));
    setHighlightColor(tint(definition.highlightColor));
    setHighlightedTextColor(tint(definition.highlightedTextColor));
    setActiveTextColor(tint(definition.activeTextColor));
    setActiveBackgroundColor(tint(definition.activeBackgroundColor));
    setLinkColor(tint(definition.linkColor));
    setLinkBackgroundColor(tint(definition.linkBackgroundColor));
    setVisitedLinkColor(tint(definition.visitedLinkColor));
    setVisitedLinkBackgroundColor(tint(definition.visitedLinkBackgroundColor));
    setNegativeTextColor(tint(definition.negativeTextColor));
    setNegativeBackgroundColor(tint(definition.negativeBackgroundColor));
    setNeutralTextColor(tint(definition.neutralTextColor));
    setNeutralBackgroundColor(tint(definition.neutralBackgroundColor));
    setPositiveTextColor(tint(definition.positiveTextColor));
    setPositiveBackgroundColor(tint(definition.positiveBackgroundColor));
}

bool BasicTheme::event(QEvent *event)
{
    if (event->type() == Platform::PlatformThemeEvents::DataChangedEvent::type) {
        sync();
    }

    if (event->type() == Platform::PlatformThemeEvents::ColorSetChangedEvent::type) {
        sync();
    }

           // if (event->type() == PlatformThemeEvents::StyleTypeChangedEvent::type) {
           //     sync();
           // }

    if (event->type() == Platform::PlatformThemeEvents::ColorGroupChangedEvent::type) {
        sync();
    }

    if (event->type() == Platform::PlatformThemeEvents::ColorChangedEvent::type) {
        basicThemeInstance()->themeDefinition().syncToQml(this);
    }

    if (event->type() == Platform::PlatformThemeEvents::FontChangedEvent::type) {
        basicThemeInstance()->themeDefinition().syncToQml(this);
    }

    return PlatformTheme::event(event);
}

QColor BasicTheme::tint(const QColor &color)
{
    switch (colorGroup()) {
    case PlatformTheme::Inactive:
        return QColor::fromHsvF(color.hueF(), color.saturationF() * 0.5, color.valueF());
    case PlatformTheme::Disabled:
        return QColor::fromHsvF(color.hueF(), color.saturationF() * 0.5, color.valueF() * 0.8);
    default:
        return color;
    }
}
}
