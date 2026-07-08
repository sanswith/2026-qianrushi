// DataLoadPanel.h
#ifndef DATALOADPANEL_H
#define DATALOADPANEL_H

#include <QWidget>

class ElaDoubleSpinBox;
class ElaToggleSwitch;
class QLineEdit;

// Minimal panel for choosing and loading a CSV data file.
// All file I/O logic stays outside — this widget only signals intent.
class DataLoadPanel : public QWidget
{
    Q_OBJECT
public:
    explicit DataLoadPanel(QWidget *parent = nullptr);
    void refreshTheme();

    QString selectedFilePath() const;
    void setImportFilterEnabled(bool enabled);
    bool importFilterEnabled() const;
    void setImportFilterCutoff(double value);
    double importFilterCutoff() const;

signals:
    void csvFileSelected(const QString &path);
    void loadCsvRequested(const QString &path);
    void importFilterToggled(bool enabled);
    void importFilterCutoffChanged(double value);

private:
    void buildUi();

    QLineEdit *m_csvPathEdit = nullptr;
    ElaToggleSwitch *m_importFilterSwitch = nullptr;
    ElaDoubleSpinBox *m_importFilterCutoff = nullptr;
};

#endif // DATALOADPANEL_H
