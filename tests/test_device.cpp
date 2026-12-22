#include "swapitech/device.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

namespace {
const QByteArray descriptor = QByteArray::fromHex(
    "05010906a1018503050719e029e71500250195087501810295067508150026ff00"
    "0507190029e78100c0050c0901a101850219002a9c021500269c02950175108100c0"
    "0600ff0901a1018506150026ff00092f950275088102c00601ff0901a10185071500"
    "26ff00092095077508b102c005010980a10185081981298315002501750195038102"
    "95058101c0");

bool put(const QString &path, const QByteArray &data)
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return false;
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

struct Fixture {
    QTemporaryDir temporary;
    QString root = temporary.path() + "/sys";
    QString parent = root + "/devices/pci/usb1/1-7";
    QString interface = parent + "/1-7:1.1";
    QString hid = interface + "/0003:30FA:1701.0004";

    bool create(const QByteArray &productId = "1701\n")
    {
        return QDir().mkpath(root + "/bus/hid/devices")
            && put(parent + "/idVendor", "30fa\n")
            && put(parent + "/idProduct", productId)
            && put(parent + "/product", "INSTANT USB GAMING MOUSE\n")
            && put(parent + "/bcdDevice", "0100\n")
            && put(interface + "/bInterfaceNumber", "01\n")
            && put(hid + "/uevent", "HID_ID=0003:000030FA:00001701\n")
            && put(hid + "/report_descriptor", descriptor)
            && QFile::link(hid, root + "/bus/hid/devices/0003:30FA:1701.0004");
    }
};
}

class DeviceTest : public QObject {
    Q_OBJECT
private slots:
    void exactMouseAndSeparateKeyboard()
    {
        Fixture f;
        QVERIFY(f.create());
        const QString keyboard = f.root + "/devices/pci/usb1/1-8/1-8:1.1/0003:30FA:2350.0005";
        QVERIFY(put(keyboard + "/uevent", "HID_ID=0003:000030FA:00002350\n"));
        // Even identical layout/vendor strings cannot turn a keyboard into a mouse.
        QVERIFY(put(keyboard + "/report_descriptor", descriptor));
        QVERIFY(QFile::link(keyboard, f.root + "/bus/hid/devices/0003:30FA:2350.0005"));
        const auto found = swapitech::discoverMouse(f.root);
        QCOMPARE(found.size(), 1);
        QVERIFY(found.first().compatible);
        QCOMPARE(found.first().interfaceNumber, QString("01"));
        QCOMPARE(found.first().usbParent, f.parent);
        QVERIFY(!found.first().descriptorSha256.isEmpty());
    }

    void sameVendorWrongProductExcluded()
    {
        Fixture f;
        QVERIFY(f.create("2350\n"));
        QVERIFY(swapitech::discoverMouse(f.root).isEmpty());
    }

    void wrongHidIdentityExcluded()
    {
        Fixture f;
        QVERIFY(f.create());
        QVERIFY(put(f.hid + "/uevent", "HID_ID=0003:000030FA:00002350\n"));
        QVERIFY(swapitech::discoverMouse(f.root).isEmpty());
    }

    void unknownDescriptorIsNotCompatible()
    {
        Fixture f;
        QVERIFY(f.create());
        QByteArray changed = descriptor;
        changed[109] = char(0x06);
        QVERIFY(put(f.hid + "/report_descriptor", changed));
        const auto found = swapitech::discoverMouse(f.root);
        QCOMPARE(found.size(), 1);
        QVERIFY(!found.first().compatible);
        QVERIFY(!found.first().reason.isEmpty());
    }

    void unknownRevisionIsNotCompatible()
    {
        Fixture f;
        QVERIFY(f.create());
        QVERIFY(put(f.parent + "/bcdDevice", "0200\n"));
        const auto found = swapitech::discoverMouse(f.root);
        QCOMPARE(found.size(), 1);
        QVERIFY(!found.first().compatible);
    }

    void wrongInterfaceExcluded()
    {
        Fixture f;
        QVERIFY(f.create());
        QVERIFY(put(f.interface + "/bInterfaceNumber", "00\n"));
        QVERIFY(swapitech::discoverMouse(f.root).isEmpty());
    }

    void escapedSymlinkExcluded()
    {
        Fixture f;
        QVERIFY(QDir().mkpath(f.root + "/bus/hid/devices"));
        const QString outside = f.temporary.path() + "/outside";
        QVERIFY(put(outside + "/uevent", "HID_ID=0003:000030FA:00001701\n"));
        QVERIFY(QFile::link(outside, f.root + "/bus/hid/devices/0003:30FA:1701.0004"));
        QVERIFY(swapitech::discoverMouse(f.root).isEmpty());
    }

    void oversizedDescriptorBlocked()
    {
        Fixture f;
        QVERIFY(f.create());
        QVERIFY(put(f.hid + "/report_descriptor", QByteArray(8192, 'a')));
        const auto found = swapitech::discoverMouse(f.root);
        QCOMPARE(found.size(), 1);
        QVERIFY(!found.first().compatible);
    }

    void disconnectedWorks()
    {
        QTemporaryDir f;
        QVERIFY(swapitech::discoverMouse(f.path()).isEmpty());
        QVERIFY(swapitech::deviceSummary({}).contains("not detected"));
        QVERIFY(swapitech::deviceSummary({}).contains("unavailable"));
        QString error;
        QVERIFY(!swapitech::matchesConfigurationDescriptor({}, &error));
        QVERIFY(!error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(DeviceTest)
#include "test_device.moc"
