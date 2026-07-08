#include "SignalFilterProcessor.h"

#include <QtGlobal>

SignalFilterProcessor::SignalFilterProcessor() = default;

void SignalFilterProcessor::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    reset();
}

bool SignalFilterProcessor::isEnabled() const
{
    return m_enabled;
}

void SignalFilterProcessor::setCutoffFrequency(double cutoffFrequency)
{
    const double bounded = qMax(0.1, cutoffFrequency);
    if (qFuzzyCompare(m_cutoffFrequency, bounded)) {
        return;
    }
    m_cutoffFrequency = bounded;
    m_smoothingFactor = qBound(0.01, bounded / 100.0, 0.95);
    reset();
}

double SignalFilterProcessor::cutoffFrequency() const
{
    return m_cutoffFrequency;
}

void SignalFilterProcessor::setSmoothingFactor(double alpha)
{
    const double bounded = qBound(0.01, alpha, 0.95);
    if (qFuzzyCompare(m_smoothingFactor, bounded)) {
        return;
    }
    m_smoothingFactor = bounded;
    reset();
}

double SignalFilterProcessor::smoothingFactor() const
{
    return m_smoothingFactor;
}

void SignalFilterProcessor::reset()
{
    m_previousOutputs.clear();
    m_initializedChannels.clear();
}

QList<double> SignalFilterProcessor::processFrame(const QList<double> &values)
{
    if (!m_enabled || values.isEmpty()) {
        return values;
    }

    if (m_previousOutputs.size() < values.size()) {
        const int oldSize = m_previousOutputs.size();
        m_previousOutputs.resize(values.size());
        m_initializedChannels.resize(values.size());
        for (int i = oldSize; i < values.size(); ++i) {
            m_previousOutputs[i] = 0.0;
            m_initializedChannels[i] = false;
        }
    }

    QList<double> result;
    result.reserve(values.size());
    const double alpha = normalizedAlpha();

    for (int i = 0; i < values.size(); ++i) {
        const double input = values[i];
        double output = input;
        if (!m_initializedChannels[i]) {
            m_previousOutputs[i] = input;
            m_initializedChannels[i] = true;
        } else {
            output = alpha * input + (1.0 - alpha) * m_previousOutputs[i];
            m_previousOutputs[i] = output;
        }
        result.append(output);
    }

    return result;
}

double SignalFilterProcessor::normalizedAlpha() const
{
    return qBound(0.01, m_smoothingFactor, 0.95);
}
