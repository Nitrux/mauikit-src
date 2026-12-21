import QtQuick
import QtQuick.Layouts
import QtQuick.Window

import QtQuick.Controls as QQC

import org.mauikit.controls as Maui
import "private" as Private

/**
 * @inherit QtQuick.Controls.TabBar
 * @brief Tab bar alternative to QQC TabBar, and based on it.
 *
 *  <a href="https://doc.qt.io/qt-6/qml-qtquick-controls-tabbar.html">This controls inherits from QQC2 TabBar, to checkout its inherited properties refer to the Qt Docs.</a>
 *
 * Mostly used together with the TabView control.
 *
 * The layout of this control is divided into three sections: left, middle and right area.
 * The middle area is reserved for placing the tab buttons. The right and left side areas can be populated with any child item.
 *
 * All the child items are expected to be a TabButton or inherit from it. If you need to add an extra button, label or other item, consider adding them using the left and right containerizes.
 * @see leftContent
 * @see rightContent
 *
 * @code
 * TabBar
 * {
 *    leftContent: Button
 *    {
 *        text: "Button1"
 *    }
 *
 *    rightContent: [
 *
 *        Button
 *        {
 *            text: "Button2"
 *        },
 *
 *        Button
 *        {
 *            text: "Button3"
 *        }
 *    ]
 * }
 * @endcode
 *
 * @section notes Notes
 *
 * The contents of this bar will become flickable/scrollable if the implicit width of the child elements is higher than the available width.
 * When using it on a mobile device and a flick/swipe action is performed by the user, a signal will be emitted informing about the tab focused in the view port.
 * @see newTabFocused
 *
 * @note This control supports the attached Controls.showCSD property to display the window control buttons when using CSD.
 */
