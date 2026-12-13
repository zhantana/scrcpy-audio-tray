#include "AdbClient.h"

#include <QFileInfo>
#include <QHostAddress>
#include <QRegularExpression>
#include <utility>

namespace {
QRegularExpression versionPattern() {
    return QRegularExpression(
        QStringLiteral("^Version\\s+([0-9]+\\.[0-9]+\\.[0-9]+)"),
        QRegularExpression::MultilineOption);
}

QRegularExpression protocolPattern() {
    return QRegularExpression(
        QStringLiteral("Android Debug Bridge version\\s+([0-9]+\\.[0-9]+\\.[0-9]+)"),
        QRegularExpression::CaseInsensitiveOption);
}

bool validPort(const QString &text) {
    bool ok = false;
    const uint port = text.toUInt(&ok);
    return ok && port > 0 && port <= 65535;
}

bool isAdbExecutableName(const QFileInfo &file) {
#if defined(Q_OS_WIN)
    return file.fileName().compare(QStringLiteral("adb.exe"), Qt::CaseInsensitive) == 0;
#else
    return file.fileName() == QStringLiteral("adb");
#endif
}

bool validDnsName(const QString &host) {
    if (host.size() > 253 || host.isEmpty()) return false;
    static const QRegularExpression labelPattern(
        QStringLiteral("^[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?$"));
    const QStringList labels = host.split(QLatin1Char('.'));
    for (const QString &label : labels) {
        if (!labelPattern.match(label).hasMatch()) return false;
    }
    return true;
}
}

AdbClient::AdbClient(AdbBinaryInfo binary, AdbRunner runner)
    : m_binary(std::move(binary)),
      m_runner(std::move(runner)) {
    const QFileInfo file(m_binary.executablePath);
    if (!m_binary.validated) {
        m_error = m_binary.validationError.isEmpty()
            ? QStringLiteral("ADB binary has not been validated")
            : m_binary.validationError;
    } else if (!file.isAbsolute() || !file.exists() || !file.isFile()
               || !isAdbExecutableName(file)) {
        m_error = QStringLiteral("ADB executable must be an existing absolute adb binary path");
    }
}

bool AdbClient::isReady() const {
    return m_error.isEmpty() && m_binary.validated;
}

QString AdbClient::errorString() const {
    return m_error;
}

const AdbBinaryInfo &AdbClient::binaryInfo() const {
    return m_binary;
}

AdbBinaryInfo AdbClient::probe(const QString &executablePath, const AdbRunner &runner,
                               const std::atomic_bool *cancellation) {
    AdbBinaryInfo info;
    const QFileInfo file(executablePath);
    if (!file.isAbsolute() || !file.exists() || !file.isFile()
        || !isAdbExecutableName(file)) {
        info.validationError = QStringLiteral("ADB path must be an existing absolute adb executable");
        return info;
    }
#if defined(Q_OS_WIN)
    if (file.suffix().compare(QStringLiteral("exe"), Qt::CaseInsensitive) != 0) {
        info.validationError = QStringLiteral("Windows ADB binary must be an .exe file");
        return info;
    }
#else
    if (!file.isExecutable()) {
        info.validationError = QStringLiteral("ADB file is not executable");
        return info;
    }
#endif

    AdbCommand command;
    command.executablePath = file.absoluteFilePath();
    command.arguments = {QStringLiteral("--version")};
    // Version probing is a one-shot validation step; never let an unvalidated
    // candidate executable create persistent descendants.
    command.processTreePolicy = ProcessTreePolicy::TerminateTree;
    command.timeoutMs = 5000;
    command.maxStdoutBytes = 32 * 1024;
    command.maxStderrBytes = 32 * 1024;
    const AdbResult result = runner.run(command, cancellation);
    if (!result.succeeded()) {
        info.validationError = result.errorString.isEmpty()
            ? QStringLiteral("ADB version probe failed with exit code %1").arg(result.exitCode)
            : result.errorString;
        return info;
    }

    info.rawVersionOutput = QString::fromUtf8(result.standardOutput).trimmed();
    const auto protocolMatch = protocolPattern().match(info.rawVersionOutput);
    const auto platformMatch = versionPattern().match(info.rawVersionOutput);
    if (!protocolMatch.hasMatch() || !platformMatch.hasMatch()) {
        info.validationError = QStringLiteral("Unrecognized ADB version output");
        return info;
    }

    info.executablePath = file.absoluteFilePath();
    info.source = QStringLiteral("explicit-path");
    info.protocolVersion = protocolMatch.captured(1);
    info.platformToolsVersion = platformMatch.captured(1);
    info.validated = true;
    return info;
}

