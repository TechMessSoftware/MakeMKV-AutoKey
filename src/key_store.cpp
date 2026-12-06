#include "key_store.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>

namespace KeyStore {
namespace {

const QString kSettingsDirectoryPreference =
    QStringLiteral("makeMkvSettingsDirectory");
const QString kRegistryPath =
    QStringLiteral("HKEY_CURRENT_USER\\Software\\MakeMKV");
const QString kRegistryValue = QStringLiteral("app_Key");

QString backupFilePath(const QString &name) {
    const QString backupDirectory = QDir(
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                        .filePath(QStringLiteral("backups"));
    if (!QDir().mkpath(backupDirectory)) {
        return {};
    }

    const QString timestamp = QDateTime::currentDateTime().toString(
        QStringLiteral("yyyyMMdd-HHmmss-zzz"));
    return QDir(backupDirectory).filePath(
        QStringLiteral("%1-%2.txt").arg(name, timestamp));
}

bool saveKeyBackup(const QString &key, QString *path, QString *error) {
    const QString target = backupFilePath(QStringLiteral("app_Key"));
    if (target.isEmpty()) {
        *error = QStringLiteral("Could not create the backup folder.");
        return false;
    }

    QSaveFile backup(target);
    if (!backup.open(QIODevice::WriteOnly | QIODevice::Text)) {
        *error = backup.errorString();
        return false;
    }
    const QByteArray contents = key.toUtf8();
    if (backup.write(contents) != contents.size() || !backup.commit()) {
        *error = backup.errorString();
        return false;
    }
    *path = target;
    return true;
}

QStringList candidateSettingsFiles() {
    const QString home = QDir::homePath();
    QStringList candidates;

#if defined(Q_OS_MACOS)
    candidates << QDir(home).filePath(QStringLiteral("Library/MakeMKV/settings.conf"));
#elif defined(Q_OS_LINUX)
    const QString xdgConfigHome = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (!xdgConfigHome.isEmpty()) {
        candidates << QDir(xdgConfigHome).filePath(
            QStringLiteral("MakeMKV/settings.conf"));
    }
    candidates << QDir(home).filePath(QStringLiteral(".MakeMKV/settings.conf"));
    candidates << QDir(home).filePath(
        QStringLiteral(".config/MakeMKV/settings.conf"));
#else
    candidates << QDir(home).filePath(QStringLiteral(".MakeMKV/settings.conf"));
#endif

    return candidates;
}

QString defaultSettingsFile() {
    const QStringList candidates = candidateSettingsFiles();
    for (const QString &candidate : candidates) {
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
    return candidates.isEmpty() ? QString{} : candidates.constFirst();
}

ApplyResult verifySavedKey(const QString &key, const QString &backupPath) {
    QString readError;
    const QString savedKey = currentKey(&readError);
    if (!readError.isEmpty()) {
        return {false,
                QStringLiteral("Could not verify the saved key: %1").arg(readError),
                backupPath};
    }
    if (savedKey != key) {
        return {false, QStringLiteral("Could not verify the saved key: the saved value did not match."),
                backupPath};
    }
    return {true, QStringLiteral("The key was saved and verified."), backupPath};
}

}  // namespace

QString settingsFilePath() {
#if defined(Q_OS_WIN)
    return {};
#else
    QSettings preferences;
    const QString customDirectory =
        preferences.value(kSettingsDirectoryPreference).toString().trimmed();
    if (!customDirectory.isEmpty()) {
        return QDir(customDirectory).filePath(QStringLiteral("settings.conf"));
    }
    return defaultSettingsFile();
#endif
}

QString destination() {
#if defined(Q_OS_WIN)
    return QStringLiteral("Windows registry: %1\\%2")
        .arg(kRegistryPath, kRegistryValue);
#else
    return settingsFilePath();
#endif
}

QString currentKey(QString *errorMessage) {
    if (errorMessage) {
        errorMessage->clear();
    }

#if defined(Q_OS_WIN)
    QSettings settings(kRegistryPath, QSettings::NativeFormat);
    const QString value = settings.value(kRegistryValue).toString();
    if (settings.status() != QSettings::NoError && errorMessage) {
        *errorMessage = QStringLiteral("Could not read the MakeMKV registry setting.");
    }
    return value;
#else
    const QString path = settingsFilePath();
    QFile file(path);
    if (!file.exists()) {
        return {};
    }
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = file.errorString();
        }
        return {};
    }

