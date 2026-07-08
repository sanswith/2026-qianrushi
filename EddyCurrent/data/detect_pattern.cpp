#include "detect_pattern.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>
#include <string>

using std::pair;
using std::string;
using std::vector;

namespace {

// ---------------------------
// PI
// ---------------------------
static constexpr double PI = 3.141592653589793238462643383279502884;


// ============================
// same 模式一维卷积
// ============================
static vector<double> convolve_same_1d(const vector<double>& x, const vector<double>& h)
{
    int N = static_cast<int>(x.size());
    int K = static_cast<int>(h.size());

    vector<double> y(N, 0.0);

    if (N == 0 || K == 0) {
        return y;
    }

    int start = (K - 1) / 2;

    for (int n = 0; n < N; ++n) {
        double acc = 0.0;

        int full_n = n + start;
        int i0 = std::max(0, full_n - (K - 1));
        int i1 = std::min(N - 1, full_n);

        for (int i = i0; i <= i1; ++i) {
            int k = full_n - i;
            acc += x[i] * h[k];
        }

        y[n] = acc;
    }

    return y;
}


// ============================
// 合并重叠区间
// ============================
static vector<pair<int, int>> merge_overlapping_intervals_cpp(vector<pair<int, int>> intervals)
{
    if (intervals.empty()) {
        return {};
    }

    std::sort(
        intervals.begin(),
        intervals.end(),
        [](const auto& a, const auto& b) {
            return a.first < b.first;
        }
        );

    vector<pair<int, int>> merged;
    merged.push_back(intervals[0]);

    for (size_t i = 1; i < intervals.size(); ++i) {
        auto [s, e] = intervals[i];
        auto& last = merged.back();

        if (s <= last.second) {
            last.second = std::max(last.second, e);
        } else {
            merged.push_back({s, e});
        }
    }

    return merged;
}


// ============================
// 选择标准差较大的通道
// ============================
static vector<int> select_channels_meanlow(
    const vector<double>& stds,
    double k_mad,
    int topk_fallback
    ) {
    const int C = static_cast<int>(stds.size());

    vector<int> sel;

    if (C == 0) {
        return sel;
    }

    vector<double> sorted = stds;
    std::sort(sorted.begin(), sorted.end());

    int take = std::min(10, C);

    double m = 0.0;
    for (int i = 0; i < take; ++i) {
        m += sorted[i];
    }

    m /= std::max(1, take);

    if (m > 1e-12) {
        for (int i = 0; i < C; ++i) {
            if (stds[i] > m * k_mad) {
                sel.push_back(i);
            }
        }

        if (!sel.empty()) {
            return sel;
        }
    }

    int k = std::min(topk_fallback, C);

    vector<int> idx(C);
    std::iota(idx.begin(), idx.end(), 0);

    std::sort(
        idx.begin(),
        idx.end(),
        [&](int a, int b) {
            return stds[a] < stds[b];
        }
        );

    sel.assign(idx.end() - k, idx.end());

    return sel;
}


// ============================
// 区间标准差
// ============================
static double std_range_fast(const vector<double>& x, int l, int r_inclusive)
{
    int n = r_inclusive - l + 1;

    if (n <= 1) {
        return 0.0;
    }

    double m = 0.0;
    for (int i = l; i <= r_inclusive; ++i) {
        m += x[i];
    }

    m /= static_cast<double>(n);

    double s2 = 0.0;
    for (int i = l; i <= r_inclusive; ++i) {
        double d = x[i] - m;
        s2 += d * d;
    }

    return std::sqrt(s2 / static_cast<double>(n));
}


// ============================
// 快速找峰
// sign = +1：找正峰
// sign = -1：找负峰，相当于对 -data 找正峰
// ============================
static vector<int> find_peaks_fast(
    const double* data,
    int n,
    double min_height,
    int min_distance = 1,
    int sign = +1,
    bool allow_plateau = true,
    int min_width = 1
    ) {
    vector<int> peaks;

    if (n < 3) {
        return peaks;
    }

    peaks.reserve(n / 4);

    min_distance = std::max(min_distance, 1);
    min_width = std::max(min_width, 1);

    auto val_at = [&](int i) -> double {
        return sign > 0 ? data[i] : -data[i];
    };

    // 不算端点
    for (int i = 1; i < n - 1; ++i) {
        double v = val_at(i);

        if (v < min_height) {
            continue;
        }

        double vl = val_at(i - 1);
        double vr = val_at(i + 1);

        bool is_peak = false;

        if (allow_plateau) {
            is_peak = (v >= vl && v > vr);
        } else {
            is_peak = (v > vl && v > vr);
        }

        if (!is_peak) {
            continue;
        }

        // plateau 扩展
        int L = i;
        while (L > 0 && val_at(L - 1) == v) {
            --L;
        }

        int R = i;
        while (R < n - 1 && val_at(R + 1) == v) {
            ++R;
        }

        int width = R - L + 1;

        if (width < min_width) {
            continue;
        }

        int peak_i = (L + R) / 2;
        peaks.push_back(peak_i);

        i = R;
    }

    // distance 过滤：线性贪心，保留更高峰
    if (min_distance > 1 && !peaks.empty()) {
        vector<int> filtered;
        filtered.reserve(peaks.size());

        filtered.push_back(peaks[0]);

        int last = peaks[0];
        double last_v = val_at(last);

        for (size_t k = 1; k < peaks.size(); ++k) {
            int cur = peaks[k];
            double cur_v = val_at(cur);

            if (cur - last >= min_distance) {
                filtered.push_back(cur);
                last = cur;
                last_v = cur_v;
            } else {
                if (cur_v > last_v) {
                    filtered.back() = cur;
                    last = cur;
                    last_v = cur_v;
                }
            }
        }

        peaks.swap(filtered);
    }

    return peaks;
}


// ============================
// 模式检测核心
// ============================
static void detect_peak_patterns_cpp(
    const vector<double>& x,
    double pos_thresh,
    double neg_thresh,
    int distance,
    int min_gap,
    int max_gap,
    double mid_ratio,
    double mid_margin,
    bool enforce_isolation,
    double isolation_factor,
    int min_span,
    int default_idx,
    vector<pair<int, int>>& real_idx_groups_out
    ) {
    real_idx_groups_out.clear();

    int N = static_cast<int>(x.size());

    if (N == 0) {
        return;
    }

    if (neg_thresh >= 0) {
        throw std::runtime_error("neg_thresh must be negative");
    }

    // 正峰 / 负峰
    auto pos_idx = find_peaks_fast(
        x.data(),
        N,
        pos_thresh,
        distance,
        +1,
        true,
        1
        );

    auto neg_idx = find_peaks_fast(
        x.data(),
        N,
        -neg_thresh,
        distance,
        -1,
        true,
        1
        );

    // merge to idx/lab，升序
    int i = 0;
    int j = 0;

    vector<int> idx;
    vector<int> lab;

    idx.reserve(pos_idx.size() + neg_idx.size());
    lab.reserve(pos_idx.size() + neg_idx.size());

    while (i < static_cast<int>(pos_idx.size()) && j < static_cast<int>(neg_idx.size())) {
        if (pos_idx[i] <= neg_idx[j]) {
            idx.push_back(pos_idx[i]);
            lab.push_back(1);
            ++i;
        } else {
            idx.push_back(neg_idx[j]);
            lab.push_back(0);
            ++j;
        }
    }

    while (i < static_cast<int>(pos_idx.size())) {
        idx.push_back(pos_idx[i]);
        lab.push_back(1);
        ++i;
    }

    while (j < static_cast<int>(neg_idx.size())) {
        idx.push_back(neg_idx[j]);
        lab.push_back(0);
        ++j;
    }

    int K = static_cast<int>(idx.size());

    if (K == 0) {
        return;
    }

    vector<double> amp(K);

    for (int t = 0; t < K; ++t) {
        amp[t] = x[idx[t]];
    }

    auto mid_dom = [&](double a0, double a1, double a2) -> bool {
        double A0 = std::abs(a0);
        double A1 = std::abs(a1);
        double A2 = std::abs(a2);

        double side = 0.5 * (A0 + A2);
        double ratio_dom = std::max(A0, A2) / std::max(1e-12, std::min(A0, A2));

        return (2.5 * side > A1 &&
                A1 >= mid_ratio * side) &&
               ((A1 - side) >= mid_margin) &&
               (ratio_dom < 1.8);
    };

    auto peak_ok = [&](const vector<int>& idx_pos, int L, double throld) -> bool {
        if (L == 4) {
            int first_start = idx[idx_pos[0]];
            int first_end = idx[idx_pos[1]];
            int second_start = idx[idx_pos[2]];
            int second_end = idx[idx_pos[3]];

            double peak1 = std::abs(amp[idx_pos[0]]);
            double peak2 = std::abs(amp[idx_pos[1]]);
            double peak3 = std::abs(amp[idx_pos[2]]);
            double peak4 = std::abs(amp[idx_pos[3]]);

            double peak_ratio = (peak1 + peak4) / std::max(1e-12, peak2 + peak3);

            if (peak_ratio > 1.7) {
                return false;
            }

            double cur_std = std_range_fast(x, first_start, second_end);

            auto sub_has_peaks = [&](int a, int b, double thr) -> bool {
                int len = b - a + 1;

                if (len < 3) {
                    return false;
                }

                int sgn = x[a] > 0 ? +1 : -1;

                auto pp = find_peaks_fast(
                    x.data() + a,
                    len,
                    thr,
                    1,
                    sgn,
                    false,
                    2
                    );

                return !pp.empty();
            };

            if (sub_has_peaks(first_start, first_end, throld)) {
                return false;
            }

            if (sub_has_peaks(second_start, second_end, throld)) {
                return false;
            }

            if (sub_has_peaks(first_end, second_start, throld)) {
                return false;
            }

            double denom = std::max(1.0, static_cast<double>(second_end - second_start));
            double span_mid = static_cast<double>(second_start - first_end) / denom - 1.0;
            double divid_ratio = (10.0 - span_mid * 2.0 > 5.0)
                                     ? (10.0 - span_mid * 2.0)
                                     : 5.0;

            double mid_peak_throld_min =
                std::max(std::abs(x[first_end]), std::abs(x[second_start])) / divid_ratio + 1.0;

            double mid_peak_throld_max =
                std::min(std::abs(x[first_end]), std::abs(x[second_start])) * 0.35;

            bool bad_min_amp = true;

            if (x[first_end] > 0) {
                double min_amp = *std::min_element(
                    x.begin() + first_end,
                    x.begin() + second_start + 1
                    );

                if (mid_peak_throld_max > min_amp &&
                    min_amp > -mid_peak_throld_min) {
                    bad_min_amp = false;
                } else if (min_amp > mid_peak_throld_max &&
                           cur_std > 2.2 * throld) {
                    bad_min_amp = false;
                }
            } else {
                double max_amp = *std::max_element(
                    x.begin() + first_end,
                    x.begin() + second_start + 1
                    );

                if (-mid_peak_throld_max < max_amp &&
                    max_amp < mid_peak_throld_min) {
                    bad_min_amp = false;
                } else if (max_amp < -mid_peak_throld_max &&
                           cur_std > 2.2 * throld) {
                    bad_min_amp = false;
                }
            }

            if (bad_min_amp || cur_std < 2.0 * throld) {
                return false;
            }

            auto diff_count = [&](int a, int b, double thr_check) -> int {
                if (b - a < 1) {
                    return 0;
                }

                double m = 0.0;

                for (int t = a; t < b; ++t) {
                    m += x[t + 1] - x[t];
                }

                m /= static_cast<double>(b - a);

                int cnt = 0;

                if (m > 0) {
                    for (int t = a; t < b; ++t) {
                        if ((x[t + 1] - x[t]) < -thr_check) {
                            ++cnt;
                        }
                    }
                } else {
                    for (int t = a; t < b; ++t) {
                        if ((x[t + 1] - x[t]) > thr_check) {
                            ++cnt;
                        }
                    }
                }

                return cnt;
            };

            double thr_check = 0.5;

            int count_pre = diff_count(first_start, first_end, thr_check);
            int count_post = diff_count(second_start, second_end, thr_check);

            if (static_cast<double>(count_pre + count_post) /
                    std::max(1, second_end - first_start + 1) >
                0.1) {
                return false;
            }

            return true;
        }

        if (L == 3) {
            int first_start = idx[idx_pos[0]];
            int first_mid = idx[idx_pos[1]];
            int first_end = idx[idx_pos[2]];

            auto sub_has_peaks = [&](int a, int b, double thr) -> bool {
                int len = b - a + 1;

                if (len < 3) {
                    return false;
                }

                auto pp = find_peaks_fast(
                    x.data() + a,
                    len,
                    thr,
                    1,
                    +1,
                    false,
                    1
                    );

                return !pp.empty();
            };

            if (first_end - first_mid > first_mid - first_start) {
                if (sub_has_peaks(first_start, first_mid, throld)) {
                    return false;
                }
            } else {
                if (sub_has_peaks(first_mid, first_end, throld)) {
                    return false;
                }
            }

            double first_peak = amp[idx_pos[0]];
            double mid_peak_v = amp[idx_pos[1]];
            double sec_peak = amp[idx_pos[2]];

            double cur_std = std_range_fast(x, first_start, first_end);

            if (cur_std < 3 * throld) {
                return false;
            }

            if (std::min({
                    std::abs(first_peak),
                    std::abs(mid_peak_v),
                    std::abs(sec_peak)
                }) < 3.0 * throld) {
                return false;
            }

            return true;
        }

        return false;
    };

    auto isolated_ok = [&](const vector<int>& idx_pos, int L) -> bool {
        if (!enforce_isolation) {
            return true;
        }

        int start = idx[idx_pos[0]];
        int end = idx[idx_pos.back()];
        int span = end - start + 1;

        int span_side = 0;

        if (L == 3) {
            span_side = span;
        } else {
            span_side = static_cast<int>(
                (span - idx[idx_pos[2]] + idx[idx_pos[1]]) / 2
                );
        }

        if (span < min_span) {
            span = min_span;
        }

        int ext = L < 4
                      ? static_cast<int>(std::floor(span * isolation_factor))
                      : static_cast<int>(std::floor(1.2 * span));

        if (ext < 6) {
            return false;
        }

        int left_bound = start - ext;
        int right_bound = end + ext;

        // 左侧检查
        if (idx_pos[0] - 1 >= 0) {
            int prev_i = idx_pos[0] - 1;

            double cur_peak = amp[idx_pos[0]];
            double cur_peak2 = amp[idx_pos[1]];

            while (prev_i >= 0 && idx[prev_i] > left_bound) {
                if (std::abs(amp[prev_i] / cur_peak) > 0.6 ||
                    std::abs(amp[prev_i] / cur_peak2) > 0.6) {
                    if ((amp[prev_i] / cur_peak) > 0.8 &&
                        (start - idx[prev_i]) <= span_side) {
                        // 近邻强峰例外放行
                    } else {
                        return false;
                    }
                }

                --prev_i;
            }
        }

        // 右侧检查
        int next_i = idx_pos.back() + 1;

        if (next_i < K) {
            double cur_peak = amp[idx_pos.back()];
            double cur_peak2 = amp[idx_pos[idx_pos.size() - 2]];

            while (next_i < K && idx[next_i] < right_bound) {
                if (std::abs(amp[next_i] / cur_peak) > 0.6 ||
                    std::abs(amp[next_i] / cur_peak2) > 0.6) {
                    if ((amp[next_i] / cur_peak) > 0.8 &&
                        (idx[next_i] - end) <= span_side) {
                        // 近邻强峰例外放行
                    } else {
                        return false;
                    }
                }

                ++next_i;
            }
        }

        return true;
    };

    // -----------------------
    // 模板匹配循环
    // -----------------------
    int p = 0;

    while (p < K) {
        // 先尝试 4 峰
        if (p + 4 <= K) {
            vector<int> idx_pos = {p, p + 1, p + 2, p + 3};

            int l0 = lab[idx_pos[0]];
            int l1 = lab[idx_pos[1]];
            int l2 = lab[idx_pos[2]];
            int l3 = lab[idx_pos[3]];

            // 端点纠偏
            if (l0 == l1 && (idx[p + 1] - idx[p] < 5) && (p - 1 > 0)) {
                l0 = lab[p - 1];
                idx_pos[0] = p - 1;
            } else if (l2 == l3 && (p + 4 < K) && (idx[p + 3] - idx[p + 2] < 5)) {
                l3 = lab[p + 4];
                idx_pos[3] = p + 4;
            }

            // 0110
            if (l0 == 0 && l1 == 1 && l2 == 1 && l3 == 0) {
                int g1 = idx[idx_pos[1]] - idx[idx_pos[0]];
                int g2 = idx[idx_pos[2]] - idx[idx_pos[1]];
                int g3 = idx[idx_pos[3]] - idx[idx_pos[2]];

                double span_ratio =
                    static_cast<double>(std::min(g1, g3)) /
                    static_cast<double>(std::max(1, std::max(g1, g3)));

                double span_thr = std::max({g1, g2, g3}) < 10 ? 0.4 : 0.5;

                if (g1 >= min_gap && g1 <= max_gap &&
                    g2 >= min_gap && g2 <= max_gap &&
                    g3 >= min_gap && g3 <= max_gap &&
                    span_ratio > span_thr) {
                    if (isolated_ok(idx_pos, 4) &&
                        peak_ok(idx_pos, 4, pos_thresh / 2.5)) {
                        int left = idx[idx_pos[0]];
                        int right = idx[idx_pos[3]];

                        if (left > static_cast<int>(0.05 * N) &&
                            right < static_cast<int>(0.95 * N)) {
                            real_idx_groups_out.push_back({
                                left - g1 + default_idx,
                                right + g3 + default_idx
                            });
                        }

                        p += 4;
                        continue;
                    }
                }
            }

            // 1001
            if (l0 == 1 && l1 == 0 && l2 == 0 && l3 == 1) {
                int g1 = idx[idx_pos[1]] - idx[idx_pos[0]];
                int g2 = idx[idx_pos[2]] - idx[idx_pos[1]];
                int g3 = idx[idx_pos[3]] - idx[idx_pos[2]];

                double span_ratio =
                    static_cast<double>(std::min(g1, g3)) /
                    static_cast<double>(std::max(1, std::max(g1, g3)));

                double span_thr = 0.35;

                if (g1 >= min_gap && g1 <= max_gap &&
                    g2 >= min_gap && g2 <= max_gap &&
                    g3 >= min_gap && g3 <= max_gap &&
                    span_ratio > span_thr) {
                    if (isolated_ok(idx_pos, 4) &&
                        peak_ok(idx_pos, 4, pos_thresh / 2.5)) {
                        int left = idx[idx_pos[0]];
                        int right = idx[idx_pos[3]];

                        if (left > static_cast<int>(0.05 * N) &&
                            right < static_cast<int>(0.95 * N)) {
                            real_idx_groups_out.push_back({
                                left - g1 + default_idx,
                                right + g3 + default_idx
                            });
                        }

                        p += 4;
                        continue;
                    }
                }
            }
        }

        // 再尝试 3 峰
        if (p + 3 <= K) {
            vector<int> idx_pos = {p, p + 1, p + 2};

            int l0 = lab[idx_pos[0]];
            int l1 = lab[idx_pos[1]];
            int l2 = lab[idx_pos[2]];

            int g1 = idx[idx_pos[1]] - idx[idx_pos[0]];
            int g2 = idx[idx_pos[2]] - idx[idx_pos[1]];

            double span_ratio =
                static_cast<double>(std::min(g1, g2)) /
                static_cast<double>(std::max(1, std::max(g1, g2)));

            double span_thr = std::max(g1, g2) < 10 ? 0.4 : 0.6;

            if (g1 >= min_gap && g1 <= max_gap &&
                g2 >= min_gap && g2 <= max_gap &&
                span_ratio > span_thr) {
                if (l0 == 0 && l1 == 1 && l2 == 0) {
                    if (mid_dom(amp[idx_pos[0]], amp[idx_pos[1]], amp[idx_pos[2]]) &&
                        isolated_ok(idx_pos, 3) &&
                        peak_ok(idx_pos, 3, pos_thresh / 2.5)) {
                        int left = idx[idx_pos[0]];
                        int right = idx[idx_pos[2]];

                        if (left > static_cast<int>(0.06 * N) &&
                            right < static_cast<int>(0.94 * N)) {
                            real_idx_groups_out.push_back({
                                left - g1 + default_idx,
                                right + g2 + default_idx
                            });
                        }

                        p += 3;
                        continue;
                    }
                }

                if (l0 == 1 && l1 == 0 && l2 == 1) {
                    if (mid_dom(amp[idx_pos[0]], amp[idx_pos[1]], amp[idx_pos[2]]) &&
                        isolated_ok(idx_pos, 3) &&
                        peak_ok(idx_pos, 3, pos_thresh / 2.5)) {
                        int left = idx[idx_pos[0]];
                        int right = idx[idx_pos[2]];

                        if (left > static_cast<int>(0.05 * N) &&
                            right < static_cast<int>(0.95 * N)) {
                            real_idx_groups_out.push_back({
                                left - g1 + default_idx,
                                right + g2 + default_idx
                            });
                        }

                        p += 3;
                        continue;
                    }
                }
            }
        }

        p += 1;
    }
}


// ============================
// 窗函数缓存 + 回贴
// ============================
struct WindowKey {
    string kind;
    int n;