AdbResult AdbClient::validationFailure(const QString &message) {
    AdbResult result;
    result.errorString = message;
    return result;
}

AdbResult AdbClient::run(const QStringList &arguments,
                         const std::atomic_bool *cancellation) const {
    if (!isReady()) return validationFailure(m_error);

    AdbCommand command;
    command.executablePath = m_binary.executablePath;
    command.arguments = arguments;
    // ADB client commands may bootstrap the shared detached Windows server.
    command.processTreePolicy = ProcessTreePolicy::PreservePersistentChildren;
    return m_runner.run(command, cancellation);
}

AdbResult AdbClient::version(const std::atomic_bool *cancellation) const {
    return run({QStringLiteral("--version")}, cancellation);
}

AdbResult AdbClient::devices(const std::atomic_bool *cancellation) const {
    return run({QStringLiteral("devices"), QStringLiteral("-l")}, cancellation);
}

AdbResult AdbClient::mdnsServices(const std::atomic_bool *cancellation) const {
    return run({QStringLiteral("mdns"), QStringLiteral("services")}, cancellation);
}

AdbResult AdbClient::startServer(const std::atomic_bool *cancellation) const {
    return run({QStringLiteral("start-server")}, cancellation);
}

AdbResult AdbClient::connect(const QString &endpoint, const std::atomic_bool *cancellation) const {
    if (!isValidEndpoint(endpoint))
        return validationFailure(QStringLiteral("Invalid ADB endpoint; expected host:port"));
    return run({QStringLiteral("connect"), endpoint.trimmed()}, cancellation);
}

AdbResult AdbClient::pair(const QString &endpoint, const QString &pairingCode,
                          const std::atomic_bool *cancellation) const {
    if (!isValidEndpoint(endpoint))
        return validationFailure(QStringLiteral("Invalid ADB pairing endpoint"));
    if (!isValidPairingCode(pairingCode))
        return validationFailure(QStringLiteral("Pairing code must contain exactly six ASCII digits"));
    return run({QStringLiteral("pair"), endpoint.trimmed(), pairingCode}, cancellation);
}

AdbResult AdbClient::disconnect(const QString &endpoint, const std::atomic_bool *cancellation) const {
    if (!isValidEndpoint(endpoint))
        return validationFailure(QStringLiteral("Invalid ADB disconnect endpoint"));
    return run({QStringLiteral("disconnect"), endpoint.trimmed()}, cancellation);
}

AdbResult AdbClient::getState(const QString &serial, const std::atomic_bool *cancellation) const {
    if (!isValidSerial(serial))
        return validationFailure(QStringLiteral("Invalid ADB serial"));
    return run({QStringLiteral("-s"), serial, QStringLiteral("get-state")}, cancellation);
}

bool AdbClient::isValidEndpoint(const QString &endpoint) {
    const QString value = endpoint.trimmed();
    if (value.isEmpty() || value.size() > 320 || value.contains(QRegularExpression(QStringLiteral("[\\s\\x00-\\x1F]"))))
        return false;

    static const QRegularExpression ipv6Pattern(
        QStringLiteral("^\\[([^\\]]+)\\]:(\\d{1,5})$"));
    const auto ipv6Match = ipv6Pattern.match(value);
    if (ipv6Match.hasMatch()) {
        if (!validPort(ipv6Match.captured(2))) return false;
        QHostAddress address;
        return address.setAddress(ipv6Match.captured(1))
            && address.protocol() == QAbstractSocket::IPv6Protocol;
    }

    static const QRegularExpression hostPortPattern(
        QStringLiteral("^([^:]+):(\\d{1,5})$"));
    const auto hostPortMatch = hostPortPattern.match(value);
    if (!hostPortMatch.hasMatch() || !validPort(hostPortMatch.captured(2)))
        return false;

    const QString host = hostPortMatch.captured(1);
    QHostAddress address;
    if (address.setAddress(host))
        return address.protocol() == QAbstractSocket::IPv4Protocol;
    return validDnsName(host);
}

bool AdbClient::isValidPairingCode(const QString &pairingCode) {
    if (pairingCode.size() != 6) return false;
    for (const QChar ch : pairingCode) {
        if (ch < QLatin1Char('0') || ch > QLatin1Char('9')) return false;
    }
    return true;
}

bool AdbClient::isValidSerial(const QString &serial) {
    if (serial.isEmpty() || serial.size() > 256 || serial != serial.trimmed()
        || serial.startsWith(QLatin1Char('-'))) {
        return false;
    }
    static const QRegularExpression serialPattern(QStringLiteral("^[A-Za-z0-9._:-]+$"));
    return serialPattern.match(serial).hasMatch();
}
