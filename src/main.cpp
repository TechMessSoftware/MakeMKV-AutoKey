#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QColor>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMainWindow>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPalette>
#include <QPainter>
#include <QPushButton>
#include <QPixmap>
#include <QRegularExpression>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QTextDocument>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QIcon>
#include <QSvgRenderer>

#include "key_store.h"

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
    explicit MainWindow(const QIcon &appIcon)
        : networkManager_(new QNetworkAccessManager(this)) {
        setWindowTitle(QStringLiteral("MakeMKV AutoKey"));
        setWindowIcon(appIcon);
        setMinimumSize(520, 480);
        resize(600, 560);

        auto *root = new QWidget(this);
        auto *layout = new QVBoxLayout(root);
        layout->setContentsMargins(32, 30, 32, 24);
        layout->setSpacing(12);

        auto *brandRow = new QHBoxLayout();
        auto *mark = new QLabel(root);
        mark->setFixedSize(68, 68);
        QPixmap markPixmap(mark->size());
        markPixmap.fill(Qt::transparent);
        QSvgRenderer markRenderer(QStringLiteral(":/branding/app_icon.svg"));
        QPainter markPainter(&markPixmap);
        markRenderer.render(&markPainter, QRectF(0, 0, 68, 68));
        markPainter.end();
        mark->setPixmap(markPixmap);
        mark->setScaledContents(false);
        auto *brandText = new QVBoxLayout();
        auto *title = new QLabel(QStringLiteral("MakeMKV AutoKey"), root);
        title->setObjectName(QStringLiteral("title"));
        auto *subtitle = new QLabel(
            QStringLiteral("Keep your MakeMKV beta key up to date."), root);
        subtitle->setObjectName(QStringLiteral("subtitle"));
        brandText->addStretch(1);
        brandText->addWidget(title);
        brandText->addWidget(subtitle);
        brandText->addStretch(1);
        brandRow->addWidget(mark);
        brandRow->addLayout(brandText);
        brandRow->addStretch(1);
        layout->addLayout(brandRow);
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

        destinationLabel_ = new QLabel(card);
        destinationLabel_->setObjectName(QStringLiteral("detail"));
        destinationLabel_->setWordWrap(true);
        auto *destinationRow = new QHBoxLayout();
        destinationRow->addWidget(destinationLabel_, 1);
        chooseFolderButton_ = new QPushButton(
            QStringLiteral("Choose folder…"), card);
#if defined(Q_OS_WIN)
        chooseFolderButton_->setVisible(false);
#else
        connect(chooseFolderButton_, &QPushButton::clicked,
                this, [this] { chooseSettingsFolder(); });
#endif
        destinationRow->addWidget(chooseFolderButton_);
        cardLayout->addWidget(section);
        cardLayout->addWidget(status_);
        cardLayout->addWidget(detail_);
        cardLayout->addWidget(keyField_);
        cardLayout->addLayout(destinationRow);
        layout->addWidget(card);

        checkButton_ = new QPushButton(
            QStringLiteral("Check for latest key"), root);
        layout->addWidget(checkButton_);
        applyButton_ = new QPushButton(QStringLiteral("Apply latest key"), root);
        applyButton_->setVisible(false);
        layout->addWidget(applyButton_);

        auto *scheduleCard = new QFrame(root);
        scheduleCard->setObjectName(QStringLiteral("statusCard"));
        auto *scheduleLayout = new QVBoxLayout(scheduleCard);
        scheduleLayout->setContentsMargins(18, 14, 18, 14);
        scheduleLayout->setSpacing(8);
        auto *scheduleRow = new QHBoxLayout();
        autoCheckBox_ = new QCheckBox(
            QStringLiteral("Check on launch and while open"), scheduleCard);
        scheduleInterval_ = new QComboBox(scheduleCard);
        scheduleInterval_->addItem(QStringLiteral("Every 6 hours"), 6);
        scheduleInterval_->addItem(QStringLiteral("Every 12 hours"), 12);
        scheduleInterval_->addItem(QStringLiteral("Every 24 hours"), 24);
        auto *scheduleDetail = new QLabel(
            QStringLiteral("Scheduled checks run only while this app is open."),
            scheduleCard);
        scheduleDetail->setObjectName(QStringLiteral("detail"));
        scheduleDetail->setWordWrap(true);
        scheduleRow->addWidget(autoCheckBox_, 1);
        scheduleRow->addWidget(scheduleInterval_);
        scheduleLayout->addLayout(scheduleRow);
        scheduleLayout->addWidget(scheduleDetail);
        layout->addWidget(scheduleCard);
        layout->addStretch(1);

        auto *platforms = new QLabel(
            QStringLiteral("Windows   ·   Linux   ·   macOS"), root);
        platforms->setObjectName(QStringLiteral("platforms"));
        platforms->setAlignment(Qt::AlignCenter);
        layout->addWidget(platforms);

        setCentralWidget(root);

        connect(checkButton_, &QPushButton::clicked,
                this, [this] { checkForKey(); });
        connect(applyButton_, &QPushButton::clicked,
                this, [this] { applyLatestKey(); });
        QSettings preferences;
        autoCheckBox_->setChecked(
            preferences.value(QStringLiteral("automaticChecksEnabled"), true)
                .toBool());
        const int intervalHours =
            preferences.value(QStringLiteral("checkIntervalHours"), 24).toInt();
        const int intervalIndex = scheduleInterval_->findData(intervalHours);
        scheduleInterval_->setCurrentIndex(intervalIndex >= 0 ? intervalIndex : 2);
        connect(autoCheckBox_, &QCheckBox::toggled,
                this, [this](bool enabled) {
                    QSettings settings;
                    settings.setValue(QStringLiteral("automaticChecksEnabled"),
                                      enabled);
                    restartAutoCheckTimer();
                });
        connect(scheduleInterval_, &QComboBox::currentIndexChanged,
                this, [this](int) {
                    QSettings settings;
                    settings.setValue(QStringLiteral("checkIntervalHours"),
                                      scheduleInterval_->currentData().toInt());
                    restartAutoCheckTimer();
                });
        autoCheckTimer_ = new QTimer(this);
        connect(autoCheckTimer_, &QTimer::timeout,
                this, [this] { checkForKey(true); });
        if (QSystemTrayIcon::isSystemTrayAvailable()) {
            trayIcon_ = new QSystemTrayIcon(
                appIcon, this);
            trayIcon_->setToolTip(QStringLiteral("MakeMKV AutoKey"));
            trayIcon_->show();
        }
        updateDestinationLabel();
        restartAutoCheckTimer();
        QTimer::singleShot(0, this, [this] {
            if (autoCheckBox_->isChecked()) {
                checkForKey(true);
            }
        });
    }

