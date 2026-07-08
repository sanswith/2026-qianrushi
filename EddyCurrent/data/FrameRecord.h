#ifndef FRAMERECORD_H
#define FRAMERECORD_H

#include <QList>
#include <QtGlobal>

struct FrameRecord {
    qint64 index = -1;
    qint64 timestampMs = 0;
    QList<double> values;
};

#endif // FRAMERECORD_H