    bool operator==(const WindowKey& o) const
    {
        return kind == o.kind && n == o.n;
    }
};

struct WindowKeyHash {
    size_t operator()(const WindowKey& k) const
    {
        return std::hash<string>()(k.kind) ^
               (std::hash<int>()(k.n) << 1);
    }
};

static std::unordered_map<WindowKey, vector<double>, WindowKeyHash> g_window_cache;


static const vector<double>& window_cached(const string& kind, int n)
{
    WindowKey key{kind, n};

    auto it = g_window_cache.find(key);

    if (it != g_window_cache.end()) {
        return it->second;
    }

    vector<double> w;

    if (n <= 0) {
        w.clear();
    } else if (kind == "linear") {
        w.resize(n);

        if (n == 1) {
            w[0] = 1.0;
        } else {
            for (int i = 0; i < n; ++i) {
                w[i] = static_cast<double>(i) / static_cast<double>(n - 1);
            }
        }
    } else if (kind == "hann") {
        w.resize(n);

        if (n == 1) {
            w[0] = 1.0;
        } else {
            for (int i = 0; i < n; ++i) {
                w[i] = 0.5 -
                       0.5 * std::cos(
                           2.0 * PI * static_cast<double>(i) /
                           static_cast<double>(n - 1)
                           );
            }
        }
    } else {
        throw std::runtime_error("window kind must be 'hann' or 'linear'");
    }

    auto [it2, _] = g_window_cache.emplace(key, std::move(w));

    return it2->second;
}


static vector<double> match_dc(const vector<double>& seg, double ref_value)
{
    vector<double> x = seg;

    if (x.empty()) {
        return x;
    }

    double x0 = x[0];

    for (double& v : x) {
        v = v - x0 + ref_value;
    }

    return x;
}


static void paste_crossfade_inplace(
    vector<double>& base,
    const vector<double>& seg,
    int start,
    int fade = 128,
    const string& window = "hann"
    ) {
    int n = static_cast<int>(base.size());

    int s0 = start;
    int s1 = start + static_cast<int>(seg.size());

    int b0 = std::max(s0, 0);
    int b1 = std::min(s1, n);

    if (b1 <= b0) {
        return;
    }

    int x0 = b0 - s0;
    int L = b1 - b0;

    // 直接贴
    for (int i = 0; i < L; ++i) {
        base[b0 + i] = seg[x0 + i];
    }

    int fin = std::min(fade, L);
    int fout = std::min(fade, L);

    if (fin > 0 && b0 - fin >= 0) {
        const auto& W = window_cached(
            window == "linear" ? "linear" : "hann",
            2 * fin
            );

        for (int i = 0; i < fin; ++i) {
            double w = W[i];
            double pre = base[b0 - fin + i];
            double ins = seg[x0 + i];

            base[b0 + i] = (1.0 - w) * pre + w * ins;
        }
    }

    if (fout > 0 && b1 + fout <= n) {
        const auto& W = window_cached(
            window == "linear" ? "linear" : "hann",
            2 * fout
            );

        for (int i = 0; i < fout; ++i) {
            double w = W[fout + i];
            double post = base[b1 + i];
            double outs = seg[x0 + (L - fout) + i];

            base[(b1 - fout) + i] =
                w * outs + (1.0 - w) * post;
        }
    }
}


static void natural_paste_inplace(
    vector<double>& base,
    const vector<double>& seg,
    int start,
    int fade
    ) {
    double ref = 0.0;

    if (start > 0 && start < static_cast<int>(base.size())) {
        ref = base[start - 1];
    }

    vector<double> seg2 = match_dc(seg, ref);

    paste_crossfade_inplace(base, seg2, start, fade, "hann");
}


} // namespace