QQC.TabBar
{
    id: control
    focus: false
    focusPolicy: Qt.TabFocus

    Maui.Theme.colorSet:  Maui.Theme.Header
    Maui.Theme.inherit: false

    Maui.Controls.level: Maui.Controls.showCSD ? Maui.Controls.Primary : Maui.Controls.Secondary

    implicitHeight: _layout.implicitHeight + topPadding + bottomPadding

    padding: Maui.Style.defaultPadding
    spacing: Maui.Style.space.small

    /**
     * @brief An alias to manually add elements to the container directly. This is the middle section of the control.
     * @property list<QtObject> TabBar::content
     */
    property alias content : _rightLayout.content

    /**
     * @brief An alias to add elements to the left area section.
     * @property list<QtObject> TabBar::leftContent
     */
    property alias leftContent: _leftLayout.content

    /**
     * @brief An alias to add elements to the right area section.
     * @property list<QtObject> TabBar::rightContent
     */
    property alias rightContent: _rightLayout.content

    /**
     * @brief Whether the control will react to touch events to flick the tabs.
     * @property bool TabBar::interactive
     */
    property alias interactive: _content.interactive

    /**
     * @brief Whether to display a button which represents the "add new tab" action.
     * If this button is clicked a signal is triggered.
     * @see newTabClicked
     */
    property bool showNewTabButton : true

    /**
     * @brief Whether the tab buttons will be visible or not.
     */
    property bool showTabs : true

    /**
     * @brief The available width of the scrolling area containing the tab buttons.
     */
    readonly property real availableTabsWidth: _content.width

    property var _tabAnimations: []
    property Item _closingTabsLayer: Item
    {
        parent: _content
        anchors.fill: parent
        clip: true
    }

    onContentChildrenChanged: _syncTabAnimations()
    Component.onCompleted: _syncTabAnimations()

    function _syncTabAnimations()
    {
        if (!_tabAnimationComponent)
            return

        for (let i = 0; i < control.count; ++i)
        {
            const button = control.contentModel.get(i)
            if (!_tabAnimations.some(animation => animation.button === button))
            {
                const animation = _tabAnimationComponent.createObject(control, {button: button})
                _tabAnimations = _tabAnimations.concat([animation])
            }
        }
    }

    function _forgetTabAnimation(animation)
    {
        _tabAnimations = _tabAnimations.filter(candidate => candidate !== animation)
        animation.destroy()
    }

    Component
    {
        id: _tabAnimationComponent

        QtObject
        {
            id: animation
            required property Item button
            onButtonChanged:
            {
                if (!button)
                    control._forgetTabAnimation(animation)
            }
            property bool closing: false
            property bool ready: false
            property int previousIndex: -1
            property real previousX: button ? button.x : 0
            property Translate offset: Translate { }
            property NumberAnimation movement: NumberAnimation
            {
                target: animation.offset
                property: "x"
                to: 0
                duration: Maui.Style.enableEffects ? Maui.Style.units.longDuration : 0
                easing.type: Easing.InOutQuad
            }
            property NumberAnimation fade: NumberAnimation
            {
                target: animation.button
                property: "opacity"
                duration: Maui.Style.units.longDuration
                easing.type: Easing.InOutQuad
                onFinished:
                {
                    if (animation.closing)
                        animation.button.destroy()
                    else
                        animation.ready = true
                }
            }
            property Connections tracking: Connections
            {
                target: animation.button
                function onXChanged()
                {
                    // The width animation already moves neighboring tabs through the ListView.
                    const index = animation.button.QQC.TabBar.index
                    const indexChanged = index !== animation.previousIndex
                    animation.previousIndex = index
                    const previousVisualX = animation.previousX + animation.offset.x
                    animation.previousX = animation.button.x
                    if (!animation.ready || animation.closing || !indexChanged)
                        return

                    animation.movement.stop()
                    animation.offset.x = previousVisualX - animation.button.x
                    animation.movement.restart()
                }
            }

            Component.onCompleted:
            {
                const transforms = []
                for (let i = 0; i < button.transform.length; ++i)
                    transforms.push(button.transform[i])
                transforms.push(offset)
                button.transform = transforms

                previousIndex = button.QQC.TabBar.index
                previousX = button.x
                if (Maui.Style.enableEffects && control.visible && control.showTabs)
                {
                    fade.from = 0
                    fade.to = button.opacity
                    fade.start()
                }
                else
                    ready = true
            }
        }
    }

    function _removeAnimatedTab(button)
    {
        if (!button)
            return

        let index = 0
        while (index < control.count && control.contentModel.get(index) !== button)
            ++index
        if (index === control.count)
            return

        const animation = _tabAnimations.find(candidate => candidate.button === button)
        const position = button.mapToItem(_closingTabsLayer, 0, 0)

        // Preserve the closing button while its page and native index disappear.
        button.width = button.width
        button.height = button.height
        if (typeof button.text === "string")
            button.text = button.text
        if (button.icon)
        {
            button.icon.name = button.icon.name
            button.icon.source = button.icon.source
        }
        if (typeof button.checked === "boolean")
            button.checked = button.checked
        button.enabled = false

        if (animation)
        {
            animation.closing = true
            animation.fade.stop()
            animation.movement.stop()
            animation.offset.x = 0
        }
        control.takeItem(index)
        button.parent = _closingTabsLayer
        button.x = position.x
        button.y = position.y

        if (animation && Maui.Style.enableEffects && control.visible && control.showTabs)
        {
            animation.fade.from = button.opacity
            animation.fade.to = 0
            animation.fade.start()
        }
        else
            button.destroy()
    }

    /**
     * @brief This signal is emitted when the "add new tab" button has been clicked.
     * @see showNewTabButton
     */
    signal newTabClicked()

    /**
     * @brief This signal is emitted when a new tab button is focused after a swipe/flick action has been performed.
     * To set the new focused tab as the current one, use the index value passed as the argument to the currentIndex property. To make sure the tab is fully visible in the view port you can use the positioning function.
     * @see positionViewAtIndex
     */
    signal newTabFocused(int index)

    background: Rectangle
    {
        color: control.Maui.Controls.level ? control.Maui.Controls.level === Maui.Controls.Primary ? Maui.Theme.backgroundColor : Maui.Theme.alternateBackgroundColor : Maui.Theme.backgroundColor

        Behavior on color
        {
            Maui.ColorTransition{}
        }

        Loader
        {
            z: 999

            asynchronous: true
            width: Maui.Style.iconSizes.medium
            height: parent.height
            active: !_content.atXEnd && !parent.fits
            visible: active

            anchors
            {
                right: parent.right
                top: parent.top
                bottom: parent.bottom
            }

            sourceComponent: Maui.EdgeShadow
            {
                edge: Qt.RightEdge
            }
        }

        Loader
        {
            z: 999

            asynchronous: true
            width: Maui.Style.iconSizes.medium
            height: parent.height
            active: !_content.atXBeginning && !parent.fits
            visible: active
            anchors
            {
                left: parent.left
                top: parent.top
                bottom: parent.bottom
            }

            sourceComponent: Maui.EdgeShadow
            {
                edge: Qt.LeftEdge
            }
        }
    }

    contentItem: Item
    {
        implicitHeight: _layout.implicitHeight
        readonly property bool fits : _content.contentWidth <= width

        Loader
        {
            active: !Maui.Handy.isMobile
            asynchronous: true
            anchors.fill: parent
            sourceComponent: Item
            {
                DragHandler
                {
                    target: null
                     acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    grabPermissions: TapHandler.CanTakeOverFromAnything
                    onActiveChanged: if (active) {  control.Window.window.startSystemMove(); }
                }
            }
        }

        RowLayout
        {
            id: _layout
            width: parent.width
            height: parent.height
            spacing: control.spacing

            Private.ToolBarSection
            {
                id: _leftLayout
                spacing: control.spacing
                Layout.fillHeight: true
                Layout.maximumWidth: implicitWidth
                Layout.minimumWidth: implicitWidth
            }

            QQC.ScrollView
            {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                implicitWidth: 0

                Maui.Controls.orientation : Qt.Horizontal

                QQC.ScrollBar.horizontal.policy: QQC.ScrollBar.AlwaysOff
                QQC.ScrollBar.vertical.policy: QQC.ScrollBar.AlwaysOff

                contentHeight: availableHeight
                implicitHeight: _content.currentItem ? _content.currentItem.height : 0
                padding: 0

                ListView
                {
                    id: _content
                    opacity: control.showTabs ? 1 : 0
                    visible: opacity > 0

                    clip: true

                    orientation: ListView.Horizontal

                    cacheBuffer: width * 2

                    spacing: control.spacing

                    model: control.contentModel
                    currentIndex: control.currentIndex

                    interactive: Maui.Handy.isMobile || Maui.Handy.hasTransientTouchInput
                    snapMode: ListView.SnapOneItem

                    highlightFollowsCurrentItem: true
                    highlightMoveDuration: 0
                    highlightResizeDuration : 0

                    boundsBehavior: Flickable.StopAtBounds
                    boundsMovement: Flickable.StopAtBounds

                    keyNavigationEnabled : false
                    keyNavigationWraps : false

                    onMovementEnded:
                    {
                        const newIndex = indexAt(contentX, contentY)
                        control.newTabFocused(newIndex)
                    }
                    Behavior on opacity
                    {
                        NumberAnimation
                        {
                            duration: Maui.Style.units.shortDuration
                            easing.type: Easing.InOutQuad
                        }
                    }
                }
            }

            Loader
            {
                active: control.showNewTabButton
                visible: active
                asynchronous: true

                sourceComponent: QQC.ToolButton
                {
                    icon.name: "list-add"
                    onClicked: control.newTabClicked()
                    flat: true
                }
            }

            Private.ToolBarSection
            {
                id: _rightLayout
                spacing: control.spacing
                Layout.fillHeight: true
                Layout.maximumWidth: implicitWidth
                Layout.minimumWidth: implicitWidth
            }

            Loader
            {
                active: control.Maui.Controls.showCSD === true
                visible: active

                asynchronous: true

                sourceComponent: Maui.WindowControls {}
            }
        }
    }

    /**
     * @brief Positions the TabButton at the given index to be centered and visible in the viewport.
     */
    function positionViewAtIndex(index)
    {
        _content.positionViewAtIndex(index, ListView.SnapPosition)
    }

    function itemAt(x, y)
    {
        return _content.itemAt(x,y)
    }
}
