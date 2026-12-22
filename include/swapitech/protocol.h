#pragma once

#include "swapitech/model.h"
#include <QByteArray>
#include <QVector>

namespace swapitech {

struct PlannedReport {
    QString purpose;
    QByteArray bytes;
    QString evidence;
};

struct Preview {
    QVector<PlannedReport> reports;
    QStringList notices;
    bool hardwareWritable = false;
};

// Offline constructions only. No transport API exists in this prototype.
QVector<PlannedReport> dpiReports(const Profile &profile, QString *error = nullptr);
// The tail is explicit context from a preceding DPI sequence, not proven padding.
PlannedReport lightingReport(const Profile &profile, quint8 priorEnabledMask, QString *error = nullptr);
Preview previewProfile(const Profile &profile);
QString previewText(const Preview &preview);

} // namespace swapitech
