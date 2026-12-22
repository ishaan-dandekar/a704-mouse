#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

namespace swapitech {

struct MouseDevice {
    QString hidPath;
    QString usbParent;
    QString interfaceNumber;
    QString product;
    QString revision;
    QString descriptorSha256;
    bool compatible = false;
    QString reason;
};

// Metadata only: reads the exact target's cached sysfs attributes/descriptors.
// Never opens /dev/hidraw, /dev/input or /dev/bus/usb.
QVector<MouseDevice> discoverMouse(const QString &sysfsRoot = "/sys");
QString deviceSummary(const QVector<MouseDevice> &devices);
bool matchesConfigurationDescriptor(const QByteArray &descriptor, QString *error = nullptr);

} // namespace swapitech
