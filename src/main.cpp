#if SPRITE_SHEET_GEN_WITH_QT

#include <QApplication>
#include <QCoreApplication>

#include "main_window.hpp"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sprite-sheet-gen"));
    QCoreApplication::setApplicationName(QStringLiteral("sprite-sheet-gen"));

    sprite_sheet_gen::MainWindow window;
    window.show();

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
