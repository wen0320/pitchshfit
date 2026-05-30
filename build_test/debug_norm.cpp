#include <cstdio>
#include <cmath>

int main() {
    const int N = 1024;
    const float overlap = 0.75f;
    const int H = (int)(N * (1.0f - overlap));

    float window[N];
    for (int i = 0; i < N; ++i) {
        window[i] = 0.5f * (1.0f - cosf(2.0f * 3.14159265359f * i / (N - 1)));
    }

    int test_pos = H / 2;  // 128
    float cola_gain = 0.0f;
    for (int k = 0; k * H < N; ++k) {
        int idx = test_pos + k * H;
        if (idx < N) cola_gain += window[idx] * window[idx];
    }
    float norm = 2.0f / (N * cola_gain);

    printf("test_pos=%d\n", test_pos);
    printf("Cola gain at test_pos: %.6f\n", cola_gain);
    printf("Norm factor: %.10f\n", norm);
    printf("Norm * N: %.6f\n", norm * N);
    printf("Expected unity: norm * N/2 * cola = %.6f\n", norm * N/2 * cola_gain);

    // Check all positions
    float min_cola = 1e10f, max_cola = 0.0f;
    for (int r = 0; r < H; ++r) {
        float sum = 0.0f;
        for (int k = 0; k * H < N; ++k) {
            int idx = r + k * H;
            if (idx < N) sum += window[idx] * window[idx];
        }
        if (sum < min_cola) min_cola = sum;
        if (sum > max_cola) max_cola = sum;
    }
    printf("Cola range across all positions: [%.6f, %.6f]\n", min_cola, max_cola);

    // What scaling is needed for the test?
    // test_pass.cpp showed: norm factor = 1.334637/N
    // My computed norm = ____/N
    float my_ratio = norm * N;
    printf("My norm*N = %.6f, empirical needs 1.3346\n", my_ratio);
    printf("Ratio: %.4f\n", my_ratio / 1.334637f);

    return 0;
}
