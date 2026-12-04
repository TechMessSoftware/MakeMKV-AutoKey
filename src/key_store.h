#pragma once

#include <QString>

namespace KeyStore {

struct ApplyResult {
    bool success = false;
    QString message;
    QString backupPath;
};

QString destination();
QString settingsFilePath();
QString currentKey(QString *errorMessage = nullptr);
void setSettingsDirectory(const QString &directory);
ApplyResult apply(const QString &key);

}  // namespace KeyStore
