#if SPRITE_SHEET_GEN_WITH_QT

#include <QApplication>
#include <QLabel>
#include <QString>

#include "sprite-sheet-gen/version.hpp"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    const QString version_text =
        QStringLiteral("sprite-sheet-gen ") + QString::fromUtf8(sprite_sheet_gen::kVersion);
    QLabel version(version_text);
    version.setWindowTitle(version_text);
    version.setAlignment(Qt::AlignCenter);
    version.resize(320, 120);
    version.show();

    return app.exec();
}

#else

#include <iostream>

#include "sprite-sheet-gen/version.hpp"

int main() {
    std::cout << "sprite-sheet-gen " << sprite_sheet_gen::kVersion << "\n";
    return 0;
}

#endif
