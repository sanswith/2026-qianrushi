#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "arm_math.h"         // 引入 ARM CMSIS-DSP 库核心头文件(开启硬件FPU指令支持)
#include "./DSP/detect_pattern.h"
#include "./MALLOC/malloc.h"  // 引入你的内存管理库

// 替换为 ALGO_PI 避免与 arm_math.h 中的 PI 发生宏重定义冲突
#define ALGO_PI 3.14159265358979323846

// 统一指定内存池为外部 SDRAM
#define ALGO_MEM_BANK SRAMEX

// ===================================================================
// 【调试模式切换开关】
// 0: 正常模式 (只有匹配到特定的3波峰/4波峰组合时才输出波形，平时为全0)
// 1: 滤波观测模式 (输出经过卷积平滑后的特征数据 aC，用于观察传感器波动)
// 2: 透传模式 (直接输出原始输入数据 data，用于测试链路连通性)
// ===================================================================
#define ALGO_DEBUG_MODE 1


/* --- 结构体定义 --- */
typedef struct
{
    int start;
    int end;
} DP_Interval;

typedef struct
{
    int *data;
    int size;
    int capacity;
} DP_IntVector;

/* --- 安全的内存管理封装接口 (适配 KEIL 与 mymalloc) --- */

static void* safe_malloc(uint32_t size)
{
    void* ptr = mymalloc(ALGO_MEM_BANK, size);
    if (ptr == NULL) {
        printf("[DSP Error] SDRAM Malloc Failed! Size: %u bytes\r\n", size);
    }
    return ptr;
}

static void* safe_calloc(uint32_t num, uint32_t size)
{
    uint32_t total_size = num * size;
    void* ptr = mymalloc(ALGO_MEM_BANK, total_size);
    if (ptr != NULL) {
        memset(ptr, 0, total_size);
    } else {
        printf("[DSP Error] SDRAM Calloc Failed! Size: %u bytes\r\n", total_size);
    }
    return ptr;
}

static void safe_free(void* ptr)
{
    if (ptr != NULL) {
        myfree(ALGO_MEM_BANK, ptr);
    }
}

/* --- 工具函数：内存管理与向量操作 --- */

static DP_IntVector *dp_int_vector_create(int initial_capacity)
{
    DP_IntVector *v = (DP_IntVector *)safe_malloc(sizeof(DP_IntVector));
    if (!v) return NULL;
    
    v->size = 0;
    v->capacity = initial_capacity > 0 ? initial_capacity : 10;
    v->data = (int *)safe_malloc(sizeof(int) * v->capacity);
    return v;
}

static void dp_int_vector_push(DP_IntVector *v, int val)
{
    if (!v || !v->data) return;
    
    if (v->size >= v->capacity)
    {
        v->capacity *= 2;
        v->data = (int *)myrealloc(ALGO_MEM_BANK, v->data, sizeof(int) * v->capacity);
        if (!v->data) {
            printf("[DSP Error] Vector Expand Failed!\r\n");
            return;
        }
    }
    v->data[v->size++] = val;
}

static void dp_int_vector_free(DP_IntVector *v)
{
    if (v)
    {
        safe_free(v->data);
        safe_free(v);
    }
}

static int compare_intervals(const void *a, const void *b)
{
    DP_Interval *i1 = (DP_Interval *)a;
    DP_Interval *i2 = (DP_Interval *)b;
    return i1->start - i2->start;
}

/* --- 核心算法函数 --- */

// 合并重叠区间
static DP_Interval *dp_merge_intervals(DP_Interval *intervals, int count, int *out_count)
{
    if (count <= 0)
    {
        *out_count = 0;
        return NULL;
    }
    qsort(intervals, count, sizeof(DP_Interval), compare_intervals);

    DP_Interval *merged = (DP_Interval *)safe_malloc(sizeof(DP_Interval) * count);
    if (!merged) { *out_count = 0; return NULL; }
    
    int m_idx = 0;
    merged[m_idx] = intervals[0];

    for (int i = 1; i < count; ++i)
    {
        if (intervals[i].start <= merged[m_idx].end)
        {
            if (intervals[i].end > merged[m_idx].end)
            {
                merged[m_idx].end = intervals[i].end;
            }
        }
        else
        {
            m_idx++;
            merged[m_idx] = intervals[i];
        }
    }
    *out_count = m_idx + 1;
    return merged;
}