    static const QRegularExpression keyLine(
        QStringLiteral(R"REGEX(^\s*app_Key\s*=\s*"?([^"\r\n]*)"?\s*$)REGEX"));
    while (!file.atEnd()) {
        const auto match = keyLine.match(QString::fromUtf8(file.readLine()));
        if (match.hasMatch()) {
            return match.captured(1).trimmed();
        }
    }
    return {};
#endif
}

void setSettingsDirectory(const QString &directory) {
#if !defined(Q_OS_WIN)
    QSettings preferences;
    const QString cleanedDirectory = directory.trimmed().isEmpty()
                                         ? QString{}
                                         : QDir::cleanPath(directory.trimmed());
    if (cleanedDirectory.isEmpty()) {
        preferences.remove(kSettingsDirectoryPreference);
    } else {
        preferences.setValue(kSettingsDirectoryPreference, cleanedDirectory);
    }
    preferences.sync();
#else
    Q_UNUSED(directory);
#endif
}

ApplyResult apply(const QString &key) {
    static const QRegularExpression validKey(
        QStringLiteral(R"(^T-[A-Za-z0-9_]{50,100}$)"));
    if (!validKey.match(key).hasMatch()) {
        return {false, QStringLiteral("The key format is not valid."), {}};
    }

#if defined(Q_OS_WIN)
    QString readError;
    const QString previousKey = currentKey(&readError);
    if (!readError.isEmpty()) {
        return {false, readError, {}};
    }

    QString backupPath;
    if (!previousKey.isEmpty()) {
        QString backupError;
        if (!saveKeyBackup(previousKey, &backupPath, &backupError)) {
            return {false, QStringLiteral("Could not back up the existing key: %1")
                                 .arg(backupError), {}};
        }
    }

    QSettings settings(kRegistryPath, QSettings::NativeFormat);
    settings.setValue(kRegistryValue, key);
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        return {false, QStringLiteral("Could not write the MakeMKV registry setting."),
                backupPath};
    }
    return verifySavedKey(key, backupPath);
#else
    const QString path = settingsFilePath();
    const QFileInfo fileInfo(path);
    if (!QDir().mkpath(fileInfo.absolutePath())) {
        return {false, QStringLiteral("Could not create the MakeMKV settings folder."),
                {}};
    }

    QString backupPath;
    if (fileInfo.exists()) {
        const QString timestamp = QDateTime::currentDateTime().toString(
            QStringLiteral("yyyyMMdd-HHmmss-zzz"));
        backupPath = path + QStringLiteral(".backup-") + timestamp;
        if (!QFile::copy(path, backupPath)) {
            return {false, QStringLiteral("Could not back up the existing settings file."),
                    {}};
        }
    }

    QStringList lines;
    if (fileInfo.exists()) {
        QFile existing(path);
        if (!existing.open(QIODevice::ReadOnly)) {
            return {false, existing.errorString(), backupPath};
        }
        lines = QString::fromUtf8(existing.readAll()).split(QLatin1Char('\n'));
    }

    const QString keySetting = QStringLiteral("app_Key = \"%1\"").arg(key);
    static const QRegularExpression keyLine(
        QStringLiteral(R"(^\s*app_Key\s*=.*$)"));
    bool replaced = false;
    for (qsizetype index = 0; index < lines.size(); ++index) {
        if (!keyLine.match(lines.at(index)).hasMatch()) {
            continue;
        }
        if (!replaced) {
            lines[index] = keySetting;
            replaced = true;
        } else {
            lines.removeAt(index);
            --index;
        }
    }
    if (!replaced) {
        lines.append(keySetting);
    }

    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return {false, output.errorString(), backupPath};
    }
    const QByteArray contents = (lines.join(QLatin1Char('\n')) + QLatin1Char('\n'))
                                    .toUtf8();
    if (output.write(contents) != contents.size() || !output.commit()) {
        return {false, output.errorString(), backupPath};
    }
    return verifySavedKey(key, backupPath);
#endif
}

}  // namespace KeyStore
