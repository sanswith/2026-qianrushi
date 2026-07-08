#ifndef LIVETCPCAPTURESERVICE_H
#define LIVETCPCAPTURESERVICE_H

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtGlobal>

#include "FrameHeatmapSnapshot.h"
#include "FramePreviewSnapshot.h"
#include "FrameRecord.h"

class QTcpServer;
class QTcpSocket;
class TransportSessionService;
class SignalFilterProcessor;
class TcpFrameStreamDecoder;
struct TransportConfig;

class LiveTcpCaptureService : public QObject
{
    Q_OBJECT

public:
    explicit LiveTcpCaptureService(QObject *parent = nullptr);
    ~LiveTcpCaptureService() override;

    void setTransportSessionService(TransportSessionService *service);
    void setTransportSessionFrameUpdatesEnabled(bool enabled);
    void setFilterProcessor(SignalFilterProcessor *filterProcessor);

    bool isRunning() const;
    bool isClientConnected() const;
    qint64 latestFrameIndex() const;
    int previewWindowFrameCount() const;
    int previewChannelCount() const;
    double previewValueMin() const;
    double previewValueMax() const;
    QStringList previewChannelLabels() const;
    QVariantList previewCurrentFrameValues() const;
    QVariantList previewWindowPoints() const;
    int heatmapFrameCount() const;
    int heatmapChannelCount() const;
    double heatmapValueMin() const;
    double heatmapValueMax() const;
    QVariantList heatmapCellValues() const;

public slots:
    bool start(const TransportConfig &config);
    void stop();
    bool sendBytes(const QByteArray &data);
    void refreshPreview();
    void setPreviewWindowFrameCount(int frameCount);

signals:
    void dataParsed(const QList<double> &values);
    void connectionStateChanged(bool connected);
    void runningChanged();
    void previewChanged();
    void errorOccurred(const QString &message);

private slots:
    void onNewConnection();
    void onSocketReadyRead();
    void onSocketDisconnected();
    void onSocketErrorOccurred();

private:
    void resetRuntime();
    void rebuildPreview();
    void detachAndDeleteSocket(QTcpSocket *socket);
    void setLastError(const QString &message);
    QString invalidConfigMessage(const TransportConfig &config) const;

    TransportSessionService *m_transportService = nullptr;
    bool m_transportSessionFrameUpdatesEnabled = true;
    SignalFilterProcessor *m_filterProcessor = nullptr;
    QTcpServer *m_server = nullptr;
    QTcpSocket *m_socket = nullptr;
    TcpFrameStreamDecoder *m_decoder = nullptr;
    QList<FrameRecord> m_frames;
    qint64 m_latestFrameIndex = -1;
    int m_previewWindowFrameCount = 180;
    FramePreviewSnapshot m_snapshot;
    FrameHeatmapSnapshot m_heatmapSnapshot;
};

#endif // LIVETCPCAPTURESERVICE_H