// 寻峰算法 (为适配 CMSIS-DSP，入参改为 float32_t)
static int *dp_find_peaks(const float32_t *data, int n, float32_t min_height, int min_distance, int sign, int min_width, int *out_count)
{
    DP_IntVector *peaks = dp_int_vector_create(n / 4);
    if (!peaks) { *out_count = 0; return NULL; }

    for (int i = 1; i < n - 1; ++i)
    {
        float32_t v = (sign > 0) ? data[i] : -data[i];
        if (v < min_height) continue;

        float32_t vl = (sign > 0) ? data[i - 1] : -data[i - 1];
        float32_t vr = (sign > 0) ? data[i + 1] : -data[i + 1];

        if (v >= vl && v > vr)
        {
            int L = i, R = i;
            while (L > 0 && ((sign > 0 ? data[L - 1] : -data[L - 1]) == v)) L--;
            while (R < n - 1 && ((sign > 0 ? data[R + 1] : -data[R + 1]) == v)) R++;

            if ((R - L + 1) >= min_width)
            {
                dp_int_vector_push(peaks, (L + R) / 2);
                i = R;
            }
        }
    }

    if (min_distance > 1 && peaks->size > 0)
    {
        DP_IntVector *filtered = dp_int_vector_create(peaks->size);
        if (filtered) {
            dp_int_vector_push(filtered, peaks->data[0]);
            int last = peaks->data[0];

            for (int k = 1; k < peaks->size; ++k)
            {
                int cur = peaks->data[k];
                float32_t cur_v = (sign > 0) ? data[cur] : -data[cur];
                float32_t last_v = (sign > 0) ? data[last] : -data[last];

                if (cur - last >= min_distance)
                {
                    dp_int_vector_push(filtered, cur);
                    last = cur;
                }
                else if (cur_v > last_v)
                {
                    filtered->data[filtered->size - 1] = cur;
                    last = cur;
                }
            }
            dp_int_vector_free(peaks);
            peaks = filtered;
        }
    }

    *out_count = peaks->size;
    int *res = NULL;
    if (peaks->size > 0) {
        res = (int *)safe_malloc(sizeof(int) * peaks->size);
        if (res) {
            memcpy(res, peaks->data, sizeof(int) * peaks->size);
        } else {
            *out_count = 0;
        }
    }
    
    dp_int_vector_free(peaks);
    return res;
}

// 模式识别核心逻辑 (为适配 CMSIS-DSP，入参改为 float32_t)
static void dp_detect_peak_patterns(const float32_t *x, int N, float32_t pos_thresh, float32_t neg_thresh,
                                    int min_gap, int max_gap, DP_Interval **out_intervals, int *out_count)
{
    int p_count = 0, n_count = 0;
    int *pos_idx = dp_find_peaks(x, N, pos_thresh, 2, 1, 1, &p_count);
    int *neg_idx = dp_find_peaks(x, N, -neg_thresh, 2, -1, 1, &n_count);

    int K = p_count + n_count;
    if (K == 0)
    {
        safe_free(pos_idx); safe_free(neg_idx);
        *out_count = 0; return;
    }

    int *idx = (int *)safe_malloc(sizeof(int) * K);
    int *lab = (int *)safe_malloc(sizeof(int) * K);
    
    if (!idx || !lab) {
        safe_free(pos_idx); safe_free(neg_idx);
        safe_free(idx); safe_free(lab);
        *out_count = 0; return;
    }

    int i = 0, j = 0, k = 0;
    while (i < p_count && j < n_count)
    {
        if (pos_idx[i] <= neg_idx[j]) { idx[k] = pos_idx[i]; lab[k] = 1; i++; }
        else { idx[k] = neg_idx[j]; lab[k] = 0; j++; }
        k++;
    }
    while (i < p_count) { idx[k] = pos_idx[i]; lab[k] = 1; i++; k++; }
    while (j < n_count) { idx[k] = neg_idx[j]; lab[k] = 0; j++; k++; }

    DP_Interval *results = (DP_Interval *)safe_malloc(sizeof(DP_Interval) * K);
    int r_count = 0;

    if (results) {
        int p = 0;
        while (p < K)
        {
            if (p + 3 < K)
            {
                int idx_pos[4] = {p, p + 1, p + 2, p + 3};
                int l[4] = {lab[idx_pos[0]], lab[idx_pos[1]], lab[idx_pos[2]], lab[idx_pos[3]]};

                if (l[0] == l[1] && (idx[p + 1] - idx[p] < 5) && p > 0) { l[0] = lab[p - 1]; idx_pos[0] = p - 1; }
                else if (l[2] == l[3] && p + 4 < K && (idx[p + 3] - idx[p + 2] < 5)) { l[3] = lab[p + 4]; idx_pos[3] = p + 4; }

                if ((l[0] == 0 && l[1] == 1 && l[2] == 1 && l[3] == 0) ||
                    (l[0] == 1 && l[1] == 0 && l[2] == 0 && l[3] == 1))
                {
                    int g1 = idx[idx_pos[1]] - idx[idx_pos[0]];
                    int g2 = idx[idx_pos[2]] - idx[idx_pos[1]];
                    int g3 = idx[idx_pos[3]] - idx[idx_pos[2]];

                    if (g1 >= min_gap && g1 <= max_gap && g2 >= min_gap && g2 <= max_gap && g3 >= min_gap && g3 <= max_gap)
                    {
                        results[r_count].start = idx[idx_pos[0]] - g1;
                        results[r_count].end = idx[idx_pos[3]] + g3;
                        r_count++; p += 4; continue;
                    }
                }
            }
            if (p + 2 < K)
            {
                int g1 = idx[p + 1] - idx[p];
                int g2 = idx[p + 2] - idx[p + 1];
                if (g1 >= min_gap && g1 <= max_gap && g2 >= min_gap && g2 <= max_gap)
                {
                    if ((lab[p] == 0 && lab[p + 1] == 1 && lab[p + 2] == 0) || (lab[p] == 1 && lab[p + 1] == 0 && lab[p + 2] == 1))
                    {
                        results[r_count].start = idx[p] - g1;
                        results[r_count].end = idx[p + 2] + g2;
                        r_count++; p += 3; continue;
                    }
                }
            }
            p++;
        }
    }

    safe_free(pos_idx); safe_free(neg_idx);
    safe_free(idx); safe_free(lab);
    *out_intervals = results;
    *out_count = r_count;
}

