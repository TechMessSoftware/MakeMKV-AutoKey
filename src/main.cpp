#include <QApplication>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QMainWindow>
#include <QPalette>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace {

constexpr auto kStyleSheet = R"(
    QMainWindow {
        background: #f3f5f7;
    }
    QLabel#title {
        color: #17212b;
        font-size: 25px;
        font-weight: 650;
    }
    QLabel#subtitle, QLabel#detail, QLabel#platforms {
        color: #657383;
    }
    QLabel#section {
        color: #657383;
        font-size: 11px;
        font-weight: 700;
        letter-spacing: 1px;
    }
    QLabel#status {
        color: #17212b;
        font-size: 18px;
        font-weight: 600;
    }
    QFrame#statusCard {
        background: #ffffff;
        border: 1px solid #dce2e8;
        border-radius: 12px;
    }
    QPushButton {
        background: #1769aa;
        border: none;
        border-radius: 8px;
        color: #ffffff;
        font-weight: 600;
        padding: 11px 18px;
    }
    QPushButton:disabled {
        background: #aebdca;
        color: #f7f9fb;
    }
)";

class MainWindow final : public QMainWindow {
public:
    MainWindow() {
        setWindowTitle(QStringLiteral("MakeMKV AutoKey"));
        setMinimumSize(480, 360);
        resize(560, 410);

        auto *root = new QWidget(this);
        auto *layout = new QVBoxLayout(root);
        layout->setContentsMargins(32, 30, 32, 24);
        layout->setSpacing(12);

        auto *title = new QLabel(QStringLiteral("MakeMKV AutoKey"), root);
        title->setObjectName(QStringLiteral("title"));
        auto *subtitle = new QLabel(
            QStringLiteral("Keep your MakeMKV beta key up to date."), root);
        subtitle->setObjectName(QStringLiteral("subtitle"));
        layout->addWidget(title);
        layout->addWidget(subtitle);
        layout->addSpacing(14);

        auto *card = new QFrame(root);
        card->setObjectName(QStringLiteral("statusCard"));
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(22, 20, 22, 20);
        cardLayout->setSpacing(10);

        auto *section = new QLabel(QStringLiteral("BETA KEY"), card);
        section->setObjectName(QStringLiteral("section"));
        auto *status = new QLabel(
            QStringLiteral("Updater framework is ready"), card);
        status->setObjectName(QStringLiteral("status"));
        auto *detail = new QLabel(
            QStringLiteral("Automatic key retrieval and installation will be "
                           "added in the next step."), card);
        detail->setObjectName(QStringLiteral("detail"));
        detail->setWordWrap(true);
        cardLayout->addWidget(section);
        cardLayout->addWidget(status);
        cardLayout->addWidget(detail);
        layout->addWidget(card);

        auto *updateButton = new QPushButton(
            QStringLiteral("Check for updates"), root);
        updateButton->setEnabled(false);
        layout->addWidget(updateButton);
        layout->addStretch(1);

        auto *platforms = new QLabel(
            QStringLiteral("Windows   ·   Linux   ·   macOS"), root);
        platforms->setObjectName(QStringLiteral("platforms"));
        platforms->setAlignment(Qt::AlignCenter);
        layout->addWidget(platforms);

        setCentralWidget(root);
    }
};

}  // namespace

int main(int argc, char *argv[]) {
    QApplication::setStyle(QStringLiteral("Fusion"));
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("MakeMKV AutoKey"));
    application.setOrganizationName(QStringLiteral("MakeMKV AutoKey"));
    application.setFont(QFont(QStringLiteral("Arial"), 10));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(QStringLiteral("#f3f5f7")));
    palette.setColor(QPalette::WindowText, QColor(QStringLiteral("#17212b")));
    palette.setColor(QPalette::Base, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::Text, QColor(QStringLiteral("#17212b")));
    palette.setColor(QPalette::Button, QColor(QStringLiteral("#1769aa")));
    palette.setColor(QPalette::ButtonText, QColor(QStringLiteral("#ffffff")));
    application.setPalette(palette);
    application.setStyleSheet(QString::fromUtf8(kStyleSheet));

    MainWindow window;
    window.show();
    return application.exec();
}
