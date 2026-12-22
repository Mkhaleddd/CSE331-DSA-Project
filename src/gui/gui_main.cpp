#include "main_window.h"

#include <QApplication>
#include <QColor>
#include <QFileInfo>
#include <QPalette>
#include <QStyleFactory>
#include <QtGlobal>
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#include <QStyleHints>
#endif

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("xml_editor_gui");
    app.setOrganizationName("CSE331");
    app.setStyle(QStyleFactory::create("Fusion"));

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
#endif

    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#F1F5F9"));
    palette.setColor(QPalette::WindowText, QColor("#0F172A"));
    palette.setColor(QPalette::Base, QColor("#FFFFFF"));
    palette.setColor(QPalette::AlternateBase, QColor("#F8FAFC"));
    palette.setColor(QPalette::ToolTipBase, QColor("#1E293B"));
    palette.setColor(QPalette::ToolTipText, QColor("#F8FAFC"));
    palette.setColor(QPalette::Text, QColor("#0F172A"));
    palette.setColor(QPalette::Button, QColor("#FFFFFF"));
    palette.setColor(QPalette::ButtonText, QColor("#0F172A"));
    palette.setColor(QPalette::BrightText, QColor("#FFFFFF"));
    palette.setColor(QPalette::Highlight, QColor("#2563EB"));
    palette.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    palette.setColor(QPalette::Light, QColor("#FFFFFF"));
    palette.setColor(QPalette::Midlight, QColor("#E2E8F0"));
    palette.setColor(QPalette::Mid, QColor("#CBD5E1"));
    palette.setColor(QPalette::Dark, QColor("#94A3B8"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
    palette.setColor(QPalette::PlaceholderText, QColor("#64748B"));
#endif
    palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#94A3B8"));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#94A3B8"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#94A3B8"));
    app.setPalette(palette);

    gui::MainWindow window;
    window.show();

    if (argc > 1 && QFileInfo::exists(QString::fromLocal8Bit(argv[1]))) {
        window.openFilePath(QString::fromLocal8Bit(argv[1]));
    }

    return app.exec();
}
