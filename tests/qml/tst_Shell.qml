import QtQuick
import QtTest
import Arkabotics.Shell

TestCase {
    name: "Shell"
    when: windowShown

    Component {
        id: shell
        Main {
            applicationName: "First title"
        }
    }

    function openWindow(width, height) {
        const window = createTemporaryObject(shell, null, {
            width: width,
            height: height
        });
        verify(window !== null);
        window.show();
        tryCompare(window, "visible", true);
        tryCompare(findChild(window, "scenery"), "status", Image.Ready);
        return window;
    }

    function target(window, name) {
        const item = findChild(window.contentItem, name);
        verify(item !== null, name);
        verify(item.visible, name + " is hidden");
        verify(item.width >= 48 && item.height >= 48, name + " is too small");
        const pos = item.mapToItem(window.contentItem, 0, 0);
        verify(pos.x >= -0.5 && pos.y >= -0.5, name + " origin");
        verify(pos.x + item.width <= window.width + 0.5, name + " right edge");
        verify(pos.y + item.height <= window.height + 0.5, name + " bottom edge");
        return item;
    }

    function test_navigation_data() {
        return [
            {
                tag: "minimum",
                w: 1280,
                h: 720
            },
            {
                tag: "fullHD",
                w: 1920,
                h: 1080
            },
            {
                tag: "controller", w: 800, h: 480
            },
            {
                tag: "tablet", w: 1024, h: 600
            },
            {
                tag: "compact",
                w: 960,
                h: 540
            }
        ];
    }

    function test_navigation(data) {
        const window = openWindow(data.w, data.h);
        const overview = findChild(window, "overview");
        const incomplete = findChild(window, "incomplete");
        const pages = ["View", "Map", "Health", "Inputs", "Logs", "Setup"];
        for (let i = 1; i < pages.length; ++i) {
            const tab = target(window, "nav" + i);
            compare(tab.text, pages[i]);
            mouseClick(tab);
            compare(window.workspace, i);
            verify(tab.active && !overview.visible);
            const loader = findChild(window, "workspaceLoader");
            compare(loader.active, i < 5);
            compare(incomplete.visible, i === 5);
            if (i < 5) {
                compare(loader.item.objectName, ["", "mapPage", "healthPage", "inputPage", "logsPage"][i]);
                verify(loader.item.visible);
                verify(loader.item.width <= window.width);
            } else {
                compare(incomplete.heading, pages[i]);
                verify(incomplete.description.length > 0);
            }
        }
        mouseClick(target(window, "backToView"));
        compare(window.workspace, 0);
        verify(overview.visible && !incomplete.visible);
        for (let i = 5; i >= 0; --i) {
            const tab = target(window, "nav" + i);
            const finger = touchEvent(tab);
            finger.press(0).commit();
            finger.release(0).commit();
            tryCompare(window, "workspace", i);
            verify(tab.active);
        }
        const strip = findChild(window, "metrics");
        const nav = findChild(window, "navigation");
        verify(strip.y + strip.height <= overview.height);
        verify(overview.mapToItem(window.contentItem, 0, overview.height).y <= nav.y + 0.5);
        let end = 0;
        for (const field of ["altitude", "speed", "heading", "battery"]) {
            const card = findChild(window, field);
            const left = card.mapToItem(strip, 0, 0).x;
            verify(left >= end - 0.5);
            end = left + card.width;
            verify(end <= strip.width);
            compare(card.reading, "");
            const value = findChild(card, "value");
            compare(value.text, "—");
            verify(!value.truncated);
        }
        window.close();
    }

    function test_themeExpansionAndDialog() {
        const window = openWindow(1280, 720);
        const themeButton = target(window, "themeButton");
        const initial = window.color.toString();
        mouseClick(themeButton);
        verify(!window.theme.night);
        compare(window.color.toString(), "#e5e9ee");
        mouseClick(themeButton);
        compare(window.color.toString(), initial);
        const expand = target(window, "expandButton");
        const nav = findChild(window, "navigation");
        const view = findChild(window, "overview");
        const before = view.height;
        mouseClick(expand);
        tryCompare(nav, "visible", false);
        tryVerify(() => view.height > before);
        mouseClick(expand);
        tryCompare(nav, "visible", true);
        tryCompare(view, "height", before);
        mouseClick(target(window, "detailsButton"));
        const dialog = findChild(window, "sessionDialog");
        tryCompare(dialog, "opened", true);
        verify(dialog.modal);
        mouseClick(target(window, "dialogClose"));
        tryCompare(dialog, "visible", false);
        window.close();
    }

    function test_reducedMotion() {
        const window = createTemporaryObject(shell, null, {
            animationsEnabled: false
        });
        verify(window !== null);
        window.show();
        tryCompare(window, "visible", true);
        tryCompare(findChild(window, "scenery"), "status", Image.Ready);
        verify(!window.theme.animationsEnabled);
        const button = target(window, "themeButton");
        mousePress(button);
        verify(button.down);
        compare(button.background.opacity, 0.78);
        mouseRelease(button);
        compare(button.background.opacity, 1);
        verify(!window.theme.night);
        mouseClick(target(window, "detailsButton"));
        const dialog = findChild(window, "sessionDialog");
        verify(!dialog.enter.enabled);
        tryCompare(dialog, "opened", true);
        mouseClick(target(window, "dialogClose"));
        tryCompare(dialog, "visible", false);
        mouseClick(target(window, "nav1"));
        compare(window.workspace, 1);
        mouseClick(target(window, "backToView"));
        compare(window.workspace, 0);
        window.close();
    }

    function test_pressAndDisable() {
        const window = openWindow(1280, 720);
        const button = target(window, "themeButton");
        mousePress(button);
        verify(button.down);
        mouseRelease(button);
        verify(!button.down);
        button.enabled = false;
        mouseClick(button);
        verify(!window.theme.night);
        verify(button.opacity < 1);
        window.close();
    }

    function test_titleAndClosure() {
        const window = createTemporaryObject(shell, null);
        verify(window !== null);
        compare(window.title, "First title");
        window.applicationName = "Updated title";
        compare(window.title, "Updated title");
        window.show();
        tryCompare(window, "visible", true);
        window.close();
        tryCompare(window, "visible", false);
    }
}