private:
    void restartAutoCheckTimer() {
        if (!autoCheckBox_->isChecked()) {
            autoCheckTimer_->stop();
            return;
        }
        const int intervalHours = scheduleInterval_->currentData().toInt();
        autoCheckTimer_->start(intervalHours * 60 * 60 * 1000);
    }

    void checkForKey(bool automatic = false) {
        if (checkInProgress_) {
            return;
        }
        checkInProgress_ = true;
        checkButton_->setEnabled(false);
        checkButton_->setText(QStringLiteral("Checking…"));
        status_->setText(QStringLiteral("Checking the MakeMKV forum…"));
        detail_->setText(
            QStringLiteral("Looking for the latest published beta key."));
        availableKey_.clear();
        expiryDate_ = {};
        keyField_->clear();
        keyField_->setVisible(false);
        applyButton_->setEnabled(false);
        applyButton_->setVisible(false);

        QNetworkRequest request(QUrl(QStringLiteral(
            "https://forum.makemkv.com/forum/viewtopic.php?f=5&t=1053")));
        request.setHeader(QNetworkRequest::UserAgentHeader,
                          QStringLiteral("MakeMKV-AutoKey/0.1"));
        auto *reply = networkManager_->get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, automatic] {
            const auto error = reply->error();
            const auto errorText = reply->errorString();
            const auto html = QString::fromUtf8(reply->readAll());
            reply->deleteLater();

            checkInProgress_ = false;
            checkButton_->setEnabled(true);
            checkButton_->setText(QStringLiteral("Check for latest key"));

            if (error != QNetworkReply::NoError) {
                status_->setText(QStringLiteral("Could not retrieve the key"));
                detail_->setText(errorText);
                return;
            }

            QTextDocument page;
            page.setHtml(html);
            const QString pageText = page.toPlainText();

            static const QRegularExpression keyPattern(
                QStringLiteral("T-[A-Za-z0-9_]{50,100}"));
            const auto match = keyPattern.match(pageText);
            if (!match.hasMatch()) {
                status_->setText(QStringLiteral("No beta key found"));
                detail_->setText(QStringLiteral(
                    "The forum page loaded, but no key in the expected "
                    "format was found."));
                return;
            }

            keyField_->setText(match.captured(0));
            keyField_->setVisible(true);
            availableKey_ = match.captured(0);
            static const QRegularExpression expiryPattern(
                QStringLiteral("valid\\s+until\\s+end\\s+of\\s+([A-Za-z]+)\\s+(\\d{4})"),
                QRegularExpression::CaseInsensitiveOption);
            const auto expiryMatch = expiryPattern.match(pageText);
            expiryDate_ = {};
            if (expiryMatch.hasMatch()) {
                const QString monthAndYear = expiryMatch.captured(1) +
                                             QLatin1Char(' ') +
                                             expiryMatch.captured(2);
                const QDate month =
                    QLocale(QLocale::English, QLocale::UnitedStates)
                        .toDate(monthAndYear, QStringLiteral("MMMM yyyy"));
                if (month.isValid()) {
                    expiryDate_ = QDate(month.year(), month.month(),
                                        month.daysInMonth());
                }
            }
            refreshInstalledKeyStatus(automatic);
        });
    }

    void updateDestinationLabel() {
        const QString target = KeyStore::destination();
        destinationLabel_->setText(
            QStringLiteral("Will update: %1").arg(target));
    }

    void refreshInstalledKeyStatus(bool notifyIfNew = false) {
        updateDestinationLabel();
        QString error;
        const QString installedKey = KeyStore::currentKey(&error);
        if (!error.isEmpty()) {
            status_->setText(QStringLiteral("Could not read the installed key"));
            detail_->setText(error);
            applyButton_->setVisible(false);
            return;
        }

        const QString expiryDescription = expiryDate_.isValid()
                                              ? QStringLiteral("Valid until %1. ")
                                                    .arg(QLocale(QLocale::English).toString(
                                                        expiryDate_,
                                                        QStringLiteral("d MMMM yyyy")))
                                              : QStringLiteral("The validity date "
                                                               "could not be read. ");
        if (expiryDate_.isValid() && expiryDate_ < QDate::currentDate()) {
            status_->setText(QStringLiteral("The published key has expired"));
            detail_->setText(expiryDescription +
                             QStringLiteral("It will not be applied."));
            applyButton_->setVisible(false);
            return;
        }

        if (installedKey == availableKey_) {
            status_->setText(QStringLiteral("MakeMKV is up to date"));
            detail_->setText(expiryDescription +
                             QStringLiteral("The latest published beta key "
                                            "is already installed."));
            applyButton_->setVisible(false);
            return;
        }

        status_->setText(QStringLiteral("A new beta key is available"));
        detail_->setText(
            expiryDescription +
            (installedKey.isEmpty()
                 ? QStringLiteral("No beta key is currently configured. "
                                  "Apply the key shown above to the target below.")
                 : QStringLiteral("The installed key differs from the key "
                                  "shown above. Review the target below, then "
                                  "apply it.")));
        applyButton_->setVisible(true);
        applyButton_->setEnabled(true);
        if (notifyIfNew) {
            notifyNewKey();
        }
    }

    void notifyNewKey() {
        if (!trayIcon_ || !QSystemTrayIcon::isSystemTrayAvailable()) {
            return;
        }
        QSettings preferences;
        const QString previouslyNotified =
            preferences.value(QStringLiteral("lastNotifiedKey")).toString();
        if (previouslyNotified == availableKey_) {
            return;
        }
        trayIcon_->showMessage(
            QStringLiteral("New MakeMKV beta key available"),
            QStringLiteral("Open MakeMKV AutoKey to review and apply it."),
            QSystemTrayIcon::Information, 10000);
        preferences.setValue(QStringLiteral("lastNotifiedKey"), availableKey_);
    }

    void chooseSettingsFolder() {
        const QString currentPath = KeyStore::settingsFilePath();
        const QString initialDirectory = currentPath.isEmpty()
                                             ? QDir::homePath()
                                             : QFileInfo(currentPath).absolutePath();
        const QString selectedDirectory = QFileDialog::getExistingDirectory(
            this, QStringLiteral("Choose MakeMKV settings folder"),
            initialDirectory);
        if (selectedDirectory.isEmpty()) {
            return;
        }

        KeyStore::setSettingsDirectory(selectedDirectory);
        updateDestinationLabel();
        if (!availableKey_.isEmpty()) {
            refreshInstalledKeyStatus();
        }
    }

    void applyLatestKey() {
        if (availableKey_.isEmpty()) {
            return;
        }
        if (expiryDate_.isValid() && expiryDate_ < QDate::currentDate()) {
            status_->setText(QStringLiteral("The published key has expired"));
            applyButton_->setVisible(false);
            return;
        }

        const auto answer = QMessageBox::question(
            this, QStringLiteral("Apply MakeMKV beta key"),
            QStringLiteral("This will update:\n\n%1\n\n"
                           "An existing app_Key value or settings.conf file "
                           "will be backed up first.")
                .arg(KeyStore::destination()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            return;
        }

        const KeyStore::ApplyResult result = KeyStore::apply(availableKey_);
        if (!result.success) {
            status_->setText(QStringLiteral("Could not apply the beta key"));
            detail_->setText(result.message);
            return;
        }

        status_->setText(QStringLiteral("Beta key applied"));
        detail_->setText(result.backupPath.isEmpty()
                             ? QStringLiteral("The latest key is installed. "
                                              "There was no existing key to back up.")
                             : QStringLiteral("The latest key is installed. "
                                              "Backup saved to %1")
                                   .arg(result.backupPath));
        applyButton_->setEnabled(false);
    }

    QNetworkAccessManager *networkManager_;
    QLabel *status_ = nullptr;
    QLabel *detail_ = nullptr;
    QLabel *destinationLabel_ = nullptr;
    QLineEdit *keyField_ = nullptr;
    QPushButton *checkButton_ = nullptr;
    QPushButton *applyButton_ = nullptr;
    QPushButton *chooseFolderButton_ = nullptr;
    QCheckBox *autoCheckBox_ = nullptr;
    QComboBox *scheduleInterval_ = nullptr;
    QTimer *autoCheckTimer_ = nullptr;
    QSystemTrayIcon *trayIcon_ = nullptr;
    QString availableKey_;
    QDate expiryDate_;
    bool checkInProgress_ = false;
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

    QSvgRenderer iconRenderer(QStringLiteral(":/branding/app_icon.svg"));
    QPixmap iconPixmap(256, 256);
    iconPixmap.fill(Qt::transparent);
    QPainter iconPainter(&iconPixmap);
    iconRenderer.render(&iconPainter, QRectF(0, 0, 256, 256));
    iconPainter.end();
    const QIcon appIcon(iconPixmap);
    application.setWindowIcon(appIcon);

    MainWindow window(appIcon);
    window.show();
    return application.exec();
}