// =======================================================
// 对外接口：DetectPattern::runCN
//
// 输入：
//   dataCN[ch][t]
//   C × N
//
// 输出：
//   out[ch][t]
//   C × N
// =======================================================
QVector<QVector<double>> DetectPattern::runCN(
    const QVector<QVector<double>> &dataCN,
    int forwardDirection,
    int minInterval,
    int maxInterval
    ) {
    const int C = dataCN.size();

    if (C == 0) {
        return {};
    }

    const int N = dataCN[0].size();

    if (N == 0) {
        return dataCN;
    }

    // 所有通道长度必须一致
    for (int ch = 1; ch < C; ++ch) {
        if (dataCN[ch].size() != N) {
            return dataCN;
        }
    }

    // 最小点数限制
    if (N < DetectPattern::minimumPointCount()) {
        return dataCN;
    }

    // 最小通道数限制
    if (C < DetectPattern::requiredChannelCount()) {
        return dataCN;
    }

    if (N < 3) {
        return dataCN;
    }

    const double k_mad = 1.3;
    const int topk_fallback = 6;

    const vector<double> kernel = {
        -0.02951657,
        0.09495666,
        0.68505697,
        0.0258888,
        -0.7196667,
        -0.04582426,
        -0.01089491
    };

    // 1) QVector -> std::vector
    // 输入格式：dataCN[ch][t]，即 C × N
    vector<vector<double>> xC(C, vector<double>(N));

    for (int ch = 0; ch < C; ++ch) {
        for (int t = 0; t < N; ++t) {
            xC[ch][t] = dataCN[ch][t];
        }
    }

    // 2) 卷积增强
    vector<vector<double>> aC(C, vector<double>(N));

    for (int ch = 0; ch < C; ++ch) {
        aC[ch] = convolve_same_1d(xC[ch], kernel);
    }

    // 3) 全段 std
    vector<double> stds(C, 0.0);

    for (int ch = 0; ch < C; ++ch) {
        double mean = 0.0;

        for (int t = 0; t < N; ++t) {
            mean += aC[ch][t];
        }

        mean /= static_cast<double>(N);

        double var = 0.0;

        for (int t = 0; t < N; ++t) {
            double d = aC[ch][t] - mean;
            var += d * d;
        }

        stds[ch] = std::sqrt(var / static_cast<double>(N));
    }

    // 4) 选通道
    const auto ch_list = select_channels_meanlow(
        stds,
        k_mad,
        topk_fallback
        );

    // 5) 每通道检测区间
    vector<vector<pair<int, int>>> intervals(C);

    for (int ch : ch_list) {
        const double cur_thr = std::max(stds[ch] * 1.7, 3.6);

        vector<pair<int, int>> real_idx;

        detect_peak_patterns_cpp(
            aC[ch],
            cur_thr,
            -cur_thr,
            2,             // distance
            minInterval,   // 最小间隔
            maxInterval,   // 最大间隔
            1.0,           // mid_ratio
            0.0,           // mid_margin
            true,          // enforce_isolation
            3.0,           // isolation_factor
            1,             // min_span
            0,             // default_idx
            real_idx
            );

        intervals[ch].insert(
            intervals[ch].end(),
            real_idx.begin(),
            real_idx.end()
            );
    }

    // 6) 合并区间
    for (int ch = 0; ch < C; ++ch) {
        intervals[ch] = merge_overlapping_intervals_cpp(
            std::move(intervals[ch])
            );
    }

    // 7) 回贴输出，其余位置置 0
    QVector<QVector<double>> out(C, QVector<double>(N, 0.0));

    for (int ch = 0; ch < C; ++ch) {
        vector<double> base(N, 0.0);

        for (auto [st, ed] : intervals[ch]) {
            st = std::max(0, st);
            ed = std::min(N - 1, ed);

            if (ed <= st) {
                continue;
            }

            vector<double> seg;
            seg.reserve(ed - st + 1);

            for (int t = st; t <= ed; ++t) {
                seg.push_back(xC[ch][t]);
            }

            const int fade = static_cast<int>(
                std::floor(0.25 * static_cast<double>(ed - st))
                );

            natural_paste_inplace(base, seg, st, fade);
        }

        // 方向还原
        if (forwardDirection < 0) {
            std::reverse(base.begin(), base.end());
        }

        for (int t = 0; t < N; ++t) {
            out[ch][t] = base[t];
        }
    }

    return out;
}