/* --- 信号拼接与淡入淡出 --- */
static void dp_paste_with_fade(double *base, int base_len, const double *seg, int seg_len, int start, int fade)
{
    int b0 = (start > 0) ? start : 0;
    int b1 = (start + seg_len < base_len) ? start + seg_len : base_len;
    if (b1 <= b0) return;

    int x0 = b0 - start;
    int L = b1 - b0;

    for (int i = 0; i < L; ++i) base[b0 + i] = seg[x0 + i];

    int f = (fade < L) ? fade : L;
    if (f > 0)
    {
        if (b0 > 0)
        { 
            for (int i = 0; i < f; ++i)
            {
                // 调用 CMSIS-DSP 快速余弦计算 arm_cos_f32()
                double w = 0.5 - 0.5 * (double)arm_cos_f32((float32_t)(ALGO_PI * (double)i / (double)f));
                base[b0 + i] = (1.0 - w) * base[b0 - 1] + w * seg[x0 + i];
            }
        }
        if (b1 < base_len)
        { 
            for (int i = 0; i < f; ++i)
            {
                // 调用 CMSIS-DSP 快速余弦计算 arm_cos_f32()
                double w = 0.5 + 0.5 * (double)arm_cos_f32((float32_t)(ALGO_PI * (double)i / (double)f));
                base[b1 - f + i] = w * seg[x0 + L - f + i] + (1.0 - w) * base[b1];
            }
        }
    }
}

