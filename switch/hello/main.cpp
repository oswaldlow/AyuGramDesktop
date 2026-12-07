// Qt on the Nintendo Switch: stage 1 test for AyuGram Desktop NX.
//
// Everything AyuGram Desktop needs from the platform, in small: a full-screen
// widget window, CJK text in the console's system fonts, touch (taps on
// buttons, drag-scrolling a long list), the controller as keys, a text field
// and a dialog on top. Qt's messages go to sdmc:/switch/qt-nx-test.log.

#include <QtWidgets>

#include <switch.h>

#include <cstdio>

namespace {

std::FILE *g_log = nullptr;

void logMessage(QtMsgType type, const QMessageLogContext &, const QString &message)
{
    if (!g_log)
        return;
    static const char *const kinds[] = { "debug", "warning", "critical", "fatal", "info" };
    std::fprintf(g_log, "[%s] %s\n", kinds[qBound(0, int(type), 4)], message.toUtf8().constData());
    std::fflush(g_log);
}

} // namespace

int main(int argc, char *argv[])
{
    g_log = std::fopen("sdmc:/switch/qt-nx-test.log", "w");
    qInstallMessageHandler(logMessage);
    qInfo("starting");

    QApplication app(argc, argv);
    qInfo("QApplication up, platform %s, font %s", qPrintable(QGuiApplication::platformName()),
          qPrintable(QApplication::font().family()));

    QWidget window;
    window.setWindowTitle(QStringLiteral("Qt NX Test"));
    auto *layout = new QVBoxLayout(&window);

    auto *title = new QLabel(QStringLiteral(
        "<h2>Qt %1 on Nintendo Switch</h2>"
        "<p>中文：你好，世界　·　日本語：こんにちは世界　·　English: hello, world</p>")
                                 .arg(QString::fromLatin1(qVersion())));
    title->setTextFormat(Qt::RichText);
    layout->addWidget(title);

    auto *row = new QHBoxLayout;
    auto *edit = new QLineEdit;
    edit->setPlaceholderText(QStringLiteral("Text field (keyboard comes in stage 2)"));
    row->addWidget(edit, 1);
    int taps = 0;
    auto *button = new QPushButton(QStringLiteral("Tap me"));
    button->setMinimumHeight(56);
    QObject::connect(button, &QPushButton::clicked, [&] {
        ++taps;
        button->setText(QStringLiteral("Tapped %1×").arg(taps));
        qInfo("button tapped %d", taps);
    });
    row->addWidget(button);
    auto *dialogButton = new QPushButton(QStringLiteral("Dialog"));
    dialogButton->setMinimumHeight(56);
    QObject::connect(dialogButton, &QPushButton::clicked, [&] {
        QMessageBox::information(&window, QStringLiteral("Dialog"),
                                 QStringLiteral("A window on top of a window.\n对话框 · ダイアログ"));
    });
    row->addWidget(dialogButton);
    auto *quit = new QPushButton(QStringLiteral("Quit"));
    quit->setMinimumHeight(56);
    QObject::connect(quit, &QPushButton::clicked, &app, &QApplication::quit);
    row->addWidget(quit);
    layout->addLayout(row);

    auto *list = new QListWidget;
    for (int i = 1; i <= 200; ++i) {
        list->addItem(QStringLiteral("Row %1 — drag with a finger to scroll · 用手指拖动滚动 · 指でスクロール").arg(i));
    }
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    QScroller::grabGesture(list->viewport(), QScroller::LeftMouseButtonGesture);
    layout->addWidget(list, 1);

    auto *status = new QLabel(QStringLiteral(
        "Touch: tap and drag · A = Enter · B = Esc · D-pad = arrows · Right stick = scroll · HOME works"));
    layout->addWidget(status);

    window.show();
    qInfo("window shown %dx%d", window.width(), window.height());

    const int rc = app.exec();
    qInfo("exit %d", rc);
    if (g_log)
        std::fclose(g_log);
    return rc;
}
