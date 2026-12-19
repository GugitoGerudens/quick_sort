#include "sort.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

namespace {

constexpr int kTrials = 9;

std::vector<int> reverse_pattern(int size) {
    std::vector<int> data(size);
    std::iota(data.begin(), data.end(), 1);
    std::reverse(data.begin(), data.end());
    return data;
}

int repetitions(int size) {
    if (size <= 16) {
        return 200000;
    }
    if (size <= 32) {
        return 80000;
    }
    if (size <= 64) {
        return 20000;
    }
    if (size <= 128) {
        return 8000;
    }
    if (size <= 256) {
        return 2000;
    }
    return 500;
}

template <typename SortFn>
double nanoseconds_per_sort(const std::vector<int>& pattern, int reps, SortFn sort_fn) {
    std::vector<int> data(pattern.size());
    volatile int sink = 0;

    auto started = std::chrono::steady_clock::now();
    for (int i = 0; i < reps; ++i) {
        std::copy(pattern.begin(), pattern.end(), data.begin());
        sort_fn(data.data(), data.data() + data.size());
        sink += data[0] + data[data.size() / 2] + data.back();
    }
    auto with_sort = std::chrono::steady_clock::now() - started;

    started = std::chrono::steady_clock::now();
    for (int i = 0; i < reps; ++i) {
        std::copy(pattern.begin(), pattern.end(), data.begin());
        sink += data[0] + data[data.size() / 2] + data.back();
    }
    auto copy_only = std::chrono::steady_clock::now() - started;

    if (sink == 0x7fffffff) {
        std::cout << sink << "\n";
    }

    auto net = with_sort - copy_only;
    if (net.count() < 0) {
        net = with_sort;
    }
    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(net).count();
    return static_cast<double>(ns) / static_cast<double>(reps);
}

struct Summary {
    double median;
    double low;
    double high;
};

Summary summarize(std::vector<double> samples) {
    std::sort(samples.begin(), samples.end());
    Summary summary;
    summary.low = samples.front();
    summary.high = samples.back();
    summary.median = samples[samples.size() / 2];
    return summary;
}

bool sorted_ascending(const std::vector<int>& data) {
    for (std::size_t i = 1; i < data.size(); ++i) {
        if (data[i] < data[i - 1]) {
            return false;
        }
    }
    return true;
}

void write_csv(
    const char* path,
    const std::vector<int>& sizes,
    const std::vector<Summary>& insertion,
    const std::vector<Summary>& quick) {
    std::ofstream out(path);
    out << "size,insertion_median_ns,quicksort_median_ns,"
           "insertion_min_ns,insertion_max_ns,quicksort_min_ns,quicksort_max_ns\n";
    out.setf(std::ios::fixed);
    out.precision(1);
    for (std::size_t i = 0; i < sizes.size(); ++i) {
        out << sizes[i] << "," << insertion[i].median << "," << quick[i].median << ","
            << insertion[i].low << "," << insertion[i].high << "," << quick[i].low << ","
            << quick[i].high << "\n";
    }
}

void write_svg(
    const char* path,
    const std::vector<int>& sizes,
    const std::vector<Summary>& insertion,
    const std::vector<Summary>& quick,
    int cutoff) {
    constexpr int kPlotMaxSize = 80;
    int last = 0;
    for (int i = 0; i < static_cast<int>(sizes.size()); ++i) {
        if (sizes[i] > kPlotMaxSize) {
            break;
        }
        last = i;
    }

    double y_max = 0.0;
    for (int i = 0; i <= last; ++i) {
        y_max = std::max(y_max, std::max(insertion[i].median, quick[i].median));
    }
    y_max *= 1.15;
    if (y_max <= 0.0) {
        y_max = 1.0;
    }

    const int width = 960;
    const int height = 560;
    const int left = 90;
    const int right = 30;
    const int top = 50;
    const int bottom = 70;
    const double x0 = sizes.front();
    const double x1 = sizes[last];
    const double plot_w = width - left - right;
    const double plot_h = height - top - bottom;

    auto x_of = [&](int size) {
        if (x1 == x0) {
            return static_cast<double>(left);
        }
        return left + (size - x0) * plot_w / (x1 - x0);
    };
    auto y_of = [&](double ns) { return top + (1.0 - ns / y_max) * plot_h; };

    std::ofstream out(path);
    out.setf(std::ios::fixed);
    out.precision(1);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width << "\" height=\""
        << height << "\" viewBox=\"0 0 " << width << " " << height << "\">\n";
    out << "<rect width=\"100%\" height=\"100%\" fill=\"white\"/>\n";
    out << "<text x=\"" << width / 2
        << "\" y=\"28\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"18\">"
           "QuickSort и InsertionSort</text>\n";

    for (int tick = 0; tick <= 4; ++tick) {
        double value = y_max * tick / 4.0;
        double y = y_of(value);
        out << "<line x1=\"" << left << "\" y1=\"" << y << "\" x2=\"" << width - right
            << "\" y2=\"" << y << "\" stroke=\"#e6e6e6\"/>\n";
        out << "<text x=\"" << left - 8 << "\" y=\"" << y + 4
            << "\" text-anchor=\"end\" font-family=\"sans-serif\" font-size=\"12\">" << value
            << "</text>\n";
    }

    out << "<line x1=\"" << left << "\" y1=\"" << top << "\" x2=\"" << left << "\" y2=\""
        << top + plot_h << "\" stroke=\"black\"/>\n";
    out << "<line x1=\"" << left << "\" y1=\"" << top + plot_h << "\" x2=\"" << width - right
        << "\" y2=\"" << top + plot_h << "\" stroke=\"black\"/>\n";

    for (int i = 0; i <= last; ++i) {
        int size = sizes[i];
        bool labeled = size == 2 || size == 10 || size == 16 || size == 24 || size == 32 ||
                       size == 48 || size == 64 || size == 80;
        if (!labeled) {
            continue;
        }
        double x = x_of(size);
        out << "<text x=\"" << x << "\" y=\"" << top + plot_h + 20
            << "\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"12\">"
            << size << "</text>\n";
    }

    auto polyline = [&](const std::vector<Summary>& series, const char* color) {
        out << "<polyline fill=\"none\" stroke=\"" << color << "\" stroke-width=\"2\" points=\"";
        for (int i = 0; i <= last; ++i) {
            if (i != 0) {
                out << " ";
            }
            out << x_of(sizes[i]) << "," << y_of(series[i].median);
        }
        out << "\"/>\n";
    };
    polyline(insertion, "#1f77b4");
    polyline(quick, "#d62728");

    if (cutoff >= sizes.front() && cutoff <= sizes[last]) {
        double x = x_of(cutoff);
        out << "<line x1=\"" << x << "\" y1=\"" << top << "\" x2=\"" << x << "\" y2=\""
            << top + plot_h << "\" stroke=\"#2ca02c\" stroke-dasharray=\"5 4\"/>\n";
        out << "<text x=\"" << x + 6 << "\" y=\"" << top + 16
            << "\" font-family=\"sans-serif\" font-size=\"13\" fill=\"#2ca02c\">порог "
            << cutoff << "</text>\n";
    }

    out << "<line x1=\"" << width - 280 << "\" y1=\"48\" x2=\"" << width - 250
        << "\" y2=\"48\" stroke=\"#1f77b4\" stroke-width=\"2\"/>\n";
    out << "<text x=\"" << width - 244
        << "\" y=\"52\" font-family=\"sans-serif\" font-size=\"13\">InsertionSort</text>\n";
    out << "<line x1=\"" << width - 280 << "\" y1=\"70\" x2=\"" << width - 250
        << "\" y2=\"70\" stroke=\"#d62728\" stroke-width=\"2\"/>\n";
    out << "<text x=\"" << width - 244
        << "\" y=\"74\" font-family=\"sans-serif\" font-size=\"13\">QuickSort</text>\n";
    out << "<text x=\"" << width / 2 << "\" y=\"" << height - 16
        << "\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"14\">размер "
           "массива</text>\n";
    out << "<text x=\"18\" y=\"" << height / 2
        << "\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"14\" "
           "transform=\"rotate(-90 18 "
        << height / 2 << ")\">наносекунды на сортировку</text>\n";
    out << "</svg>\n";
}

int choose_cutoff(const std::vector<int>& sizes, const std::vector<Summary>& insertion,
                  const std::vector<Summary>& quick) {
    for (int i = 0; i < static_cast<int>(sizes.size()); ++i) {
        bool quick_stays_faster = true;
        for (int k = i; k < static_cast<int>(sizes.size()); ++k) {
            if (!(quick[k].median < insertion[k].median)) {
                quick_stays_faster = false;
                break;
            }
        }
        if (!quick_stays_faster) {
            continue;
        }
        if (i == 0) {
            return 1;
        }
        return sizes[i - 1];
    }
    return sizes.back();
}

}  // namespace

