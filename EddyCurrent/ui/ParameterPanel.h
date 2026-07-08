// ParameterPanel.h
#ifndef PARAMETERPANEL_H
#define PARAMETERPANEL_H

#include <QColor>
#include <QList>
#include <QString>
#include <QWidget>

class QCheckBox;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class QEvent;

// Parameter control panel widget.
// Owns display-range inputs, channel visibility list, and quick-action buttons.
// Communicates outward exclusively through signals.
class ParameterPanel : public QWidget
{
    Q_OBJECT
public:
    explicit ParameterPanel(QWidget *parent = nullptr);

    // Getters so MainWindow can read initial/current values without extra signals
    int    xRange()  const;
    double yMin()    const;
    double yMax()    const;

    // Rebuild the channel checkbox list from scratch
    void rebuildChannelList(int count,
                            const QList<bool>   &visibility,
                            const QList<QColor> &colors);
    void refreshTheme();

signals:
    void xRangeChanged(int xRange);
    void yRangeChanged(double min, double max);
    void saveImageRequested();
    void openExportFolderRequested();
    void channelVisibilityToggled(int index, bool visible);
    void showAllChannels();
    void hideAllChannels();

private:
    void buildUi();
    void connectInternalSignals();
    bool eventFilter(QObject *watched, QEvent *event) override;

    QLineEdit   *m_xRangeEdit = nullptr;
    QLineEdit   *m_yMinEdit   = nullptr;
    QLineEdit   *m_yMaxEdit   = nullptr;
    QPushButton *m_saveImageButton         = nullptr;
    QPushButton *m_openExportFolderButton  = nullptr;
    QPushButton *m_showAllChannelsButton   = nullptr;
    QPushButton *m_hideAllChannelsButton   = nullptr;
    QWidget     *m_channelListContainer    = nullptr;
    QVBoxLayout *m_channelListLayout       = nullptr;
    QList<QCheckBox*> m_channelChecks;
};

#endif // PARAMETERPANEL_H
