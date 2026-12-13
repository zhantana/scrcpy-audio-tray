#include "AdbDeviceParser.h"

#include <QRegularExpression>
#include <QStringList>
#include <utility>

namespace {
QStringList splitFields(const QString &line) {
    return line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
}

bool isHeaderOrStatusLine(const QString &line) {
    return line.isEmpty()
        || line.startsWith(QStringLiteral("List of devices attached"), Qt::CaseInsensitive)
        || line.startsWith(QStringLiteral("List of discovered mdns services"), Qt::CaseInsensitive)
        || line.startsWith(QStringLiteral("No services found"), Qt::CaseInsensitive);
}
}

AdbDevicesParseResult AdbDeviceParser::parseDevices(const QByteArray &output) {
    AdbDevicesParseResult result;
    const QString text = QString::fromUtf8(output);
    const QStringList lines = text.split(QLatin1Char('\n'));

    for (qsizetype index = 0; index < lines.size(); ++index) {
        const QString raw = lines.at(index).trimmed();
        if (isHeaderOrStatusLine(raw)) continue;

        QStringList fields = splitFields(raw);
        if (fields.size() < 2) {
            result.diagnostics.push_back({
                static_cast<int>(index + 1),
                QStringLiteral("Expected serial and state columns"),
                raw
            });
            continue;
        }

        AdbDeviceRecord record;
        record.identity.serial = fields.at(0);
        record.state = fields.at(1);
        record.source = QStringLiteral("adb-devices");
        record.rawLine = raw;

        qsizetype metadataStart = 2;
        if (record.state.compare(QStringLiteral("no"), Qt::CaseInsensitive) == 0
            && fields.size() > 2
            && fields.at(2).compare(QStringLiteral("permissions"), Qt::CaseInsensitive) == 0) {
            record.state = QStringLiteral("no permissions");
            metadataStart = 3;
        }

        for (qsizetype fieldIndex = metadataStart; fieldIndex < fields.size(); ++fieldIndex) {
            const QString &field = fields.at(fieldIndex);
            const qsizetype separator = field.indexOf(QLatin1Char(':'));
            if (separator <= 0) {
                result.diagnostics.push_back({
                    static_cast<int>(index + 1),
                    QStringLiteral("Ignored malformed metadata token"),
                    field
                });
                continue;
            }
            const QString key = field.left(separator);
            const QString value = field.mid(separator + 1);
            record.metadata.insert(key, value);
        }

        record.identity.transportId = record.metadata.value(QStringLiteral("transport_id"));
        record.identity.model = record.metadata.value(QStringLiteral("model"));
        if (record.identity.serial.contains(QLatin1Char(':'))) {
            record.identity.endpoint = record.identity.serial;
            record.identity.transportKind = TransportKind::Tcp;
        } else if (record.metadata.contains(QStringLiteral("usb"))) {
            record.identity.transportKind = TransportKind::Usb;
        } else {
            record.identity.transportKind = TransportKind::Unknown;
        }

        result.devices.push_back(std::move(record));
    }

    return result;
}

AdbMdnsParseResult AdbDeviceParser::parseMdnsServices(const QByteArray &output) {
    AdbMdnsParseResult result;
    const QString text = QString::fromUtf8(output);
    const QStringList lines = text.split(QLatin1Char('\n'));

    for (qsizetype index = 0; index < lines.size(); ++index) {
        const QString raw = lines.at(index).trimmed();
        if (isHeaderOrStatusLine(raw)) continue;

        const QStringList fields = splitFields(raw);
        if (fields.size() < 3) {
            result.diagnostics.push_back({
                static_cast<int>(index + 1),
                QStringLiteral("Expected service instance, type and endpoint"),
                raw
            });
            continue;
        }

        AdbMdnsServiceRecord service;
        service.serviceInstance = fields.at(0);
        service.serviceType = fields.at(1);
        service.endpoint = fields.at(2);
        service.identity.mdnsServiceInstance = service.serviceInstance;
        service.identity.endpoint = service.endpoint;
        service.identity.transportKind = TransportKind::Mdns;
        service.rawLine = raw;
        result.services.push_back(std::move(service));
    }

    return result;
}