/* --- 主运行接口 --- */
double **detect_pattern_run(const double *const *data, int channels, int length,
                            int forwardDirection, int min_interval, int max_interval)
{
    if (channels <= 0 || length < 3) return NULL;

    // 适配 CMSIS-DSP 单精度浮点数的卷积核
    const float32_t kernel_f32[] = {-0.02951657f, 0.09495666f, 0.68505697f, 0.0258888f, -0.7196667f, -0.04582426f, -0.01089491f};
    uint32_t K_LEN = 7;

    double **out = (double **)safe_malloc(sizeof(double *) * channels);
    double *stds = (double *)safe_malloc(sizeof(double) * channels);
    
    // 使用 float32_t 缓存特征以便交给 CMSIS-DSP API 处理
    float32_t **aC = (float32_t **)safe_malloc(sizeof(float32_t *) * channels);
    
    // 建立 DSP 运算复用缓存 (仅分配一次避免碎片)
    float32_t *f32_data  = (float32_t *)safe_malloc(sizeof(float32_t) * length);
    float32_t *conv_full = (float32_t *)safe_malloc(sizeof(float32_t) * (length + K_LEN - 1));
    
    if (!out || !stds || !aC || !f32_data || !conv_full) {
        printf("[DSP Error] Algorithm Memory Allocation Failed!\r\n");
        safe_free(out); safe_free(stds); safe_free(aC);
        safe_free(f32_data); safe_free(conv_full);
        return NULL;
    }

    for (int ch = 0; ch < channels; ch++)
    {
        out[ch] = (double *)safe_calloc(length, sizeof(double));
        aC[ch] = (float32_t *)safe_malloc(sizeof(float32_t) * length);
        
        if (!out[ch] || !aC[ch]) continue;

        // 0. 类型转换: Double -> Float32 以匹配 CMSIS-DSP 硬件库
        for (int i = 0; i < length; i++) {
            f32_data[i] = (float32_t)data[ch][i];
        }

        // 1. 卷积平滑: 调用 CMSIS-DSP 硬件加速 API 替代手写嵌套循环
        arm_conv_f32(f32_data, length, (float32_t*)kernel_f32, K_LEN, conv_full);

        // 截取 Same 模式对齐的数据段 (跳过前 (K_LEN-1)/2 个数据)
        uint32_t start_idx = (K_LEN - 1) / 2;
        arm_copy_f32(&conv_full[start_idx], aC[ch], length);

        // 2. 计算标准差: 调用 CMSIS-DSP 硬件加速 API
        float32_t std_val;
        arm_std_f32(aC[ch], length, &std_val);
        stds[ch] = (double)std_val;
    }

    double std_sum = 0;
    for (int i = 0; i < channels; i++) std_sum += stds[i];
    double avg_std = std_sum / channels;

    for (int ch = 0; ch < channels; ch++)
    {
        if (!out[ch] || !aC[ch]) continue;
        
        // 【放宽了抛弃通道的底噪门限】，从 1.0 降低到了 0.2
        if (stds[ch] < avg_std * 0.5 && stds[ch] < 0.2) continue;

        // 【放宽了寻峰门限】，从 3.6 降低到了 1.0
        float32_t cur_thr = (float32_t)((stds[ch] * 1.7 > 1.0) ? stds[ch] * 1.7 : 1.0);
        DP_Interval *intervals = NULL;
        int int_count = 0;

        dp_detect_peak_patterns(aC[ch], length, cur_thr, -cur_thr, min_interval, max_interval, &intervals, &int_count);

        if (int_count > 0 && intervals != NULL)
        {
            int merged_count = 0;
            DP_Interval *merged = dp_merge_intervals(intervals, int_count, &merged_count);

            if (merged) {
                for (int i = 0; i < merged_count; i++)
                {
                    int st = (merged[i].start > 0) ? merged[i].start : 0;
                    int ed = (merged[i].end < length - 1) ? merged[i].end : length - 1;
                    int seg_len = ed - st + 1;
                    if (seg_len <= 0) continue;

                    double *seg = (double *)safe_malloc(sizeof(double) * seg_len);
                    if (seg) {
                        double ref = (st > 0) ? out[ch][st - 1] : 0;
                        double offset = data[ch][st] - ref;
                        for (int t = 0; t < seg_len; t++)
                            seg[t] = data[ch][st + t] - offset;

                        int fade = (int)(0.25 * seg_len);
                        dp_paste_with_fade(out[ch], length, seg, seg_len, st, fade);
                        safe_free(seg);
                    }
                }
                safe_free(merged);
            }
        }
        safe_free(intervals);
    }

    if (forwardDirection < 0)
    {
        for (int ch = 0; ch < channels; ch++)
        {
            if (!out[ch]) continue;
            for (int i = 0; i < length / 2; i++)
            {
                double tmp = out[ch][i];
                out[ch][i] = out[ch][length - 1 - i];
                out[ch][length - 1 - i] = tmp;
            }
        }
    }

    // ==========================================
    // 调试数据强行覆盖区 (根据宏定义选择输出内容)
    // ==========================================
    #if ALGO_DEBUG_MODE == 1
    // 模式1：输出一维卷积结果，用来观察去噪后的波形
    for (int ch = 0; ch < channels; ch++) {
        if (out[ch] && aC[ch]) {
            for (int i = 0; i < length; i++) out[ch][i] = (double)aC[ch][i]; // 强制转回 double
        }
    }
    #elif ALGO_DEBUG_MODE == 2
    // 模式2：输出原始输入数据 (透传)
    for (int ch = 0; ch < channels; ch++) {
        if (out[ch]) {
            for (int i = 0; i < length; i++) out[ch][i] = data[ch][i];
        }
    }
    #endif

    // 清理所有中间缓存
    for (int i = 0; i < channels; i++) safe_free(aC[i]);
    safe_free(aC);
    safe_free(stds);
    safe_free(f32_data);
    safe_free(conv_full);

    return out;
}

// 释放返回的二维数组
void free_detect_pattern_result(double **result, int channels)
{
    if (!result) return;
    for (int i = 0; i < channels; i++) safe_free(result[i]);
    safe_free(result);
}

