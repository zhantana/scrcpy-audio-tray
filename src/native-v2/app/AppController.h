#pragma once

#include <QObject>
#include <QString>

class AppController final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString applicationVersion READ applicationVersion CONSTANT)
    Q_PROPERTY(QString connectionStatus READ connectionStatus CONSTANT)
    Q_PROPERTY(QString sessionStatus READ sessionStatus CONSTANT)

public:
    explicit AppController(QObject *parent = nullptr);

    [[nodiscard]] QString applicationVersion() const;
    [[nodiscard]] QString connectionStatus() const;
    [[nodiscard]] QString sessionStatus() const;
};
