// quicksort.cpp
// 排序演算法展示：手寫最佳快速排序 vs production 最佳 std::sort
//
// 這個檔案包含兩部分：
//   1. 最佳化的快速排序 —— 隨機 pivot + 三路分割 + 插入排序截止 + 遞迴深度控制
//      （手寫快速排序的最佳形態）
//   2. 效能比較（benchmark）—— 在不同輸入下比較 quicksort 與 std::sort
//
// 結論：production 程式碼請直接使用 std::sort。它是 introsort
// （快速排序＋堆積排序＋插入排序的混血），已經處理掉所有邊界情況，
// 且經過高度最佳化，手寫版本主要價值在於學習。
//
// 編譯：g++ -std=c++17 -O2 -o quicksort quicksort.cpp
// 執行：./quicksort

#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

namespace {

// ===== 第一部分：最佳化快速排序 =====

// 小子陣列改用插入排序的門檻
constexpr int kInsertionCutoff = 16;

// 插入排序：對小陣列簡單又有效
void insertionSort(std::vector<int>& arr, int left, int right) {
    for (int i = left + 1; i <= right; ++i) {
        int key = arr[i];
        int j = i - 1;
        while (j >= left && arr[j] > key) {
            arr[j + 1] = arr[j];
            --j;
        }
        arr[j + 1] = key;
    }
}

// 三路分割（Dutch national flag）：
// 將 [left, right] 重排為 < pivot | == pivot | > pivot；回傳 == 區域邊界 [lt, gt]
std::pair<int, int> threeWayPartition(std::vector<int>& arr, int left, int right) {
    static std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(left, right);
    std::swap(arr[dist(rng)], arr[left]);  // 隨機 pivot 放到 left

    const int pivot = arr[left];
    int lt = left;     // [left, lt)  < pivot
    int i = left + 1;  // [lt, i)     == pivot
    int gt = right;    // (gt, right] > pivot

    while (i <= gt) {
        if (arr[i] < pivot) {
            std::swap(arr[lt++], arr[i++]);
        } else if (arr[i] > pivot) {
            std::swap(arr[i], arr[gt--]);  // i 不前進，換過來的元素還需檢查
        } else {
            ++i;
        }
    }
    return {lt, gt};
}

// 快速排序主體：較小的一側遞迴、較大的一側用迴圈（遞迴深度 O(log n)）
void quickSortRange(std::vector<int>& arr, int left, int right) {
    while (left < right) {
        if (right - left + 1 <= kInsertionCutoff) {
            insertionSort(arr, left, right);
            return;
        }
        auto [lt, gt] = threeWayPartition(arr, left, right);
        if (lt - left < right - gt) {  // 左側較小
            quickSortRange(arr, left, lt - 1);
            left = gt + 1;             // 較大側（右）交給迴圈
        } else {                       // 右側較小或相等
            quickSortRange(arr, gt + 1, right);
            right = lt - 1;            // 較大側（左）交給迴圈
        }
    }
}

// 公開介面：排序整個 vector
void quickSort(std::vector<int>& arr) {
    if (arr.size() > 1) {
        quickSortRange(arr, 0, static_cast<int>(arr.size()) - 1);
    }
}

// ===== 第二部分：benchmark 工具 =====

constexpr int kBenchmarkN = 1000000;  // 測試規模
constexpr int kBenchmarkRuns = 3;     // 重複次數，取最佳值以降低噪音

enum class InputMode { Random, Sorted, ManyDuplicates };

// 產生測試資料
std::vector<int> makeData(int n, InputMode mode) {
    std::mt19937 rng{std::random_device{}()};
    std::vector<int> data(n);
    switch (mode) {
        case InputMode::Random: {
            std::uniform_int_distribution<int> dist(0, 1000000);
            for (int& x : data) x = dist(rng);
            break;
        }
        case InputMode::Sorted:
            for (int i = 0; i < n; ++i) data[i] = i;  // 已排序（快速排序的惡意輸入）
            break;
        case InputMode::ManyDuplicates: {
            std::uniform_int_distribution<int> dist(0, 9);  // 只有 10 種相異值
            for (int& x : data) x = dist(rng);
            break;
        }
    }
    return data;
}

// 計時：每輪使用全新的 copy，回傳最佳毫秒數
template <typename SortFn>
double bestTimeMs(const std::vector<int>& data, SortFn sortFn, int runs) {
    double best = 1e18;
    for (int r = 0; r < runs; ++r) {
        std::vector<int> copy = data;
        auto t0 = std::chrono::steady_clock::now();
        sortFn(copy);
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        if (ms < best) best = ms;
    }
    return best;
}

const char* modeName(InputMode mode) {
    switch (mode) {
        case InputMode::Random: return "隨機資料";
        case InputMode::Sorted: return "已排序資料";
        case InputMode::ManyDuplicates: return "大量重複";
    }
    return "?";
}

}  // namespace

int main() {
    // 正確性展示
    std::vector<int> data = {38, 27, 43, 3, 9, 82, 10, 1};
    quickSort(data);
    std::cout << "quicksort 正確性: "
              << (std::is_sorted(data.begin(), data.end()) ? "PASS" : "FAIL")
              << "\n\n";

    // 效能比較：quicksort vs std::sort
    std::cout << "Benchmark (n = " << kBenchmarkN
              << "，best of " << kBenchmarkRuns << " runs，單位 ms)\n";
    std::cout << "-------------------------------------------------\n";
    for (int m = 0; m <= 2; ++m) {
        InputMode mode = static_cast<InputMode>(m);
        std::vector<int> input = makeData(kBenchmarkN, mode);

        double qs = bestTimeMs(input, quickSort, kBenchmarkRuns);
        double ss = bestTimeMs(input,
                               [](std::vector<int>& v) { std::sort(v.begin(), v.end()); },
                               kBenchmarkRuns);

        std::cout << modeName(mode) << "\n"
                  << "  quicksort: " << qs << " ms\n"
                  << "  std::sort: " << ss << " ms\n";
    }
    std::cout << "-------------------------------------------------\n";
    std::cout << "結論：production 請直接用 std::sort（introsort），\n"
              << "      手寫版本適合學習與面試展示。\n";

    return 0;
}