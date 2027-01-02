import QtQuick
import QtQml

import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Effects

import org.mauikit.controls as Maui

/**
 *  @brief Container to organize items as a tab view.
 *
 *  <a href="https://doc.qt.io/qt-6/qml-qtquick-controls-pane.html">This controls inherits from QQC2 Pane, to checkout its inherited properties refer to the Qt Docs.</a>
 *
 *  The TabView organizes its children into different tabs - a tab for each child.
 *  There are two ways for adding tabs to this view. The first one and easier is to declare the items as children. This will create a tab for each declared child item.
 *  @see content
 *
 *  @code
 * TabView
 * {
 *    Rectangle
 *    {
 *        Controls.title: "Tab1"
 *        Controls.iconName: "folder"
 *        color: "blue"
 *    }
 *
 *    Rectangle
 *    {
 *        Controls.title: "Tab2"
 *        Controls.iconName: "folder"
 *        color: "yellow"
 *    }
 * }
 *  @endcode
 *
 *  The second way to create tabs dynamically by adding new items using the control functions.
 *  @see addTab
 *
 *    @code
 * TabView
 * {
 *    id: _tabView
 *    tabBar.leftContent: Button
 *    {
 *        text: "Add Tab"
 *        onClicked:
 *        {
 *            _tabView.addTab(_component)
 *        }
 *    }
 *
 *    Component
 *    {
 *        id: _component
 *        Rectangle
 *        {
 *            Controls.title: "Tab1"
 *            Controls.iconName: "folder"
 *            color: "blue"
 *        }
 *    }
 * }
 *  @endcode
 *
 *  @section structure Structure
 *
 *  @note If you use this as the application window main control, remember you can use the attached Controls.showCSD property to display the window control buttons.
 *  @code
 * TabView
 * {
 *    Controls.showCSD : true
 * }
 *  @endcode
 *
 *  The TabView has two main sections, [1] the main contents area and [2] the tab bar, where the tab buttons - representing all the tab views - are listed.
 *
 *  The tab bar listing has two "modes": one designed to fit desktop computers as a horizontal set of tab buttons; and the other one - more mobile friendly - as a grid overview of miniatures of the tab-views. Both modes can be toggle by using the mobile property.
 *  @see mobile
 *
 *  The main tab bar - usually in the top section - can be moved to the bottom area, for better reachability.
 *  @see altTabBar
 *
 *  The tab bar component is exposed via an alias, and items can be added to it - to the left or right side, using the leftContent or rightContent properties. This tab bar is handled by a MauiKit TabBar.
 *  @see tabBar
 *  @see TabBar
 *
 *  @image html TabView/tabviews.png "TabView different states/sections. Further down the regular tab view with a tab bar on top, in the middle the tab view overview mode, and in the front the mobile mode with a single tab - other tab buttons can be flicked."
 *
 *  @subsection finder Finder
 *  The TabView has an integrated dialog to quickly perform searchers for an tab.
 *
 *  @section notes Notes
 *
 *  @subsection tabinfo Tabs Info
 *  To add information, such as title, icon, etc, to the views, there is the `Controls` metadata attached property.
 *  Some of the available properties are:
 *  - Controls.title
 *  - Controls.toolTipText
 *  - Controls.color
 *  - Controls.iconName
 *  @see Controls
 *
 *  @subsection menus Menus
 *  It is possible to add actions to the the tab contextual menus.
 *  @see menuActions
 *
 *  @subsection customize Custom Tab Button
 *  It is possible to set a different tab button for the tab bar. This will allow you to have more control about how the tab button is presented. To make it easier to integrate there is a control template that can be use as a base TabViewButton - different from TabButton.
 *  @see tabViewButton
 *  @see TabViewButton
 *
 *  @note If you plan to change the tab button, consider using TabViewButton as a base, since it already has many of the needed things by the TabView to be integrated smoothly.
 *
 *  @subsection functionality Functionality
 *
 *  By default when clicking/tapping on the current tab button, the overview of tabs miniatures will be opened. The overview can also be oped using the corresponding function.
 *  @see openOverview
 *  @see closeOverview
 *
 *  <a href="https://invent.kde.org/maui/mauikit/-/blob/qt6-2/examples/TabView.qml">You can find a more complete example at this link.</a>
 *
 */
