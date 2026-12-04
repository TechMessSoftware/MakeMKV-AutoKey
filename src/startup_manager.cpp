#include "startup_manager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QXmlStreamWriter>

namespace StartupManager {
namespace {

const QString kWindowsRunKey =
    QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");
const QString kApplicationKey = QStringLiteral("MakeMKV AutoKey");

#if defined(Q_OS_MACOS)
QString startupFilePath() {
    return QDir::home().filePath(
        QStringLiteral("Library/LaunchAgents/com.techmesssoftware.MakeMKV-AutoKey.plist"));
}
#elif defined(Q_OS_LINUX)
QString startupFilePath() {
    QString configHome = qEnvironmentVariable("XDG_CONFIG_HOME").trimmed();
    if (configHome.isEmpty()) {
        configHome = QDir::home().filePath(QStringLiteral(".config"));
    }
    return QDir(configHome).filePath(
        QStringLiteral("autostart/makemkv-autokey.desktop"));
}
#endif

#if !defined(Q_OS_WIN)
bool writeStartupFile(const QByteArray &contents, QString *errorMessage) {
    const QString path = startupFilePath();
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Could not create the startup folder.");
        }
        return false;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = file.errorString();
        }
        return false;
    }
    if (file.write(contents) != contents.size() || !file.commit()) {
        if (errorMessage) {
            *errorMessage = file.errorString();
        }
        return false;
    }
    return true;
}
#endif

}  // namespace

bool isEnabled() {
#if defined(Q_OS_WIN)
    QSettings settings(kWindowsRunKey, QSettings::NativeFormat);
    return settings.contains(kApplicationKey);
#elif defined(Q_OS_MACOS) || defined(Q_OS_LINUX)
    return QFileInfo::exists(startupFilePath());
#else
    return false;
#endif
}

bool setEnabled(bool enabled, QString *errorMessage) {
    if (errorMessage) {
        errorMessage->clear();
    }

#if defined(Q_OS_WIN)
    QSettings settings(kWindowsRunKey, QSettings::NativeFormat);
    if (enabled) {
        const QString executable = QDir::toNativeSeparators(
            QCoreApplication::applicationFilePath());
        settings.setValue(kApplicationKey,
                          QStringLiteral("\"%1\" --background").arg(executable));
    } else {
        settings.remove(kApplicationKey);
    }
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Could not update the Windows startup entry.");
        }
        return false;
    }
    return true;
#elif defined(Q_OS_MACOS)
    const QString path = startupFilePath();
    if (!enabled) {
        if (!QFile::exists(path) || QFile::remove(path)) {
            return true;
        }
        if (errorMessage) {
            *errorMessage = QStringLiteral("Could not remove the macOS startup entry.");
        }
        return false;
    }

    QByteArray contents;
    QXmlStreamWriter writer(&contents);
    writer.setAutoFormatting(true);
    writer.writeStartDocument();
    writer.writeStartElement(QStringLiteral("plist"));
    writer.writeAttribute(QStringLiteral("version"), QStringLiteral("1.0"));
    writer.writeStartElement(QStringLiteral("dict"));
    writer.writeTextElement(QStringLiteral("key"), QStringLiteral("Label"));
    writer.writeTextElement(QStringLiteral("string"),
                            QStringLiteral("com.techmesssoftware.MakeMKV-AutoKey"));
    writer.writeTextElement(QStringLiteral("key"),
                            QStringLiteral("ProgramArguments"));
    writer.writeStartElement(QStringLiteral("array"));
    writer.writeTextElement(QStringLiteral("string"),
                            QCoreApplication::applicationFilePath());
    writer.writeTextElement(QStringLiteral("string"), QStringLiteral("--background"));
    writer.writeEndElement();
    writer.writeTextElement(QStringLiteral("key"), QStringLiteral("RunAtLoad"));
    writer.writeEmptyElement(QStringLiteral("true"));
    writer.writeEndElement();
    writer.writeEndElement();
    writer.writeEndDocument();
    return writeStartupFile(contents, errorMessage);
#elif defined(Q_OS_LINUX)
    const QString path = startupFilePath();
    if (!enabled) {
        if (!QFile::exists(path) || QFile::remove(path)) {
            return true;
        }
        if (errorMessage) {
            *errorMessage = QStringLiteral("Could not remove the Linux startup entry.");
        }
        return false;
    }

    QString executable = QCoreApplication::applicationFilePath();
    executable.replace(QStringLiteral("\\"), QStringLiteral("\\\\"));
    executable.replace(QStringLiteral("\""), QStringLiteral("\\\""));
    executable.replace(QStringLiteral("$"), QStringLiteral("\\$"));
    executable.replace(QStringLiteral("`"), QStringLiteral("\\`"));
    const QByteArray contents = QStringLiteral(
        "[Desktop Entry]\nType=Application\nName=MakeMKV AutoKey\n"
        "Exec=\"%1\" --background\nX-GNOME-Autostart-enabled=true\n")
                                   .arg(executable).toUtf8();
    return writeStartupFile(contents, errorMessage);
#else
    if (errorMessage) {
        *errorMessage = QStringLiteral("Launch at startup is not supported on this platform.");
    }
    return false;
#endif
}

}  // namespace StartupManager
