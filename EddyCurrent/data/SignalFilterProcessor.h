#ifndef SIGNALFILTERPROCESSOR_H
#define SIGNALFILTERPROCESSOR_H

#include <QList>
#include <QVector>

class SignalFilterProcessor
{
public:
    SignalFilterProcessor();

    void setEnabled(bool enabled);
    bool isEnabled() const;

    void setCutoffFrequency(double cutoffFrequency);
    double cutoffFrequency() const;

    void setSmoothingFactor(double alpha);
    double smoothingFactor() const;

    void reset();
    QList<double> processFrame(const QList<double> &values);

private:
    double normalizedAlpha() const;

    bool m_enabled = false;
    double m_cutoffFrequency = 20.0;
    double m_smoothingFactor = 0.2;
    QVector<double> m_previousOutputs;
    QVector<bool> m_initializedChannels;
};

#endif // SIGNALFILTERPROCESSOR_H
