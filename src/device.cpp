#include "swapitech/device.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

namespace swapitech {
namespace {

QByteArray readAttribute(const QString &path, qint64 limit = 256)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QByteArray data = file.read(limit + 1);
    return data.size() > limit ? QByteArray{} : data;
}

// Exact interface-1 descriptor observed on the target, revision 0100, on Ubuntu.
// Deliberately a layout allowlist, rather than a guess from VID/PID or class.
QByteArray examinedDescriptor()
{
    return QByteArray::fromHex(
        "05010906a1018503050719e029e71500250195087501810295067508150026ff00"
        "0507190029e78100c0050c0901a101850219002a9c021500269c02950175108100c0"
        "0600ff0901a1018506150026ff00092f950275088102c00601ff0901a10185071500"
        "26ff00092095077508b102c005010980a10185081981298315002501750195038102"
        "95058101c0");
}

bool inside(const QString &path, const QString &directory)
{
    return path.startsWith(directory + QDir::separator());
}

} // namespace

bool matchesConfigurationDescriptor(const QByteArray &descriptor, QString *error)
{
    const bool matches = descriptor == examinedDescriptor();
    if (error)
        *error = matches ? QString{} : QStringLiteral("HID layout differs from the examined mouse revision. Hardware settings are unknown.");
    return matches;
}

QVector<MouseDevice> discoverMouse(const QString &sysfsRoot)
{
    QVector<MouseDevice> result;
    const QString root = QFileInfo(sysfsRoot).canonicalFilePath();
    if (root.isEmpty())
        return result;
    const QString devicesRoot = root + "/devices";
    const QDir hidBus(root + "/bus/hid/devices");
    const QRegularExpression target("^0003:30FA:1701\\.[0-9A-F]+$", QRegularExpression::CaseInsensitiveOption);
    for (const QFileInfo &entry : hidBus.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::Name)) {
        if (!target.match(entry.fileName()).hasMatch())
            continue;
        const QString path = entry.canonicalFilePath();
        if (!inside(path, devicesRoot))
            continue;
        const QByteArray uevent = readAttribute(path + "/uevent", 4096);
        if (!uevent.split('\n').contains("HID_ID=0003:000030FA:00001701"))
            continue;
        const QString interfacePath = QFileInfo(path).dir().absolutePath();
        // Other devices and the ordinary pointer interface are never opened or
        // read as input streams. Only cached metadata of this parent is used.
        const QString interface = QString::fromLatin1(readAttribute(interfacePath + "/bInterfaceNumber").trimmed());
        if (interface != "01")
            continue;
        const QString parent = QFileInfo(interfacePath).dir().absolutePath();
        if (!inside(parent, devicesRoot)
            || readAttribute(parent + "/idVendor").trimmed().toLower() != "30fa"
            || readAttribute(parent + "/idProduct").trimmed().toLower() != "1701")
            continue;
        MouseDevice device;
        device.hidPath = path;
        device.usbParent = parent;
        device.interfaceNumber = interface;
        device.product = QString::fromUtf8(readAttribute(parent + "/product").trimmed());
        device.revision = QString::fromLatin1(readAttribute(parent + "/bcdDevice").trimmed());
        const QByteArray descriptor = readAttribute(path + "/report_descriptor", 4096);
        device.descriptorSha256 = QString::fromLatin1(QCryptographicHash::hash(descriptor, QCryptographicHash::Sha256).toHex());
        device.compatible = matchesConfigurationDescriptor(descriptor, &device.reason) && device.revision == "0100";
        if (device.compatible)
            device.reason = "Examined descriptor found. Settings have not been read from the mouse.";
        else if (device.reason.isEmpty())
            device.reason = "USB revision differs from the examined 0100 unit. Settings are unknown.";
        result.append(device);
    }
    return result;
}

QString deviceSummary(const QVector<MouseDevice> &devices)
{
    if (devices.isEmpty())
        return "Swapitech Fighter (30fa:1701) not detected in sysfs.\nProfiles can be edited while disconnected.\nHardware writes are unavailable in this version.";
    QStringList lines;
    lines << "Mouse-only metadata inspection: 30fa:1701"
          << "No device nodes or input streams are opened. Hardware writes are unavailable.";
    for (const MouseDevice &device : devices) {
        lines << QString("\n%1 · revision %2 · USB interface %3").arg(device.product, device.revision, device.interfaceNumber)
              << "USB parent: " + device.usbParent
              << "HID path: " + device.hidPath
              << "Descriptor SHA-256: " + device.descriptorSha256
              << device.reason;
    }
    return lines.join('\n');
}

} // namespace swapitech
