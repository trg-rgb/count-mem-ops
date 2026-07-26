/* Small test input for the count-mem-ops pass.
 *
 * Two functions with deliberately different memory profiles so the per-function
 * output is meaningful: sum_array is load-heavy (it reads a[i]), fill is
 * store-heavy (it writes buf[i]). main sets up the arrays and calls them.
 *
 * Compile at -O0 so every source-level memory access stays an explicit load or
 * store in the IR. At higher optimization levels the mem2reg pass promotes many
 * of these locals into SSA registers, which removes the loads/stores. That is
 * itself the point worth understanding: what counts as a "memory op" depends on
 * the optimization level, and DFI instrumentation cares about the real memory
 * accesses that survive, so where in the pipeline you run matters.
 */

#include <stdio.h>

int sum_array(const int *a, int n) {
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += a[i];
    }
    return total;
}

void fill(int *buf, int n, int base) {
    for (int i = 0; i < n; i++) {
        buf[i] = base + i;
    }
}

int main(void) {
    int data[4] = {10, 20, 30, 40};
    int out[4];
    int s = sum_array(data, 4);
    fill(out, 4, s);
    printf("%d %d\n", s, out[3]);
    return 0;
}