Pane
{
    id: control

    focus: false
    focusPolicy: Qt.StrongFocus
    /**
     * @brief Each one of the items declared as the children of this component will become a tab view.
     * @property list<QtObject> TabView::content
     */
    default property alias content: _listView.contentData

    /**
         * @brief  An alias to the model of the container.
         * @property model TabView::contentModel
         */
    readonly property alias contentModel: _listView.contentModel

    /**
         * @brief Current index number of the current tab in the view port.
         * @property int TabView::currentIndex
         */
    property alias currentIndex: _listView.currentIndex

    /**
         * @brief The current item/tab view in focus.
         * @property Item TabView::currentItem
         */
    readonly property alias currentItem: _listView.currentItem

    /**
         * @brief The total amount of views in this container.
         * @property int TabView::count
         */
    readonly property alias count: _listView.count

    /**
         * @brief An alias to a place holder text handled by a MauiKit Holder control. This is useful to display messages when there is not tab views in this container. To see how to set the message, icon and actions to it checkout the Holder documentation.
         * @see holder
         * @property Holder TabView::holder
         */
    property alias holder : _holder

    /**
         * @brief Whether the layout of the tab bar should be in mobile or desktop mode. In mobile mode there is only one tab button in the tab bar view port, other tab button can be navigated by using the touch swipe gesture. In mobile mode the main method to switch between tab views is using the overview.
         * @see structure
         */
    property bool mobile : control.width <= Maui.Style.units.gridUnit * 30

    /**
         * @brief Whether the tab bar hosting the tab buttons, should go in the bottom section or not. Moving it to the bottom section is a good idea for reachability in hand-held devices, such a phones. You can check if the current platform is a mobile one using the Handy attached property `Handy.isMobile`
         * @see Handy
         *
         */
    property bool altTabBar : false

    /**
      *@brief Margins around the tabbar
      */
    property alias tabBarMargins: _tabBar.margins

    /**
         * @brief Whether the view will support swipe gestures for switching between tab views.
         */
    property bool interactive: Maui.Handy.isTouch || Maui.Handy.hasTransientTouchInput

    /**
         * @brief Checks if the overview mode is open.
         */
    readonly property bool overviewMode :  _stackView.depth === 2

    property bool overviewSearchActionsVisible: true

    /**
         * @brief An alias to the tab bar element. This is exposed so any other items can be placed on the right or left sections of it, or to fine tweak its public properties.
         * @see TabBar
         * @property TabBar TabView::tabBar
         */
    property alias tabBar: _tabBar

    /**
         * @brief An alias to the contextual menu for the tab buttons. This has a child property named index, which refers to the index number of the tab for which the contextual menu was opened.
         * @see ContextualMenu
         * @property ContextualMenu TabView::menu
         */
    property alias menu :_menu

    /**
         * @brief A set of actions can be added to the tab button contextual menu.
         * @code
         * TabView
         * {
         *  id: _tabView
         *  menuActions: Action
         *  {
         *      text: "Detach Tab"
         *      onTriggered:
         *      {
         *          console.log("Detach tab at index, ", _tabView.menu.index)
         *      }
         *  }
         * }
         * @endcode
         */
    property list<Action> menuActions

    /**
         * @brief Whether the built-in "Open" and "Close" entries should be shown
         * in the tab contextual menu.
         */
    property bool showDefaultMenuEntries: true

    /**
         * @brief The component to be used as the tab button in the tab bar. This can be changed to any other item, but it is recommend it to use TabViewButton as the base of the new custom control for the better integration.
         * @see TabViewButton
         */
    property Component tabViewButton :  _tabButtonComponent

    onWidthChanged: _tabBar.positionViewAtIndex(control.currentIndex)
    onCurrentIndexChanged: _tabBar.positionViewAtIndex(control.currentIndex)
    onCountChanged: syncTabBarModel()
    onTabViewButtonChanged:
    {
        if (_tabBarModel)
        {
            _tabBarModel.clear()
            syncTabBarModel()
        }
    }

    function syncTabBarModel()
    {
        if (!_tabBarModel)
            return

        while (_tabBarModel.count < control.count)
            _tabBarModel.append({ placeholder: true })

        while (_tabBarModel.count > control.count)
            _tabBarModel.remove(_tabBarModel.count - 1)
    }

    Component.onCompleted: syncTabBarModel()

    spacing: 0
    padding: 0

    Component
    {
        id: _tabButtonComponent

        Maui.TabViewButton
        {
            id: _tabButton
            tabView: control
            closeButtonVisible: !control.mobile
            onClicked:
            {
                if(_tabButton.mindex === control.currentIndex && control.count > 1)
                {
                    control.openOverview()
                    return
                }

                _listView.setCurrentIndex(_tabButton.mindex)
                _listView.itemAt(_tabButton.mindex).forceActiveFocus()
            }

            onRightClicked:
            {
                openTabMenu(_tabButton.mindex)
            }

            onCloseClicked:
            {
                control.closeTabClicked(_tabButton.mindex)
            }
        }
    }

    /**
         * @brief Emitted when the new-tab button has been clicked. This is the same as catching the signal from the TabBar element itself, using the exposed alias property.
         * @see tabBar
         */
    signal newTabClicked()

    /**
         * @brief Emitted when the close button has been clicked on a tab button, or tab miniature in the overview. This signal sends the index of the tab. To correctly close the tab and release the resources, use the function `closeTab()`.
         * @param The index of the tab requested to be closed.
         * @see closeTab
         */
    signal closeTabClicked(int index)

    Keys.enabled: true
    Keys.onPressed: (event) =>
                    {
                        if ((event.key === Qt.Key_Y)
                                && (event.modifiers === (Qt.ControlModifier | Qt.AltModifier | Qt.ShiftModifier)))
                        {
                            control.findTab()
                            event.accepted = true
                            return
                        }

                        if(event.key === Qt.Key_Escape && control.overviewMode)
                        {
                            control.closeOverview()
                            event.accepted = true
                            return
                        }

                        if(event.key == Qt.Key_Return)
                        {
                            control.closeOverview()
                            _listView.setCurrentIndex(currentIndex)
                            event.accepted = true
                        }
                    }

    Maui.ContextualMenu
    {
        id: _menu
        parent: control
        property int index //tabindex
        
        MenuItem
        {
            visible: control.showDefaultMenuEntries
            height: visible ? implicitHeight : -Maui.Style.defaultSpacing
            text: i18nd("mauikit", "Open")
            icon.name: "tab-new"
            onTriggered:
            {
                _listView.setCurrentIndex(_menu.index)
                control.closeOverview()
            }
        }
        
        MenuItem
        {
            visible: control.showDefaultMenuEntries
            height: visible ? implicitHeight : -Maui.Style.defaultSpacing
            text: i18nd("mauikit", "Close")
            icon.name: "tab-close"
            onTriggered:
            {
                control.closeTabClicked(_menu.index)
            }
        }

        Repeater
        {
            model: control.menuActions
            delegate: MenuItem
            {
                action: modelData
                readonly property bool hideWhenDisabled: action && action.hideWhenDisabled === true
                visible: action ? (hideWhenDisabled ? action.enabled : true) : true
                height: visible ? implicitHeight : -Maui.Style.defaultSpacing
            }
        }

    }

    data:
    [
        ListModel
        {
            id: _tabBarModel
        },
        Loader
        {
            id: _loader
        }
    ]

    Component
    {
        id: _quickSearchComponent

        Maui.PopupPage
        {
            id: _quickSearch
            persistent: false
            headBar.visible: true

            onOpened: _quickSearchField.forceActiveFocus()

            function find(query)
            {
                for(var i = 0; i < control.count; i ++)
                {
                    var obj = _listView.contentModel.get(i)
                    if(obj.Maui.Controls.title)
                    {

                        if(String(obj.Maui.Controls.title).toLowerCase().indexOf(query.toLowerCase()) !== -1)
                        {
                            return i
                        }
                    }
                }

                return -1
            }

            Timer
            {
                id: _typingTimer
                interval: 250
                onTriggered:
                {
                    var index = _quickSearch.find(_quickSearchField.text)
                    if(index > -1)
                    {
                        _filterTabsList.currentIndex = index
                    }
                }
            }

            headBar.middleContent: Maui.TextField
            {
                id: _quickSearchField
                Layout.fillWidth: true
                Layout.maximumWidth: 500

                onTextChanged: _typingTimer.restart()

                onAccepted:
                {
                    control.setCurrentIndex(_filterTabsList.currentIndex)
                    _quickSearch.close()
                    control.forceActiveFocus()
                }

                Keys.enabled: true
                Keys.onPressed: (event) =>
                                {
                                    if((event.key === Qt.Key_Up))
                                    {
                                        _filterTabsList.flickable.decrementCurrentIndex()
                                        event.accepted = true
                                    }

                                    if((event.key === Qt.Key_Down))
                                    {
                                        _filterTabsList.flickable.incrementCurrentIndex()
                                        event.accepted = true
                                    }
                                }
            }

            stack: Maui.ListBrowser
            {
                id: _filterTabsList
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: _listView.currentIndex

                model: _listView.count

                delegate: Maui.ListDelegate
                {
                    width: ListView.view.width

                    label: _listView.contentModel.get(index).Maui.Controls.title

                    onClicked:
                    {
                        currentIndex =index
                        _listView.setCurrentIndex(index)
                        _quickSearch.close()
                    }
                }
            }
        }
    }

    component ViewTabBar : Maui.TabBar
    {
        property int margins : 0
        property int leftMargin: margins
        property int rightMargin: margins
        property int topMargin: margins
        property int bottomMargin: margins
    }

    contentItem: Item
    {
        StackView
        {
            anchors.fill: parent
            id: _stackView
            background: null

            initialItem:  Item
            {
                ViewTabBar
                {
                    id: _tabBar

                    z : _listView.z+1

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.margins: margins
                    anchors.topMargin: topMargin
                    anchors.bottomMargin: bottomMargin
                    anchors.leftMargin: leftMargin
                    anchors.rightMargin: rightMargin

                    Maui.Controls.showCSD : control.Maui.Controls.showCSD === true && position === TabBar.Header
                    Maui.Theme.colorSet: Maui.Theme.Window

                    visible: _listView.count > 1

                    interactive: control.interactive
                    showNewTabButton: !control.mobile

                    onNewTabClicked: control.newTabClicked()
                    onNewTabFocused:
                    {
                        if(control.mobile)
                        {
                            _listView.setCurrentIndex(index)
                        }
                    }

                    position: control.altTabBar ? TabBar.Footer : TabBar.Header

                    Instantiator
                    {
                        model: _tabBarModel
                        delegate: QtObject
                        {
                            property Item button: null
                            Component.onCompleted: button = control.tabViewButton.createObject(_tabBar)
                        }

                        onObjectAdded: (index, object) =>
                        {
                            if (object.button)
                                _tabBar.insertItem(index, object.button)
                        }
                        onObjectRemoved: (index, object) => _tabBar._removeAnimatedTab(object.button)
                    }

                    background: Rectangle
                    {
                        id: _tabBarBg
                        color: Maui.Theme.backgroundColor
                        radius: tabBarMargins > 0 ? Maui.Style.radiusV : 0
                        border.color: "transparent"

                        layer.enabled: _tabBarBg.radius > 0 &&  GraphicsInfo.api !== GraphicsInfo.Software
                        layer.effect: MultiEffect
                        {
                            maskEnabled: true
                            maskThresholdMin: 0.5
                            maskSpreadAtMin: 1.0
                            maskSpreadAtMax: 0.0
                            maskThresholdMax: 1.0
                            maskSource: ShaderEffectSource
                            {
                                sourceItem: Rectangle
                                {
                                    width: _tabBarBg.width
                                    height: _tabBarBg.height
                                    radius: _tabBarBg.radius
                                }
                            }
                        }
                    }

                    states: [  State
                        {
                            when: !control.altTabBar && control.tabBar.visible

                            AnchorChanges
                            {
                                target: _tabBar
                                anchors.top: parent.top
                                anchors.bottom: undefined
                            }

                            PropertyChanges
                            {
                                target: _tabBar
                                position: TabBar.Header
                            }
                        },

                        State
                        {
                            when: control.altTabBar && control.tabBar.visible

                            AnchorChanges
                            {
                                target: _tabBar
                                anchors.top: undefined
                                anchors.bottom: parent.bottom
                            }

                            PropertyChanges
                            {
                                target: _tabBar
                                position: TabBar.Footer
                            }
                        } ]
                }

                SwipeView
                {
                    id: _listView
                    anchors.fill: parent

                    anchors.bottomMargin: control.altTabBar && _tabBar.visible ? _tabBar.height + _tabBar.topMargin + _tabBar.bottomMargin : 0
                    anchors.topMargin: !control.altTabBar && _tabBar.visible ? _tabBar.height + _tabBar.topMargin + _tabBar.bottomMargin : 0

                    interactive: false

                    spacing: control.spacing

                    clip: control.clip

                    orientation: ListView.Horizontal
                    background: null

                    contentItem: ListView
                    {
                        id: _listView2

                        // Wait for tab changes to settle, including removal at an unchanged index.
                        function alignCurrentTab()
                        {
                            const index = _listView.currentIndex
                            if (index >= 0 && index < count && width > 0)
                                positionViewAtIndex(index, ListView.Beginning)
                        }

                        onCountChanged: Qt.callLater(_listView2.alignCurrentTab)
                        onCurrentIndexChanged: Qt.callLater(_listView2.alignCurrentTab)
                        onWidthChanged: Qt.callLater(_listView2.alignCurrentTab)

                        model: _listView.contentModel
                        interactive: false
                        currentIndex: _listView.currentIndex

                        spacing: _listView.spacing

                        clip: false

                        orientation: ListView.Horizontal
                        snapMode: ListView.SnapOneItem

                        boundsBehavior: Flickable.StopAtBounds
                        boundsMovement :Flickable.StopAtBounds

                        preferredHighlightBegin: 0
                        preferredHighlightEnd: width

                        highlightRangeMode: ListView.StrictlyEnforceRange
                        highlightMoveDuration: 0
                        highlightFollowsCurrentItem: true
                        highlightResizeDuration: 0
                        highlightMoveVelocity: -1
                        highlightResizeVelocity: -1

                        maximumFlickVelocity: 4 * width

                        cacheBuffer: _listView.count * width
                        keyNavigationEnabled : false
                        keyNavigationWraps : false
                    }
                }

                Loader
                {
                    active: control.Maui.Controls.showCSD === true && control.altTabBar && !Maui.Handy.isMobile
                    asynchronous: true
                    width: parent.width

                    sourceComponent: Maui.ToolBar
                    {
                        anchors.top: parent.top
                        Maui.Controls.showCSD: true
                        background: Rectangle
                        {
                            Maui.Theme.colorSet: control.Maui.Theme.colorSet
                            Maui.Theme.inherit: false
                            opacity: 0.8
                            scale: -1 //for mirroring
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0.0; color: Maui.Theme.backgroundColor }
                                GradientStop { position: 0.33; color: "transparent" }
                                GradientStop { position: 1.0; color: "transparent" }
                            }
                        }
                    }
                }

                Maui.Holder
                {
                    id: _holder
                    anchors.fill: parent
                    visible: !control.count
                    emojiSize: Maui.Style.iconSizes.huge
                }
            }

            Component
            {
                id: _overviewComponent

                Pane
                {
                    id: _pane
                    Maui.Theme.colorSet: Maui.Theme.View
                    Maui.Theme.inherit: false

                    background: Rectangle
                    {
                        color: Maui.Theme.backgroundColor
                    }

                    contentItem: ColumnLayout
                    {
                        id: _overview

                        ListModel
                        {
                            id: _overviewModel
                        }

                        function updateOverviewModel(query)
                        {
                            _overviewModel.clear()
                            const normalizedQuery = String(query).toLowerCase().trim()
                            for (var i = 0; i < control.count; ++i)
                            {
                                const tab = _listView.contentModel.get(i)
                                const title = tab && tab.Maui && tab.Maui.Controls ? String(tab.Maui.Controls.title) : ""
                                if (!normalizedQuery.length || title.toLowerCase().indexOf(normalizedQuery) !== -1)
                                    _overviewModel.append({ tabIndex: i })
                            }
                        }

                        Component.onCompleted: updateOverviewModel("")

                        Connections
                        {
                            target: control

                            function onCountChanged()
                            {
                                if (control.overviewMode)
                                    _overview.updateOverviewModel(_overviewSearch.text)
                            }
                        }

                        Item
                        {
                            id: _overviewSearchArea
                            Layout.alignment: Qt.AlignHCenter
                            Layout.fillWidth: true
                            implicitHeight: _overviewSearchRow.implicitHeight + Maui.Style.space.medium * 2

                            MouseArea
                            {
                                anchors.fill: parent
                                onClicked: control.closeOverview()
                            }

                            RowLayout
                            {
                                id: _overviewSearchRow
                                anchors.fill: parent
                                anchors.topMargin: Maui.Style.space.medium
                                anchors.bottomMargin: Maui.Style.space.medium
                                spacing: Maui.Style.space.medium

                                Maui.SearchField
                                {
                                    id: _overviewSearch
                                    Layout.fillWidth: true
                                    Layout.alignment: Qt.AlignHCenter
                                    Layout.maximumWidth: Maui.Style.units.gridUnit * 30
                                    placeholderText: i18n("Search tabs")
                                    onTextChanged: _overview.updateOverviewModel(text)
                                }

                                ToolSeparator
                                {
                                    visible: control.overviewSearchActionsVisible
                                    Layout.alignment: Qt.AlignVCenter
                                    height: Maui.Style.space.medium
                                    topPadding: 0
                                    bottomPadding: 0
                                }

                                ToolButton
                                {
                                    icon.name: "list-add"
                                    visible: control.overviewSearchActionsVisible
                                    display: ToolButton.IconOnly
                                    onClicked: control.newTabClicked()

                                    ToolTip.delay: 1000
                                    ToolTip.timeout: 5000
                                    ToolTip.visible: hovered
                                    ToolTip.text: i18n("New tab")
                                }
                            }
                        }

                        Maui.GridBrowser
                        {
                            id: _overviewGrid
                            clip: true
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            model: _overviewModel

                        currentIndex: control.currentIndex

                        itemSize: Math.max(Maui.Style.iconSizes.small, Math.min(Maui.Style.units.gridUnit * 32, _overviewGrid.availableWidth))
                        rightPadding: Maui.Style.space.medium

                        onAreaClicked:
                        {
                            control.closeOverview()
                        }

                        delegate: Item
                        {
                            height: GridView.view.cellHeight
                            width: GridView.view.cellWidth

                            Maui.GridBrowserDelegate
                            {
                                id: _delegate

                                // Keep the preview close button above the delegate's mouse area.
                                contentItem.z: _delegate.mouseArea.z + 1

                                readonly property string overviewFaviconSource:
                                {
                                    const tab = _listView.contentModel.get(model.tabIndex)
                                    return tab && tab.Maui && tab.Maui.Controls
                                            ? String(tab.Maui.Controls.iconName || "") : ""
                                }

                                Maui.Theme.colorSet: Maui.Theme.Button
                                Maui.Theme.inherit: false

                                anchors.fill: parent
                                anchors.margins: Maui.Style.space.medium

                                isCurrentItem : parent.GridView.isCurrentItem
                                label1.text: _listView.contentModel.get(model.tabIndex).Maui.Controls.title
                                //                                 template.labelSizeHint: 32
                                iconSource: _delegate.overviewFaviconSource || "tab-new"
                                flat: false

                                tooltipText:  _listView.contentModel.get(model.tabIndex).Maui.Controls.toolTipText

                                onClicked:
                                {
                                    control.closeOverview()
                                    _listView.setCurrentIndex(model.tabIndex)
                                }


                                template.iconComponent: Item
                                {
                                    id: _previewFrame
                                    Maui.Theme.colorSet: Maui.Theme.View
                                    Maui.Theme.inherit: false

                                    Rectangle
                                    {
                                        id: _previewClip
                                        anchors.fill: parent
                                        clip: true
                                        color: Maui.Theme.backgroundColor
                                        radius: Maui.Style.radiusV

                                        layer.enabled: GraphicsInfo.api !== GraphicsInfo.Software
                                        layer.smooth: true
                                        layer.effect: MultiEffect
                                        {
                                            maskEnabled: true
                                            maskThresholdMin: 0.5
                                            maskSpreadAtMin: 1.0
                                            maskSpreadAtMax: 0.0
                                            maskThresholdMax: 1.0
                                            maskSource: ShaderEffectSource
                                            {
                                                sourceItem: Rectangle
                                                {
                                                    width: _previewClip.width
                                                    height: _previewClip.height
                                                    radius: Maui.Style.radiusV
                                                }
                                            }
                                        }

                                        Image
                                        {
                                            anchors.fill: parent
                                            fillMode: Image.PreserveAspectCrop
                                            asynchronous: true
                                            smooth: true
                                            source:
                                            {
                                                const tab = _listView.itemAt(model.tabIndex)
                                                return tab && typeof tab.previewSource !== "undefined" ? tab.previewSource : ""
                                            }
                                        }

                                        Rectangle
                                        {
                                            visible:
                                            {
                                                const tab = _listView.contentModel.get(model.tabIndex)
                                                return tab && typeof tab.faviconSource !== "undefined"
                                                        && String(tab.faviconSource).length > 0
                                            }
                                            width: Maui.Style.iconSizes.medium
                                            height: Maui.Style.iconSizes.medium
                                            anchors.top: parent.top
                                            anchors.left: parent.left
                                            anchors.margins: Maui.Style.space.small
                                            radius: Maui.Style.radiusV
                                            color: Maui.Theme.backgroundColor
                                            opacity: 0.9

                                            Maui.IconItem
                                            {
                                                anchors.fill: parent
                                                anchors.margins: Maui.Style.space.small
                                                imageSource:
                                                {
                                                    const tab = _listView.contentModel.get(model.tabIndex)
                                                    return tab && typeof tab.faviconSource !== "undefined"
                                                            ? String(tab.faviconSource || "") : ""
                                                }
                                                iconSource: ""
                                                imageSizeHint: Maui.Style.iconSizes.small
                                            }
                                        }
                                    }

                                    Maui.CloseButton
                                    {
                                        id: _closeButton
                                        visible: _delegate.isCurrentItem || _delegate.hovered || Maui.Handy.isMobile
                                        width: Maui.Style.iconSizes.medium
                                        height: Maui.Style.iconSizes.medium
                                        anchors.top: _previewFrame.top
                                        anchors.right: _previewFrame.right
                                        anchors.topMargin: -Maui.Style.space.small
                                        anchors.rightMargin: -Maui.Style.space.small
                                        padding: 0
                                        icon.width: Maui.Style.iconSizes.small
                                        icon.height: Maui.Style.iconSizes.small

                                        onClicked: control.closeTabClicked(model.tabIndex)

                                        background: Rectangle
                                        {
                                            radius: height/2
                                            color: _closeButton.hovered || _closeButton.containsPress ? Maui.Theme.negativeBackgroundColor : Maui.Theme.backgroundColor

                                            Behavior on color
                                            {
                                                Maui.ColorTransition{}
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    }
    /**
         * @brief Close a tab view at a given index. This will release the resources, and move the focus to the previous tab view
         * @param index index of the tab to be closed
         */
    function closeTab(index)
    {
        const currentIndex = _listView.currentIndex
        if (index >= 0 && index < _tabBarModel.count)
            _tabBarModel.remove(index)
        _listView.removeItem(_listView.itemAt(index))

        if (_listView.count > 0)
        {
            const nextIndex = index === currentIndex
                    ? Math.min(currentIndex, _listView.count - 1)
                    : currentIndex > index ? currentIndex - 1 : currentIndex

            _listView.setCurrentIndex(nextIndex)
            _tabBar.setCurrentIndex(nextIndex)
        }

        _listView.currentItemChanged()
        if (_listView.currentItem)
            _listView.currentItem.forceActiveFocus()
    }

    /**
         * @brief Adds a new tab view element, the passed element must be a component which will be created by the function and then added to the container
         * @param component a Component element hosting the actual element to be created.
         * @param properties set of values that can be passed as a map of properties to be assigned to the component when created
         * @param quiet optionally you can choose to create the tab quietly or not: by quietly it means that the tab-component will be instantiated and created but will not be focused right away. If quiet is set to `false` - to which it defaults to - then after the creation of the component the new tab will get focused.
         */
    function addTab(component, properties, quiet = false) : Item
    {
        if(control.overviewMode)
        {
            control.closeOverview()
        }

        const object = component.createObject(control, properties);

        _listView.addItem(object)

        if(!quiet)
        {
            _listView.setCurrentIndex(Math.max(_listView.count -1, 0))
            object.forceActiveFocus()
        }

        return object
    }

    /**
         * @brief Method to open the tab finder.
         */
    function findTab()
    {
        if(control.count > 1)
        {
            _loader.sourceComponent = _quickSearchComponent
            _loader.item.open()
        }
    }

    /**
         * @brief Method to open the tabs overview.
         */
    function captureTabPreviews()
    {
        for (var i = 0; i < control.count; ++i)
        {
            const tab = _listView.itemAt(i)
            if (tab && typeof tab.capturePreview === "function")
                tab.capturePreview()
        }
    }

    function openOverview()
    {
        if(_stackView.depth === 2)
        {
            return
        }
        captureTabPreviews()
        _stackView.push(_overviewComponent)
    }

    /**
         * @brief Close the overview of miniature tabs.
         */
    function closeOverview()
    {
        if(_stackView.depth === 1)
        {
            return
        }

        _stackView.pop()
    }

    /**
         * @brief Method to correctly move a tab from one place to another by using the index numbers
         * @param from the current index number of the tab to be moved
         * @param to the new index value to where to move the tab
         */
    function moveTab(from, to)
    {
        if (from < 0 || to < 0 || from >= _listView.count || to >= _listView.count || from === to)
        {
            return
        }

        _listView.moveItem(from, to)
        // Tab buttons are synchronized by the Instantiator from the tab count model.
        // Reordering the content model is enough; forcing TabBar.moveItem() here
        // can desync visual/header state and triggers stackBefore/stackAfter warnings.

        _listView.setCurrentIndex(to)
        _tabBar.setCurrentIndex(_listView.currentIndex)

        _listView2.positionViewAtIndex(_listView.currentIndex, ListView.Contain)

        _listView.currentItemChanged()
        if (_listView.currentItem)
            if (_listView.currentItem)
            _listView.currentItem.forceActiveFocus()
    }

    /**
         * @brief This allows to change the current tab without breaking the bindings from the `currentIndex` property
         * @param index the index to change to
         */
    function setCurrentIndex(index)
    {
        _tabBar.setCurrentIndex(index)
        _listView.setCurrentIndex(index)
        if (_listView.currentItem)
            _listView.currentItem.forceActiveFocus()
    }

    /**
         * @brief Return the Item of the tab view at a given index number
         * @return the Item element representing the tab view
         */
    function tabAt(index)
    {
        return _listView.itemAt(index)
    }

    /**
         * @brief Opens the tab contextual menu at a given index number
         */
    function openTabMenu(index)
    {
        _menu.index = index
        _menu.show()
    }
}
