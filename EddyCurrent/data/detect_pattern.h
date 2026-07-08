#ifndef DETECT_PATTERN_H
#define DETECT_PATTERN_H

#include <QVector>

class DetectPattern
{
public:
    /*
     * 输入格式：
     *   dataCN[ch][t]
     *
     * 即：
     *   C × N
     *
     * C = 通道数
     * N = 每个通道的时间点数量 / 帧数
     *
     * 输出格式：
     *   out[ch][t]
     *
     * 仍然是 C × N。
     */
    static QVector<QVector<double>> runCN(
        const QVector<QVector<double>> &dataCN,
        int forwardDirection = 1,
        int minInterval = 3,
        int maxInterval = 80
        );

    /*
     * 算法最小输入点数。
     * N 小于该值时，runCN() 直接返回原始输入，不执行检测。
     */
    static int minimumPointCount()
    {
        return 200;
    }

    /*
     * 算法期望的最小通道数。
     * C 小于该值时，runCN() 直接返回原始输入，不执行检测。
     */
    static int requiredChannelCount()
    {
        return 16;
    }
};

#endif // DETECT_PATTERN_H
