// ExportManager.cpp
#include "ExportManager.h"

#include "SessionDataStore.h"
#include "StoragePathManager.h"
#include "ViewStateController.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QImage>
#include <QPainter>
#include <QUrl>
#include <QWidget>

ExportManager::ExportManager(QObject *parent)
    : QObject(parent)
{
}

void ExportManager::setDependencies(SessionDataStore    *store,
                                     ViewStateController *viewState)
{
    m_store     = store;
    m_viewState = viewState;
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

bool ExportManager::exportCurrentView(QWidget *chartView, QWidget *cscanWidget)
{
    if (!chartView || !cscanWidget) {
        emit errorOccurred(QStringLiteral("当前视图未初始化，无法保存图像。"));
        return false;
    }
    if (chartView->size().isEmpty() || cscanWidget->size().isEmpty()) {
        emit errorOccurred(QStringLiteral("当前画面为空，无法保存图像。"));
        return false;
    }

    const QString imageDir = ensureExportDirectory();
    if (imageDir.isEmpty()) return false;

    QString csvError;
    if (!StoragePathManager::ensureCsvDirectory(&csvError)) {
        emit errorOccurred(csvError);
        return false;
    }

    QDir dir(imageDir);
    QDir csvDir(StoragePathManager::csvDirectory());
    const QString stamp    = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    const QString chartPath = dir.filePath(QString("curve_%1.png").arg(stamp));
    const QString cscanPath = dir.filePath(QString("cscan_%1.png").arg(stamp));
    const QString csvPath   = csvDir.filePath(QString("channels_%1.csv").arg(stamp));

    const QSize targetSize(1600, 1200);
    const bool okChart = renderToImage(chartView,  targetSize).save(chartPath, "PNG");
    const bool okCscan = renderToImage(cscanWidget, targetSize).save(cscanPath, "PNG");

    if (!okChart || !okCscan) {
        emit errorOccurred(
            QString(QStringLiteral("图像保存失败，请检查目录权限：%1")).arg(imageDir));
        return false;
    }

    if (m_store && m_viewState) {
        qint64 viewStart = 0, viewEnd = -1;
        if (m_viewState->currentViewRange(viewStart, viewEnd)) {
            if (!m_store->exportRangeToCsv(viewStart, viewEnd, csvPath)) {
                emit errorOccurred(
                    QString(QStringLiteral("图像已导出，但CSV导出失败：%1")).arg(csvPath));
                return false;
            }
        }
    }

    emit exportCompleted(imageDir);
    return true;
}

bool ExportManager::openExportFolder() const
{
    const QString dir = ensureExportDirectory();
    if (dir.isEmpty()) return false;
    return QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

QString ExportManager::ensureExportDirectory() const
{
    QString errorMessage;
    if (!StoragePathManager::ensureImageDirectory(&errorMessage)) {
        emit const_cast<ExportManager*>(this)->errorOccurred(errorMessage);
        return QString();
    }
    return StoragePathManager::imageDirectory();
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

QImage ExportManager::renderToImage(QWidget *widget, const QSize &targetSize)
{
    QImage out(targetSize, QImage::Format_ARGB32);
    out.fill(Qt::white);
    QPainter painter(&out);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const double sx = double(targetSize.width())  / double(qMax(1, widget->width()));
    const double sy = double(targetSize.height()) / double(qMax(1, widget->height()));
    painter.scale(sx, sy);
    widget->render(&painter, QPoint(0, 0), QRegion(widget->rect()));
    return out;
}
