#!/usr/bin/env python3
"""Apply Android dialog touch workarounds before the CMake build."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[2]
setup = root / "src/gui/modals/SetupDialog.cpp"
mainw = root / "src/gui/MainWindow.cpp"

def patch_setup():
    text = setup.read_text(encoding="utf-8")
    if "QTBUG-130576" in text:
        print("SetupDialog already patched")
        return
    if "#include <QGuiApplication>" not in text:
        text = text.replace(
            "#include <QScrollArea>\n",
            "#include <QScrollArea>\n#include <QGuiApplication>\n#include <QScreen>\n",
            1,
        )
    needle = (
        "\tsetWindowFlag(Qt::WindowContextHelpButtonHint, false);\n"
        "\tsetModal(true);\n"
    )
    insert = needle + (
        "#if defined(Q_OS_ANDROID)\n"
        "\t// Qt 6.8 Android: touch coordinates inside modal QDialog are wrong (QTBUG-130576).\n"
        "\tsetWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);\n"
        "\tsetWindowModality(Qt::ApplicationModal);\n"
        "\tsetAttribute(Qt::WA_AcceptTouchEvents, true);\n"
        "\tif (const auto* screen = QGuiApplication::primaryScreen())\n"
        "\t\tsetGeometry(screen->availableGeometry());\n"
        "#endif\n"
    )
    if needle not in text:
        print("ERROR: SetupDialog patch site not found", file=sys.stderr)
        sys.exit(1)
    setup.write_text(text.replace(needle, insert, 1), encoding="utf-8")
    print("Patched SetupDialog.cpp")

def patch_mainwindow():
    import re
    text = mainw.read_text(encoding="utf-8")
    pattern = re.compile(
        r"(SetupDialog sd(?:\([^)]*\))?;)\n(\t+)sd\.exec\(\);"
    )
    def repl(m):
        indent = m.group(2)
        return (
            f"{m.group(1)}\n"
            f"#if defined(Q_OS_ANDROID)\n"
            f"{indent}// Ensure Settings covers the screen so touch mapping matches (Qt 6.8 Android / QTBUG-130576)\n"
            f"{indent}sd.setWindowState(sd.windowState() | Qt::WindowMaximized);\n"
            f"#endif\n"
            f"{indent}sd.exec();"
        )
    new, n = pattern.subn(repl, text)
    if n:
        mainw.write_text(new, encoding="utf-8")
        print(f"Patched MainWindow.cpp ({n} sites)")
    else:
        print("MainWindow: no SetupDialog.exec sites matched (maybe already patched)")

if __name__ == "__main__":
    patch_setup()
    patch_mainwindow()
