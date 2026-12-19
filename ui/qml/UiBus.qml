// SPDX-License-Identifier: GPL-3.0-or-later
// Small message bus so panels can ask the main window for toasts, dialogs and drawers.
pragma Singleton
import QtQuick

QtObject {
    signal toastRequested(string text, string kind)
    signal confirmRequested(string title, string text, string okText, var onAccept)
    signal openRequested(string what, var arg)

    function toast(text, kind) { toastRequested(text, kind || "") }
    function confirm(title, text, okText, onAccept) { confirmRequested(title, text, okText, onAccept) }
    function open(what, arg) { openRequested(what, arg === undefined ? -1 : arg) }
}