int main(int argc, char** argv) {
    const int sizes_array[] = {2,  3,  4,  5,  6,  7,  8,  10, 12, 14, 16,  20,  24,
                               28, 32, 40, 48, 64, 80, 96, 128, 160, 192, 256, 384, 512};
    std::vector<int> sizes(std::begin(sizes_array), std::end(sizes_array));
    std::vector<Summary> insertion(sizes.size());
    std::vector<Summary> quick(sizes.size());

    auto less = [](int a, int b) { return a < b; };

    for (std::size_t index = 0; index < sizes.size(); ++index) {
        int size = sizes[index];
        std::vector<int> pattern = reverse_pattern(size);
        std::vector<int> check = pattern;
        sort(check.data(), check.data() + check.size(), less, 1);
        if (!sorted_ascending(check)) {
            std::cerr << "sort failed for size " << size << "\n";
            return 1;
        }

        int reps = repetitions(size);
        std::vector<int> warm = pattern;
        insertion_sort(warm.data(), warm.data() + warm.size(), less);
        sort(warm.data(), warm.data() + warm.size(), less, 1);

        std::vector<double> insertion_samples;
        std::vector<double> quick_samples;
        insertion_samples.reserve(kTrials);
        quick_samples.reserve(kTrials);
        for (int trial = 0; trial < kTrials; ++trial) {
            insertion_samples.push_back(nanoseconds_per_sort(
                pattern, reps, [&](int* first, int* last) { insertion_sort(first, last, less); }));
            quick_samples.push_back(nanoseconds_per_sort(
                pattern, reps, [&](int* first, int* last) { sort(first, last, less, 1); }));
        }
        insertion[index] = summarize(insertion_samples);
        quick[index] = summarize(quick_samples);
        std::cout << size << "\t" << insertion[index].median << "\t" << quick[index].median
                  << "\n";
    }

    int measured = choose_cutoff(sizes, insertion, quick);
    int cutoff = kInsertionCutoff;
    if (argc >= 2) {
        cutoff = std::atoi(argv[1]);
    }
    std::cout << "measured " << measured << "\n";
    std::cout << "cutoff " << cutoff << "\n";

    write_csv("threshold.csv", sizes, insertion, quick);
    write_svg("threshold.svg", sizes, insertion, quick, cutoff);
    return 0;
}
