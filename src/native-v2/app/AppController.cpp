#include "AppController.h"

AppController::AppController(QObject *parent)
    : QObject(parent) {
}

QString AppController::applicationVersion() const {
    return QStringLiteral("3.0.0");
}

QString AppController::connectionStatus() const {
    return QStringLiteral("No device connected");
}

QString AppController::sessionStatus() const {
    return QStringLiteral("No active session");
}
