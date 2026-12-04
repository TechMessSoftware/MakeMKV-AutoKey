#pragma once

#include <QString>

namespace StartupManager {

bool isEnabled();
bool setEnabled(bool enabled, QString *errorMessage = nullptr);

}  // namespace StartupManager
