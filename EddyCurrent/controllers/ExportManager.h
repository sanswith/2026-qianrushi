// ExportManager.h
#ifndef EXPORTMANAGER_H
#define EXPORTMANAGER_H

#include <QObject>
#include <QString>

class QWidget;
class SessionDataStore;
class ViewStateController;

// Handles image (PNG) and CSV export of the current view.
// Injected with read-only references to the store and view-state;
// does not own them.
class ExportManager : public QObject
{
    Q_OBJECT
public:
    explicit ExportManager(QObject *parent = nullptr);

    void setDependencies(SessionDataStore    *store,
                         ViewStateController *viewState);

    // Save chart + C-scan PNGs and a CSV of the visible frame range.
    // Returns true on full success; emits errorOccurred on partial failure.
    bool exportCurrentView(QWidget *chartView, QWidget *cscanWidget);

    // Open the export directory in the OS file browser.
    bool openExportFolder() const;

    // Lazily create and return the export directory path.
    // Returns empty string on failure.
    QString ensureExportDirectory() const;

signals:
    void exportCompleted(const QString &directoryPath);
    void errorOccurred(const QString &message);

private:
    static QImage renderToImage(QWidget *widget, const QSize &targetSize);

    SessionDataStore    *m_store     = nullptr;
    ViewStateController *m_viewState = nullptr;
};

#endif // EXPORTMANAGER_H
