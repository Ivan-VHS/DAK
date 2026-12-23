# Third-party notices

## DAK / Arcade1B-DX

The DAK repository currently records that no public reuse license has been granted for original repository content. This build does not change that statement and does not grant a license to redistribute DAK source or binaries. The release bundle is provided to the repository owner for personal build verification.

## Qt 6 Widgets

The three native applications dynamically link to Qt 6 Widgets and the Qt platform plugins deployed alongside each executable. Qt is provided by the Qt installer and remains subject to the licenses that apply to the selected Qt distribution, including the applicable LGPL/GPL or commercial terms. No Qt source code is copied into the DAK project and the applications do not statically link Qt.

Qt project and licensing information:
- https://www.qt.io/licensing/
- https://doc.qt.io/qt-6/licensing.html

The `windeployqt` output is included so the Windows applications can find their Qt runtime dependencies. Keep this notice and the applicable Qt license texts when moving the bundle.
