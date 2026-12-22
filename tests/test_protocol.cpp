#include "swapitech/protocol.h"

#include <QFile>
#include <QRegularExpression>
#include <QtTest>

using namespace swapitech;
#ifndef PROJECT_SOURCE_DIR
#define PROJECT_SOURCE_DIR "."
#endif

class ProtocolTest : public QObject {
    Q_OBJECT
private:
    QVector<QByteArray> capturedReports() {
        QFile file(QStringLiteral(PROJECT_SOURCE_DIR "/windows/live-dpi/set-feature-reports.tsv"));
        if (!file.open(QIODevice::ReadOnly)) return {};
        QVector<QByteArray> reports;
        const auto lines=file.readAll().split('\n');
        for(qsizetype i=1;i<lines.size();++i) {
            const auto fields=lines[i].trimmed().split('\t');
            if(fields.size()<4) continue;
            const auto bytes=QByteArray::fromHex(fields[3]);
            if(bytes.size()!=8) return {};
            reports.append(bytes);
        }
        return reports;
    }
private slots:
    void completeCapturedDpiBatches() {
        const auto fixture=capturedReports();QCOMPARE(fixture.size(),36);
        auto restored=defaultWorkspace().profiles[0];auto changed=restored;changed.dpi[0]=2400;
        const auto changedPreview=dpiReports(changed);const auto restoredPreview=dpiReports(restored);
        QCOMPARE(changedPreview.size(),8);QCOMPARE(restoredPreview.size(),8);
        // Compare every stage's pair against both complete captured Apply batches.
        for(int i=0;i<8;++i) {
            QCOMPARE(changedPreview[i].bytes,fixture[9+i]);
            QCOMPARE(restoredPreview[i].bytes,fixture[27+i]);
            QVERIFY(changedPreview[i].evidence.contains("Exact bytes"));
        }
        QCOMPARE(changedPreview[0].bytes,QByteArray::fromHex("070910c80f000000"));
        QCOMPARE(restoredPreview[0].bytes,QByteArray::fromHex("070910a80f000000"));
        QCOMPARE(changedPreview[1].bytes,restoredPreview[1].bytes);
    }

    void discreteChoicesMatchRetainedCatalog() {
        QFile file(QStringLiteral(PROJECT_SOURCE_DIR "/windows/protocol-catalog.md"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto catalog=QString::fromUtf8(file.readAll());
        QRegularExpression row("^\\| [0-9]+ \\| [0-9A-F]{2} \\| ([0-9]+) \\|$",QRegularExpression::MultilineOption);
        auto matches=row.globalMatch(catalog);QVector<int> documented;
        while(matches.hasNext()) documented.append(matches.next().captured(1).toInt());
        QCOMPARE(documented.size(),19);QCOMPARE(dpiChoices(),documented);
    }

    void highEncodingAndDisabledStagesAreExplicitlyUntested() {
        auto profile=defaultWorkspace().profiles[0];
        profile.dpi={{8800,8800,8800,8800}};profile.activeStage=3;profile.enabled={{false,false,false,true}};
        QString error;const auto reports=dpiReports(profile,&error);
        QVERIFY(error.isEmpty());QCOMPARE(reports.size(),8);
        QCOMPARE(reports[0].bytes,QByteArray::fromHex("0709534808000000"));
        QCOMPARE(reports[1].bytes,QByteArray::fromHex("0709130008000000"));
        QCOMPARE(reports[6].bytes,QByteArray::fromHex("0709534b08000000"));
        QCOMPARE(reports[7].bytes,QByteArray::fromHex("0709130308000000"));
        for(const auto &r:reports) QVERIFY(r.evidence.contains("Static formula only"));
    }

    void contextualLightingMatchesCapturedBytes() {
        const auto fixture=capturedReports();QCOMPARE(fixture.size(),36);
        auto profile=defaultWorkspace().profiles[0];QString error;
        const auto staticReport=lightingReport(profile,15,&error);
        QVERIFY(error.isEmpty());QCOMPARE(staticReport.bytes,fixture[17]);QCOMPARE(staticReport.bytes,fixture[35]);
        profile.lighting="off";
        const auto off=lightingReport(profile,2,&error);
        QCOMPARE(off.bytes,QByteArray::fromHex("07137f1702000000"));
        QVERIFY(off.evidence.contains("not been tested"));
        QVERIFY(lightingReport(profile,0,&error).bytes.isEmpty());QVERIFY(!error.isEmpty());
        QVERIFY(lightingReport(profile,16,&error).bytes.isEmpty());QVERIFY(!error.isEmpty());
    }

    void previewsRemainPartialAndCannotWrite() {
        auto profile=defaultWorkspace().profiles[0];
        profile.buttons[1]="macro";profile.fireIntervalMs=300;
        profile.macros={{"Draft",1,{{"delay",0,15}}}};
        const auto preview=previewProfile(profile);
        QVERIFY(!preview.hardwareWritable);QCOMPARE(preview.reports.size(),9);
        for(const auto &r:preview.reports) {
            QCOMPARE(r.bytes.size(),8);
            const auto selector=static_cast<quint8>(r.bytes[1]);
            QVERIFY(selector==9||selector==0x13);
        }
        const auto text=previewText(preview);
        QVERIFY(text.contains("hardware writes are disabled"));
        QVERIFY(text.contains("not the vendor's full 18-report Apply batch"));
        QVERIFY(text.contains("no command or OS action"));
        profile.buttons[0]="right_click";
        const auto unsafe=previewProfile(profile);
        QVERIFY(!unsafe.hardwareWritable);QVERIFY(unsafe.reports.isEmpty());
        QString error;QVERIFY(dpiReports(profile,&error).isEmpty());QVERIFY(!error.isEmpty());
        QVERIFY(lightingReport(profile,15,&error).bytes.isEmpty());
    }
};
QTEST_GUILESS_MAIN(ProtocolTest)
#include "test_protocol.moc"
