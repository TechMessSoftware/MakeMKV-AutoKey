#include <QApplication>
#include <QAction>
#include <QCheckBox>
#include <QDate>
#include <QDateTime>
#include <QDesktopServices>
#include <QCloseEvent>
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
#include <QMenu>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPalette>
#include <QPainter>
#include <QPen>
#include <QPushButton>
#include <QPixmap>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QSignalBlocker>
#include <QSystemTrayIcon>
#include <QStringList>
#include <QTabWidget>
#include <QTextDocument>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QScrollArea>
#include <QUrlQuery>
#include <QUuid>

#include "key_store.h"
#include "startup_manager.h"

#ifndef APP_VERSION
#define APP_VERSION "0.1.0"
#endif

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
    QPushButton#secondary {
        background: #e6ebf0;
        color: #1769aa;
    }
    QPushButton:disabled {
        background: #aebdca;
        color: #f7f9fb;
    }
    QTabWidget::pane {
        background: transparent;
        border: none;
        margin-top: 8px;
    }
    QTabBar::tab {
        background: #e6ebf0;
        border-radius: 7px;
        color: #526273;
        margin-right: 6px;
        padding: 8px 18px;
    }
    QTabBar::tab:selected {
        background: #ffffff;
        color: #1769aa;
        font-weight: 600;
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

constexpr auto kAppUpdateApiUrl =
    "https://techmess.net/api/v1/apps/9f9986285721b3cbebc8dada09672ffa/releases";

struct AppRelease {
    QString version;
    QString notes;
    QUrl downloadUrl;
};

AppRelease parseRelease(const QJsonObject &object) {
    AppRelease release;
    release.version = object.value(QStringLiteral("version")).toString().trimmed();
    release.notes = object.value(QStringLiteral("notes")).toString().trimmed();

    const QString downloadUrl =
        object.value(QStringLiteral("downloadUrl")).toString().trimmed();
    if (downloadUrl.isEmpty()) {
        return release;
    }
    QUrl url(downloadUrl);
    if (url.isRelative()) {
        url = QUrl(QStringLiteral("https://techmess.net")).resolved(url);
    }
    if (url.isValid() && url.scheme() == QStringLiteral("https") &&
        !url.host().isEmpty()) {
        release.downloadUrl = url;
    }
    return release;
}

QPixmap makeKeyIcon(const QColor &color) {
    QPixmap icon(26, 26);
    icon.fill(Qt::transparent);
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(color, 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QRectF(2.5, 2.5, 10, 10));
    painter.drawLine(QPointF(10, 10), QPointF(22, 22));
    painter.drawLine(QPointF(14, 14), QPointF(11, 17));
    painter.drawLine(QPointF(18, 18), QPointF(15, 21));
    return icon;
}

bool isMakeMKVInstalled() {
#if defined(Q_OS_WIN)
    const QStringList candidates = {
        QStandardPaths::findExecutable(QStringLiteral("makemkv.exe")),
        QDir(qEnvironmentVariable("ProgramFiles"))
            .filePath(QStringLiteral("MakeMKV/makemkv.exe")),
        QDir(qEnvironmentVariable("ProgramFiles(x86)"))
            .filePath(QStringLiteral("MakeMKV/makemkv.exe"))};
    for (const QString &candidate : candidates) {
        if (!candidate.isEmpty() && QFileInfo::exists(candidate)) {
            return true;
        }
    }
    return false;
#elif defined(Q_OS_MACOS)
    const QStringList candidates = {
        QStringLiteral("/Applications/MakeMKV.app"),
        QDir::home().filePath(QStringLiteral("Applications/MakeMKV.app")),
        QStandardPaths::findExecutable(QStringLiteral("makemkv"))};
    for (const QString &candidate : candidates) {
        if (!candidate.isEmpty() && QFileInfo::exists(candidate)) {
            return true;
        }
    }
    return false;
#else
    return !QStandardPaths::findExecutable(QStringLiteral("makemkv")).isEmpty();
#endif
}

QUrl makeMKVDownloadUrl() {
#if defined(Q_OS_LINUX)
    return QUrl(QStringLiteral(
        "https://www.makemkv.com/forum/viewtopic.php?f=3&t=224"));
#else
    return QUrl(QStringLiteral("https://www.makemkv.com/download/"));
#endif
}

QString makeMKVDownloadButtonText() {
#if defined(Q_OS_LINUX)
    return QStringLiteral("Linux install guide");
#else
    return QStringLiteral("Download MakeMKV");
#endif
}

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(const QIcon &appIcon)
        : networkManager_(new QNetworkAccessManager(this)) {
        setWindowTitle(QStringLiteral("MakeMKV AutoKey"));
        setWindowIcon(appIcon);
        setMinimumSize(600, 540);
        resize(620, 600);

        auto *root = new QWidget(this);
        auto *layout = new QVBoxLayout(root);
        layout->setContentsMargins(24, 20, 24, 20);
        layout->setSpacing(12);

        auto *brand = new QLabel(root);
        brand->setFixedSize(536, 125);
        const QPixmap bannerPixmap(QStringLiteral(":/branding/banner.png"));
        brand->setPixmap(bannerPixmap.scaled(
            brand->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        brand->setAlignment(Qt::AlignCenter);
        layout->addWidget(brand, 0, Qt::AlignHCenter);

        auto *tabs = new QTabWidget(root);
        auto *homePage = new QWidget(tabs);
        auto *homeLayout = new QVBoxLayout(homePage);
        homeLayout->setContentsMargins(0, 8, 0, 0);
        homeLayout->setSpacing(12);

        auto *statusCard = new QFrame(homePage);
        statusCard->setObjectName(QStringLiteral("statusCard"));
        auto *statusLayout = new QVBoxLayout(statusCard);
        statusLayout->setContentsMargins(20, 18, 20, 18);
        statusLayout->setSpacing(9);
        auto *section = new QLabel(QStringLiteral("BETA KEY"), statusCard);
        section->setObjectName(QStringLiteral("section"));
        status_ = new QLabel(QStringLiteral("Latest key not checked"), statusCard);
        status_->setObjectName(QStringLiteral("status"));
        detail_ = new QLabel(QStringLiteral("Check for the latest published key."),
                             statusCard);
        detail_->setObjectName(QStringLiteral("detail"));
        detail_->setWordWrap(true);
        lastCheckedLabel_ = new QLabel(QStringLiteral("Last checked: never"),
                                       statusCard);
        lastCheckedLabel_->setObjectName(QStringLiteral("detail"));
        lastPulledLabel_ = new QLabel(QStringLiteral("Last key pulled: never"),
                                      statusCard);
        lastPulledLabel_->setObjectName(QStringLiteral("detail"));
        keyField_ = new QLineEdit(statusCard);
        keyField_->setObjectName(QStringLiteral("keyValue"));
        keyField_->setReadOnly(true);
        keyField_->setVisible(false);
        auto *statusRow = new QHBoxLayout();
        statusIcon_ = new QLabel(statusCard);
        statusIcon_->setFixedSize(28, 28);
        statusIcon_->setAlignment(Qt::AlignCenter);
        statusIcon_->setPixmap(makeKeyIcon(QColor(QStringLiteral("#1769aa"))));
        status_->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
        statusRow->addWidget(statusIcon_);
        statusRow->addWidget(status_, 1);
        statusLayout->addWidget(section);
        statusLayout->addLayout(statusRow);
        statusLayout->addWidget(detail_);
        statusLayout->addWidget(lastCheckedLabel_);
        statusLayout->addWidget(lastPulledLabel_);
        statusLayout->addWidget(keyField_);
        homeLayout->addWidget(statusCard);

        auto *installCard = new QFrame(homePage);
        installCard->setObjectName(QStringLiteral("statusCard"));
        auto *installLayout = new QHBoxLayout(installCard);
        installLayout->setContentsMargins(18, 12, 18, 12);
        installLayout->setSpacing(10);
        auto *installStatus = new QLabel(installCard);
        const bool makeMKVInstalled = isMakeMKVInstalled();
        if (makeMKVInstalled) {
            installStatus->setText(QStringLiteral("✓ MakeMKV detected"));
            installStatus->setStyleSheet(QStringLiteral("color: #238636; font-weight: 600;"));
        } else {
            installStatus->setText(QStringLiteral("MakeMKV not detected"));
            installStatus->setObjectName(QStringLiteral("detail"));
        }
        installLayout->addWidget(installStatus, 1);
        auto *downloadButton = new QPushButton(makeMKVDownloadButtonText(), installCard);
        downloadButton->setObjectName(QStringLiteral("secondary"));
        downloadButton->setVisible(!makeMKVInstalled);
        connect(downloadButton, &QPushButton::clicked, this, [this] {
            if (!QDesktopServices::openUrl(makeMKVDownloadUrl())) {
                QMessageBox::warning(
                    this, QStringLiteral("Could not open download page"),
                    QStringLiteral("Open the MakeMKV download page in your browser."));
            }
        });
        installLayout->addWidget(downloadButton);
        homeLayout->addWidget(installCard);

        auto *actionRow = new QHBoxLayout();
        actionRow->setSpacing(10);
        checkButton_ = new QPushButton(QStringLiteral("Check for key"), homePage);
        checkButton_->setObjectName(QStringLiteral("secondary"));
        applyButton_ = new QPushButton(QStringLiteral("Apply key"), homePage);
        applyButton_->setVisible(false);
        actionRow->addWidget(checkButton_, 1);
        actionRow->addWidget(applyButton_, 1);
        homeLayout->addLayout(actionRow);
        homeLayout->addStretch(1);
        tabs->addTab(homePage, QStringLiteral("Home"));

        auto *settingsPage = new QWidget(tabs);
        auto *settingsLayout = new QVBoxLayout(settingsPage);
        settingsLayout->setContentsMargins(0, 8, 0, 0);
        settingsLayout->setSpacing(12);

        auto *scheduleCard = new QFrame(settingsPage);
        scheduleCard->setObjectName(QStringLiteral("statusCard"));
        auto *scheduleLayout = new QVBoxLayout(scheduleCard);
        scheduleLayout->setContentsMargins(20, 18, 20, 18);
        scheduleLayout->setSpacing(10);
        auto *scheduleTitle = new QLabel(QStringLiteral("Automatic updates"),
                                         scheduleCard);
        scheduleTitle->setObjectName(QStringLiteral("status"));
        autoCheckBox_ = new QCheckBox(QStringLiteral("Check on launch"),
                                      scheduleCard);
        autoApplyCheckBox_ = new QCheckBox(
            QStringLiteral("Apply new keys automatically"), scheduleCard);
        scheduleLayout->addWidget(scheduleTitle);
        autoCheckBox_->setText(QStringLiteral("Check for key on launch"));
        scheduleLayout->addWidget(autoCheckBox_);
        scheduleLayout->addWidget(autoApplyCheckBox_);
        settingsLayout->addWidget(scheduleCard);

        auto *appUpdateCard = new QFrame(settingsPage);
        appUpdateCard->setObjectName(QStringLiteral("statusCard"));
        auto *appUpdateLayout = new QVBoxLayout(appUpdateCard);
        appUpdateLayout->setContentsMargins(20, 18, 20, 18);
        appUpdateLayout->setSpacing(10);
        auto *appUpdateTitle = new QLabel(QStringLiteral("Application updates"),
                                          appUpdateCard);
        appUpdateTitle->setObjectName(QStringLiteral("status"));
        appUpdateStatusLabel_ = new QLabel(appUpdateCard);
        appUpdateStatusLabel_->setObjectName(QStringLiteral("detail"));
        appUpdateStatusLabel_->setStyleSheet(
            QStringLiteral("font-weight: 600; color: #17212b;"));
        appUpdateDetailsLabel_ = new QLabel(
            QStringLiteral("Checks for a new version when the app opens."),
            appUpdateCard);
        appUpdateDetailsLabel_->setObjectName(QStringLiteral("detail"));
        appUpdateDetailsLabel_->setWordWrap(true);
        appUpdateDetailsLabel_->setTextFormat(Qt::PlainText);
        appUpdateLastCheckedLabel_ = new QLabel(
            QStringLiteral("Last checked: never"), appUpdateCard);
        appUpdateLastCheckedLabel_->setObjectName(QStringLiteral("detail"));
        auto *appUpdateButtons = new QHBoxLayout();
        checkAppUpdatesButton_ = new QPushButton(
            QStringLiteral("Check for updates"), appUpdateCard);
        checkAppUpdatesButton_->setObjectName(QStringLiteral("secondary"));
        downloadAppUpdateButton_ = new QPushButton(
            QStringLiteral("Download update"), appUpdateCard);
        downloadAppUpdateButton_->setVisible(false);
        appUpdateButtons->addWidget(checkAppUpdatesButton_);
        appUpdateButtons->addWidget(downloadAppUpdateButton_);
        appUpdateButtons->addStretch(1);
        appUpdateLayout->addWidget(appUpdateTitle);
        appUpdateLayout->addWidget(appUpdateStatusLabel_);
        appUpdateLayout->addWidget(appUpdateDetailsLabel_);
        appUpdateLayout->addWidget(appUpdateLastCheckedLabel_);
        appUpdateLayout->addLayout(appUpdateButtons);
        settingsLayout->addWidget(appUpdateCard);

        auto *backgroundCard = new QFrame(settingsPage);
        backgroundCard->setObjectName(QStringLiteral("statusCard"));
        auto *backgroundLayout = new QVBoxLayout(backgroundCard);
        backgroundLayout->setContentsMargins(20, 18, 20, 18);
        backgroundLayout->setSpacing(10);
        auto *backgroundTitle = new QLabel(QStringLiteral("Background"),
                                           backgroundCard);
        backgroundTitle->setObjectName(QStringLiteral("status"));
        launchAtStartupCheckBox_ = new QCheckBox(
            QStringLiteral("Start with system"), backgroundCard);
        closeToTrayCheckBox_ = new QCheckBox(
            QStringLiteral("Keep running when closed"), backgroundCard);
        backgroundLayout->addWidget(backgroundTitle);
        backgroundLayout->addWidget(launchAtStartupCheckBox_);
        backgroundLayout->addWidget(closeToTrayCheckBox_);
        settingsLayout->addWidget(backgroundCard);

        auto *locationCard = new QFrame(settingsPage);
        locationCard->setObjectName(QStringLiteral("statusCard"));
        auto *locationLayout = new QVBoxLayout(locationCard);
        locationLayout->setContentsMargins(20, 18, 20, 18);
        locationLayout->setSpacing(10);
        auto *locationTitle = new QLabel(QStringLiteral("MakeMKV key location"),
                                         locationCard);
        locationTitle->setObjectName(QStringLiteral("status"));
        destinationLabel_ = new QLabel(locationCard);
        destinationLabel_->setObjectName(QStringLiteral("detail"));
        destinationLabel_->setWordWrap(true);
        chooseFolderButton_ = new QPushButton(QStringLiteral("Choose folder…"),
                                              locationCard);
#if defined(Q_OS_WIN)
        chooseFolderButton_->setVisible(false);
#else
        connect(chooseFolderButton_, &QPushButton::clicked,
                this, [this] { chooseSettingsFolder(); });
#endif
        locationLayout->addWidget(locationTitle);
        locationLayout->addWidget(destinationLabel_);
        locationLayout->addWidget(chooseFolderButton_, 0, Qt::AlignLeft);
        settingsLayout->addWidget(locationCard);
        settingsLayout->addStretch(1);
        auto *settingsScrollArea = new QScrollArea(tabs);
        settingsScrollArea->setFrameShape(QFrame::NoFrame);
        settingsScrollArea->setWidgetResizable(true);
        settingsScrollArea->setWidget(settingsPage);
        tabs->addTab(settingsScrollArea, QStringLiteral("Settings"));

        auto *aboutPage = new QWidget(tabs);
        auto *aboutLayout = new QVBoxLayout(aboutPage);
        aboutLayout->setContentsMargins(0, 8, 0, 0);
        auto *aboutCard = new QFrame(aboutPage);
        aboutCard->setObjectName(QStringLiteral("statusCard"));
        auto *aboutCardLayout = new QVBoxLayout(aboutCard);
        aboutCardLayout->setContentsMargins(20, 18, 20, 18);
        aboutCardLayout->setSpacing(10);
        auto *aboutTitle = new QLabel(QStringLiteral("About MakeMKV AutoKey"),
                                      aboutCard);
        aboutTitle->setObjectName(QStringLiteral("status"));
        auto *aboutDescription = new QLabel(
            QStringLiteral("Keeps your MakeMKV beta key up to date."), aboutCard);
        aboutDescription->setObjectName(QStringLiteral("detail"));
        auto *aboutVersion = new QLabel(
            QStringLiteral("Version %1 · Open source")
                .arg(QStringLiteral(APP_VERSION)),
            aboutCard);
        aboutVersion->setObjectName(QStringLiteral("detail"));
        aboutCardLayout->addWidget(aboutTitle);
        aboutCardLayout->addWidget(aboutDescription);
        aboutCardLayout->addWidget(aboutVersion);
        aboutLayout->addWidget(aboutCard);
        aboutLayout->addStretch(1);
        tabs->addTab(aboutPage, QStringLiteral("About"));
        layout->addWidget(tabs, 1);

        setCentralWidget(root);

        connect(checkButton_, &QPushButton::clicked,
                this, [this] { checkForKey(); });
        connect(applyButton_, &QPushButton::clicked,
                this, [this] { applyLatestKey(); });
        connect(checkAppUpdatesButton_, &QPushButton::clicked,
                this, [this] { checkForAppUpdates(); });
        connect(downloadAppUpdateButton_, &QPushButton::clicked,
                this, [this] {
                    if (!appUpdateDownloadUrl_.isEmpty() &&
                        !QDesktopServices::openUrl(appUpdateDownloadUrl_)) {
                        QMessageBox::warning(
                            this, QStringLiteral("Could not open update"),
                            QStringLiteral("Open the update download link in your browser."));
                    }
                });
        QSettings preferences;
        autoCheckBox_->setChecked(
            preferences.value(QStringLiteral("automaticChecksEnabled"), true)
                .toBool());
        launchAtStartupCheckBox_->setChecked(StartupManager::isEnabled());
        closeToTrayCheckBox_->setChecked(
            preferences.value(QStringLiteral("closeToTrayEnabled"), false)
                .toBool());
        const bool trayAvailable = QSystemTrayIcon::isSystemTrayAvailable();
        closeToTrayCheckBox_->setEnabled(trayAvailable);
        if (!trayAvailable) {
            closeToTrayCheckBox_->setToolTip(
                QStringLiteral("A system tray is not available."));
        }
        autoApplyCheckBox_->setChecked(
            preferences.value(QStringLiteral("automaticApplyEnabled"), false)
                .toBool());
        displayLastChecked(
            preferences.value(QStringLiteral("lastCheckedAt")).toDateTime());
        displayLastPulled(
            preferences.value(QStringLiteral("lastPulledKeyAt")).toDateTime());
        restoreAppUpdateDetails(preferences);
        connect(launchAtStartupCheckBox_, &QCheckBox::toggled,
                this, [this](bool enabled) {
                    QString error;
                    if (!StartupManager::setEnabled(enabled, &error)) {
                        const QSignalBlocker blocker(launchAtStartupCheckBox_);
                        launchAtStartupCheckBox_->setChecked(!enabled);
                        QMessageBox::warning(
                            this, QStringLiteral("Startup setting not changed"),
                            error);
                    }
                });
        connect(closeToTrayCheckBox_, &QCheckBox::toggled,
                this, [](bool enabled) {
                    QSettings settings;
                    settings.setValue(QStringLiteral("closeToTrayEnabled"), enabled);
                });
        connect(autoApplyCheckBox_, &QCheckBox::toggled,
                this, [](bool enabled) {
                    QSettings settings;
                    settings.setValue(QStringLiteral("automaticApplyEnabled"),
                                      enabled);
                });
        connect(autoCheckBox_, &QCheckBox::toggled,
                this, [](bool enabled) {
                    QSettings settings;
                    settings.setValue(QStringLiteral("automaticChecksEnabled"),
                                      enabled);
                });
        if (QSystemTrayIcon::isSystemTrayAvailable()) {
            trayIcon_ = new QSystemTrayIcon(
                appIcon, this);
            trayIcon_->setToolTip(QStringLiteral("MakeMKV AutoKey"));
            auto *trayMenu = new QMenu(this);
            auto *showAction = trayMenu->addAction(QStringLiteral("Open"));
            connect(showAction, &QAction::triggered, this, [this] {
                showNormal();
                raise();
                activateWindow();
            });
            trayMenu->addSeparator();
            auto *quitAction = trayMenu->addAction(QStringLiteral("Quit"));
            connect(quitAction, &QAction::triggered,
                    qApp, &QApplication::quit);
            trayIcon_->setContextMenu(trayMenu);
            connect(trayIcon_, &QSystemTrayIcon::activated, this,
                    [this](QSystemTrayIcon::ActivationReason reason) {
                        if (reason == QSystemTrayIcon::Trigger ||
                            reason == QSystemTrayIcon::DoubleClick) {
                            showNormal();
                            raise();
                            activateWindow();
                        }
                    });
            trayIcon_->show();
        }
        updateDestinationLabel();
        QTimer::singleShot(0, this, [this] {
            if (autoCheckBox_->isChecked()) {
                checkForKey(true);
            }
            checkForAppUpdates();
        });
    }

protected:
    void closeEvent(QCloseEvent *event) override {
        if (closeToTrayCheckBox_ && closeToTrayCheckBox_->isChecked() &&
            trayIcon_ && QSystemTrayIcon::isSystemTrayAvailable()) {
            hide();
            event->ignore();
            return;
        }
        QMainWindow::closeEvent(event);
    }

private:
    void displayAppUpdateLastChecked(const QDateTime &checkedAt) {
        if (!checkedAt.isValid()) {
            appUpdateLastCheckedLabel_->setText(
                QStringLiteral("Last checked: never"));
            return;
        }
        const QString formatted = QLocale(QLocale::English)
                                      .toString(checkedAt.toLocalTime(),
                                                QStringLiteral("d MMM yyyy, HH:mm"));
        appUpdateLastCheckedLabel_->setText(
            QStringLiteral("Last checked: %1").arg(formatted));
    }

    void restoreAppUpdateDetails(const QSettings &preferences) {
        displayAppUpdateLastChecked(
            preferences.value(QStringLiteral("appUpdateLastCheckedAt")).toDateTime());

        if (!preferences.contains(QStringLiteral("appUpdateAvailable"))) {
            appUpdateStatusLabel_->setText(
                QStringLiteral("Installed version: %1").arg(QStringLiteral(APP_VERSION)));
            return;
        }

        AppRelease release;
        release.version = preferences
                              .value(QStringLiteral("appUpdateVersion"))
                              .toString();
        release.notes = preferences
                            .value(QStringLiteral("appUpdateNotes"))
                            .toString();
        const QUrl cachedDownloadUrl(
            preferences.value(QStringLiteral("appUpdateDownloadUrl")).toString());
        if (cachedDownloadUrl.isValid() &&
            cachedDownloadUrl.scheme() == QStringLiteral("https") &&
            !cachedDownloadUrl.host().isEmpty()) {
            release.downloadUrl = cachedDownloadUrl;
        }
        displayAppUpdateResult(
            preferences.value(QStringLiteral("appUpdateAvailable")).toBool(),
            release);
    }

    void displayAppUpdateResult(bool updateAvailable,
                                const AppRelease &release) {
        if (updateAvailable) {
            appUpdateStatusLabel_->setText(
                release.version.isEmpty()
                    ? QStringLiteral("An update is available")
                    : QStringLiteral("Version %1 is available").arg(release.version));
            appUpdateStatusLabel_->setStyleSheet(
                QStringLiteral("font-weight: 600; color: #1769aa;"));
        } else {
            appUpdateStatusLabel_->setText(
                QStringLiteral("App is up to date ✓"));
            appUpdateStatusLabel_->setStyleSheet(
                QStringLiteral("font-weight: 600; color: #238636;"));
        }

        QString details = release.notes;
        if (details.size() > 1200) {
            details = details.left(1200).trimmed() + QStringLiteral("…");
        }
        if (details.isEmpty()) {
            details = updateAvailable
                          ? QStringLiteral("A new release is ready.")
                          : QStringLiteral("You are running version %1.")
                                .arg(QStringLiteral(APP_VERSION));
        }
        if (updateAvailable && release.downloadUrl.isEmpty()) {
            details += QStringLiteral("\n\nThe release download is not available yet.");
        }
        appUpdateDetailsLabel_->setText(details);
        appUpdateDownloadUrl_ = release.downloadUrl;
        downloadAppUpdateButton_->setVisible(
            updateAvailable && !appUpdateDownloadUrl_.isEmpty());
        if (updateAvailable && !release.version.isEmpty()) {
            downloadAppUpdateButton_->setText(
                QStringLiteral("Download %1").arg(release.version));
        } else {
            downloadAppUpdateButton_->setText(QStringLiteral("Download update"));
        }
    }

    void checkForAppUpdates() {
        if (appUpdateCheckInProgress_) {
            return;
        }
        appUpdateCheckInProgress_ = true;
        checkAppUpdatesButton_->setEnabled(false);
        checkAppUpdatesButton_->setText(QStringLiteral("Checking…"));
        appUpdateStatusLabel_->setText(QStringLiteral("Checking for updates…"));
        appUpdateStatusLabel_->setStyleSheet(
            QStringLiteral("font-weight: 600; color: #17212b;"));
        appUpdateDetailsLabel_->setText(
            QStringLiteral("Installed version: %1").arg(QStringLiteral(APP_VERSION)));

        QSettings preferences;
        QString installId = preferences
                                .value(QStringLiteral("appUpdateInstallId"))
                                .toString()
                                .trimmed();
        if (installId.isEmpty()) {
            installId = QUuid::createUuid().toString(QUuid::WithoutBraces);
            preferences.setValue(QStringLiteral("appUpdateInstallId"), installId);
        }

        QUrl endpoint(QString::fromLatin1(kAppUpdateApiUrl));
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("environment"), QStringLiteral("production"));
        query.addQueryItem(QStringLiteral("channel"), QStringLiteral("stable"));
        query.addQueryItem(QStringLiteral("installId"), installId);
        query.addQueryItem(QStringLiteral("currentVersion"),
                           QStringLiteral(APP_VERSION));
        endpoint.setQuery(query);

        QNetworkRequest request(endpoint);
        request.setHeader(QNetworkRequest::UserAgentHeader,
                          QStringLiteral("MakeMKV-AutoKey/%1")
                              .arg(QStringLiteral(APP_VERSION)));
        request.setRawHeader("Accept", "application/json");
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                             QNetworkRequest::NoLessSafeRedirectPolicy);
        auto *reply = networkManager_->get(request);
        QTimer::singleShot(16000, reply, [reply] {
            if (reply->isRunning()) {
                reply->abort();
            }
        });

        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            const auto networkError = reply->error();
            const QString networkErrorText = reply->errorString();
            const QByteArray responseBody = reply->readAll();
            reply->deleteLater();

            appUpdateCheckInProgress_ = false;
            checkAppUpdatesButton_->setEnabled(true);
            checkAppUpdatesButton_->setText(QStringLiteral("Check for updates"));
            const QDateTime checkedAt = QDateTime::currentDateTime();
            displayAppUpdateLastChecked(checkedAt);
            QSettings preferences;
            preferences.setValue(QStringLiteral("appUpdateLastCheckedAt"), checkedAt);

            if (networkError != QNetworkReply::NoError) {
                appUpdateStatusLabel_->setText(
                    QStringLiteral("Could not check for app updates"));
                appUpdateStatusLabel_->setStyleSheet(
                    QStringLiteral("font-weight: 600; color: #b42318;"));
                appUpdateDetailsLabel_->setText(networkErrorText);
                downloadAppUpdateButton_->setVisible(false);
                return;
            }

            QJsonParseError parseError;
            const QJsonDocument response =
                QJsonDocument::fromJson(responseBody, &parseError);
            if (parseError.error != QJsonParseError::NoError ||
                !response.isObject() ||
                !response.object().value(QStringLiteral("updateAvailable")).isBool()) {
                appUpdateStatusLabel_->setText(
                    QStringLiteral("Could not read app update information"));
                appUpdateStatusLabel_->setStyleSheet(
                    QStringLiteral("font-weight: 600; color: #b42318;"));
                appUpdateDetailsLabel_->setText(
                    parseError.error == QJsonParseError::NoError
                        ? QStringLiteral("The update service returned an unexpected response.")
                        : parseError.errorString());
                downloadAppUpdateButton_->setVisible(false);
                return;
            }

            const QJsonObject responseObject = response.object();
            const bool updateAvailable =
                responseObject.value(QStringLiteral("updateAvailable")).toBool();
            const QJsonObject releaseObject =
                responseObject.value(QStringLiteral("release")).toObject();
            const AppRelease release = parseRelease(releaseObject);
            preferences.setValue(QStringLiteral("appUpdateAvailable"),
                                 updateAvailable);
            preferences.setValue(QStringLiteral("appUpdateVersion"), release.version);
            preferences.setValue(QStringLiteral("appUpdateNotes"), release.notes);
            preferences.setValue(QStringLiteral("appUpdateDownloadUrl"),
                                 release.downloadUrl.toString());
            displayAppUpdateResult(updateAvailable, release);
        });
    }

    void displayLastChecked(const QDateTime &checkedAt) {
        if (!checkedAt.isValid()) {
            lastCheckedLabel_->setText(QStringLiteral("Last checked: never"));
            return;
        }
        const QString formatted = QLocale(QLocale::English)
                                      .toString(checkedAt.toLocalTime(),
                                                QStringLiteral("d MMM yyyy, HH:mm"));
        lastCheckedLabel_->setText(
            QStringLiteral("Last checked: %1").arg(formatted));
    }

    void displayLastPulled(const QDateTime &pulledAt) {
        if (!pulledAt.isValid()) {
            lastPulledLabel_->setText(QStringLiteral("Last key pulled: never"));
            return;
        }
        const QString formatted = QLocale(QLocale::English)
                                      .toString(pulledAt.toLocalTime(),
                                                QStringLiteral("d MMM yyyy, HH:mm"));
        lastPulledLabel_->setText(
            QStringLiteral("Last key pulled: %1").arg(formatted));
    }

    void checkForKey(bool automatic = false) {
        if (checkInProgress_) {
            return;
        }
        checkInProgress_ = true;
        checkButton_->setEnabled(false);
        checkButton_->setText(QStringLiteral("Checking…"));
        status_->setStyleSheet(QString{});
        statusIcon_->setPixmap(makeKeyIcon(QColor(QStringLiteral("#1769aa"))));
        status_->setText(QStringLiteral("Checking…"));
        detail_->setText(QStringLiteral("Fetching the latest beta key."));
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

            const QDateTime checkedAt = QDateTime::currentDateTime();
            QSettings history;
            history.setValue(QStringLiteral("lastCheckedAt"), checkedAt);
            displayLastChecked(checkedAt);

            checkInProgress_ = false;
            checkButton_->setEnabled(true);
            checkButton_->setText(QStringLiteral("Check for key"));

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
                detail_->setText(QStringLiteral("No beta key found on the forum."));
                return;
            }

            keyField_->setText(match.captured(0));
            keyField_->setVisible(true);
            availableKey_ = match.captured(0);
            const QString previousPulledKey =
                history.value(QStringLiteral("lastPulledKey")).toString();
            keyChangedSinceLastPull_ = !previousPulledKey.isEmpty() &&
                                       previousPulledKey != availableKey_;
            history.setValue(QStringLiteral("lastPulledKey"), availableKey_);
            history.setValue(QStringLiteral("lastPulledKeyAt"), checkedAt);
            if (keyChangedSinceLastPull_) {
                history.setValue(QStringLiteral("lastPulledKeyChangedAt"), checkedAt);
            }
            displayLastPulled(checkedAt);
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
        destinationLabel_->setText(target);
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
                                              ? QStringLiteral("Valid until %1")
                                                    .arg(QLocale(QLocale::English).toString(
                                                        expiryDate_,
                                                        QStringLiteral("d MMMM yyyy")))
                                              : QStringLiteral("Expiry date unavailable");
        if (expiryDate_.isValid() && expiryDate_ < QDate::currentDate()) {
            status_->setText(QStringLiteral("The published key has expired"));
            detail_->setText(QStringLiteral("Expired %1").arg(
                QLocale(QLocale::English).toString(
                    expiryDate_, QStringLiteral("d MMMM yyyy"))));
            applyButton_->setVisible(false);
            return;
        }

        const QString publicationNote = keyChangedSinceLastPull_
                                            ? QStringLiteral("Published key changed. ")
                                            : QString{};
        if (installedKey == availableKey_) {
            status_->setText(QStringLiteral("MakeMKV Key is up to date ✓"));
            status_->setStyleSheet(QStringLiteral("color: #238636;"));
            statusIcon_->setPixmap(makeKeyIcon(QColor(QStringLiteral("#238636"))));
            detail_->setText(publicationNote + expiryDescription);
            applyButton_->setVisible(false);
            return;
        }

        status_->setStyleSheet(QString{});
        statusIcon_->setPixmap(makeKeyIcon(QColor(QStringLiteral("#1769aa"))));
        status_->setText(QStringLiteral("A new beta key is available"));
        detail_->setText(publicationNote + expiryDescription);
        applyButton_->setVisible(true);
        applyButton_->setEnabled(true);
        const bool appliedAutomatically = autoApplyCheckBox_->isChecked()
                                              ? applyLatestKey(true)
                                              : false;
        if (notifyIfNew && !appliedAutomatically) {
            notifyNewKey();
        }
    }

    void notifyNewKey(bool applied = false) {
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
            applied ? QStringLiteral("MakeMKV beta key updated")
                    : QStringLiteral("New MakeMKV beta key available"),
            applied
                ? QStringLiteral("Restart MakeMKV if it was already open.")
                : QStringLiteral("Open MakeMKV AutoKey to see the latest key status."),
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

    bool applyLatestKey(bool automatic = false) {
        if (availableKey_.isEmpty()) {
            return false;
        }
        if (expiryDate_.isValid() && expiryDate_ < QDate::currentDate()) {
            status_->setText(QStringLiteral("The published key has expired"));
            applyButton_->setVisible(false);
            return false;
        }

        if (!automatic) {
            const auto answer = QMessageBox::question(
                this, QStringLiteral("Apply MakeMKV beta key"),
                QStringLiteral("This will update:\n\n%1\n\n"
                               "An existing key will be backed up first.")
                    .arg(KeyStore::destination()),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (answer != QMessageBox::Yes) {
                return false;
            }
        }

        const KeyStore::ApplyResult result = KeyStore::apply(availableKey_);
        if (!result.success) {
            status_->setText(result.message.startsWith(QStringLiteral("Could not verify"))
                                 ? QStringLiteral("Key saved, but not verified")
                                 : QStringLiteral("Could not apply the beta key"));
            detail_->setText(result.message);
            return false;
        }

        status_->setText(QStringLiteral("Beta key applied"));
        const QString restartReminder =
            QStringLiteral("Restart MakeMKV if it was already open.");
        detail_->setText(result.backupPath.isEmpty()
                             ? QStringLiteral("%1 %2")
                                   .arg(result.message, restartReminder)
                             : QStringLiteral("%1 %2 Backup saved to %3")
                                   .arg(result.message, restartReminder,
                                        result.backupPath));
        applyButton_->setEnabled(false);
        applyButton_->setVisible(false);
        if (automatic) {
            notifyNewKey(true);
        }
        return true;
    }

    QNetworkAccessManager *networkManager_;
    QLabel *status_ = nullptr;
    QLabel *statusIcon_ = nullptr;
    QLabel *detail_ = nullptr;
    QLabel *lastCheckedLabel_ = nullptr;
    QLabel *lastPulledLabel_ = nullptr;
    QLabel *destinationLabel_ = nullptr;
    QLineEdit *keyField_ = nullptr;
    QPushButton *checkButton_ = nullptr;
    QPushButton *applyButton_ = nullptr;
    QPushButton *chooseFolderButton_ = nullptr;
    QCheckBox *autoCheckBox_ = nullptr;
    QCheckBox *autoApplyCheckBox_ = nullptr;
    QCheckBox *launchAtStartupCheckBox_ = nullptr;
    QCheckBox *closeToTrayCheckBox_ = nullptr;
    QSystemTrayIcon *trayIcon_ = nullptr;
    QLabel *appUpdateStatusLabel_ = nullptr;
    QLabel *appUpdateDetailsLabel_ = nullptr;
    QLabel *appUpdateLastCheckedLabel_ = nullptr;
    QPushButton *checkAppUpdatesButton_ = nullptr;
    QPushButton *downloadAppUpdateButton_ = nullptr;
    QUrl appUpdateDownloadUrl_;
    QString availableKey_;
    QDate expiryDate_;
    bool keyChangedSinceLastPull_ = false;
    bool checkInProgress_ = false;
    bool appUpdateCheckInProgress_ = false;
};

}  // namespace

int main(int argc, char *argv[]) {
    QApplication::setStyle(QStringLiteral("Fusion"));
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("MakeMKV AutoKey"));
    application.setOrganizationName(QStringLiteral("MakeMKV AutoKey"));
    application.setApplicationVersion(QStringLiteral(APP_VERSION));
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

    const QIcon appIcon(QStringLiteral(":/branding/app_icon.png"));
    application.setWindowIcon(appIcon);

    MainWindow window(appIcon);
    const bool startHidden = application.arguments().contains(
                                 QStringLiteral("--background")) &&
                             QSystemTrayIcon::isSystemTrayAvailable();
    if (!startHidden) {
        window.show();
    }
    return application.exec();
}
