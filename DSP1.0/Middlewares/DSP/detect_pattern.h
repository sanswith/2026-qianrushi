#ifndef DETECT_PATTERN_H
#define DETECT_PATTERN_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 执行模式检测与信号提取的主函数
 * * @param data             输入二维数组 [channels][length]，指向原始采样数据
 * @param channels         通道总数
 * @param length           每个通道的数据点长度
 * @param forwardDirection 扫描方向：1 为正向，-1 为反向
 * @param min_interval     检测模式的最小间隔（对应原默认值 8）
 * @param max_interval     检测模式的最大间隔（对应原默认值 40）
 * * @return double** 返回处理后的二维数组 [channels][length]。
 * 如果处理失败或参数无效，返回 NULL。
 * 注意：调用者必须负责释放返回的内存，请使用 free_detect_pattern_result 函数。
 */
double** detect_pattern_run(
    const double* const* data, 
    int channels, 
    int length, 
    int forwardDirection, 
    int min_interval, 
    int max_interval
);

/**
 * @brief 释放由 detect_pattern_run 函数分配的二维数组内存
 * * @param result   需要释放的二维指针
 * @param channels 通道总数（需与调用时一致）
 */
void free_detect_pattern_result(double** result, int channels);

#ifdef __cplusplus
}
#endif

#endif // DETECT_PATTERN_H
		
		