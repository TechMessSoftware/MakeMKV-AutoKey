#include <QApplication>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPalette>
#include <QPushButton>
#include <QRegularExpression>
#include <QUrl>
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
    QLineEdit#keyValue {
        background: #f7f9fb;
        border: 1px solid #dce2e8;
        border-radius: 6px;
        color: #17212b;
        font-family: monospace;
        padding: 8px;
    }
)";

class MainWindow final : public QMainWindow {
public:
    MainWindow()
        : networkManager_(new QNetworkAccessManager(this)) {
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
        status_ = new QLabel(QStringLiteral("Latest key not checked"), card);
        status_->setObjectName(QStringLiteral("status"));
        detail_ = new QLabel(
            QStringLiteral("Check the MakeMKV forum for the currently "
                           "published beta key."), card);
        detail_->setObjectName(QStringLiteral("detail"));
        detail_->setWordWrap(true);
        keyField_ = new QLineEdit(card);
        keyField_->setObjectName(QStringLiteral("keyValue"));
        keyField_->setReadOnly(true);
        keyField_->setVisible(false);
        cardLayout->addWidget(section);
        cardLayout->addWidget(status_);
        cardLayout->addWidget(detail_);
        cardLayout->addWidget(keyField_);
        layout->addWidget(card);

        checkButton_ = new QPushButton(
            QStringLiteral("Check for latest key"), root);
        layout->addWidget(checkButton_);
        layout->addStretch(1);

        auto *platforms = new QLabel(
            QStringLiteral("Windows   ·   Linux   ·   macOS"), root);
        platforms->setObjectName(QStringLiteral("platforms"));
        platforms->setAlignment(Qt::AlignCenter);
        layout->addWidget(platforms);

        setCentralWidget(root);

        connect(checkButton_, &QPushButton::clicked,
                this, [this] { checkForKey(); });
    }

private:
    void checkForKey() {
        checkButton_->setEnabled(false);
        checkButton_->setText(QStringLiteral("Checking…"));
        status_->setText(QStringLiteral("Checking the MakeMKV forum…"));
        detail_->setText(
            QStringLiteral("Looking for the latest published beta key."));
        keyField_->clear();
        keyField_->setVisible(false);

        QNetworkRequest request(QUrl(QStringLiteral(
            "https://forum.makemkv.com/forum/viewtopic.php?f=5&t=1053")));
        request.setHeader(QNetworkRequest::UserAgentHeader,
                          QStringLiteral("MakeMKV-AutoKey/0.1"));
        auto *reply = networkManager_->get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            const auto error = reply->error();
            const auto errorText = reply->errorString();
            const auto html = QString::fromUtf8(reply->readAll());
            reply->deleteLater();

            checkButton_->setEnabled(true);
            checkButton_->setText(QStringLiteral("Check for latest key"));

            if (error != QNetworkReply::NoError) {
                status_->setText(QStringLiteral("Could not retrieve the key"));
                detail_->setText(errorText);
                return;
            }

            static const QRegularExpression keyPattern(
                QStringLiteral("T-[A-Za-z0-9_]{50,100}"));
            const auto match = keyPattern.match(html);
            if (!match.hasMatch()) {
                status_->setText(QStringLiteral("No beta key found"));
                detail_->setText(QStringLiteral(
                    "The forum page loaded, but no key in the expected "
                    "format was found."));
                return;
            }

            keyField_->setText(match.captured(0));
            keyField_->setVisible(true);
            status_->setText(QStringLiteral("Current beta key found"));
            detail_->setText(QStringLiteral(
                "This key is published on the MakeMKV forum. Applying it "
                "to this computer comes next."));
        });
    }

    QNetworkAccessManager *networkManager_;
    QLabel *status_ = nullptr;
    QLabel *detail_ = nullptr;
    QLineEdit *keyField_ = nullptr;
    QPushButton *checkButton_ = nullptr;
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
