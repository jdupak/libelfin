/*
 * RISC-V Comprehensive DWARF5 test fixture
 * 
 * This file is designed for cross-compilation to RISC-V targets.
 * It tests various features relevant to QtRvSim debugging:
 * - Basic types and structs
 * - Function calls and returns
 * - Loops (important for line table coverage)
 * - Inline functions
 * 
 * Compile with:
 *   RV32: riscv32-unknown-elf-gcc -gdwarf-5 -O0 -march=rv32imac -mabi=ilp32 \
 *         -c riscv_comprehensive.c -o riscv32-comprehensive.o
 *   RV64: riscv64-unknown-elf-gcc -gdwarf-5 -O0 -march=rv64gc -mabi=lp64d \
 *         -c riscv_comprehensive.c -o riscv64-comprehensive.o
 *   RV64 Linux: riscv64-linux-gnu-gcc -gdwarf-5 -O0 \
 *         -c riscv_comprehensive.c -o riscv64-linux-comprehensive.o
 */

#include <stdint.h>

/* Test basic types */
typedef struct {
    int32_t x;
    int32_t y;
} Point;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} Color;

/* Test global variables */
static int32_t global_value = 42;
static const char* global_string = "RISC-V test";

/* Test inline function */
static inline int32_t square(int32_t x) {
    return x * x;
}

/* Test inline function with multiple operations */
static inline int32_t max(int32_t a, int32_t b) {
    return (a > b) ? a : b;
}

/* Function with multiple locals - tests register allocation */
int32_t compute(Point* p, int32_t n) {
    int32_t result = 0;
    int32_t temp = 0;
    
    /* Test loop - important for line table coverage */
    for (int32_t i = 0; i < n; i++) {
        temp = p->x + p->y;
        result += temp;
        p++;
    }
    
    return result;
}

/* Function with array access */
int32_t sum_points(Point points[], int32_t count) {
    int32_t sum = 0;
    
    for (int32_t i = 0; i < count; i++) {
        sum += points[i].x;
        sum += points[i].y;
    }
    
    return sum;
}

/* Function with conditionals */
int32_t classify(int32_t value) {
    if (value < 0) {
        return -1;
    } else if (value == 0) {
        return 0;
    } else if (value < 100) {
        return 1;
    } else {
        return 2;
    }
}

/* Function with nested loops */
int32_t matrix_trace(int32_t* matrix, int32_t size) {
    int32_t trace = 0;
    
    for (int32_t i = 0; i < size; i++) {
        for (int32_t j = 0; j < size; j++) {
            if (i == j) {
                trace += matrix[i * size + j];
            }
        }
    }
    
    return trace;
}

/* Recursive function */
int32_t fibonacci(int32_t n) {
    if (n <= 1) {
        return n;
    }
    return fibonacci(n - 1) + fibonacci(n - 2);
}

/* Color manipulation - tests struct access */
Color blend_colors(Color c1, Color c2) {
    Color result;
    result.r = (c1.r + c2.r) / 2;
    result.g = (c1.g + c2.g) / 2;
    result.b = (c1.b + c2.b) / 2;
    result.a = max(c1.a, c2.a);
    return result;
}

/* Test function calls */
int main() {
    /* Local variables */
    Point points[3] = {{1, 2}, {3, 4}, {5, 6}};
    Color c1 = {255, 0, 0, 255};
    Color c2 = {0, 255, 0, 255};
    
    /* Function calls */
    int32_t sum = compute(points, 3);
    int32_t total = sum_points(points, 3);
    int32_t class_val = classify(sum);
    int32_t sq = square(sum);
    
    /* Matrix operation */
    int32_t matrix[9] = {1, 0, 0, 0, 2, 0, 0, 0, 3};
    int32_t trace = matrix_trace(matrix, 3);
    
    /* Recursive call */
    int32_t fib = fibonacci(10);
    
    /* Color blending */
    Color blended = blend_colors(c1, c2);
    
    /* Combine results */
    int32_t result = sum + total + class_val + sq + trace + fib + blended.r;
    result += global_value;
    
    return result & 0xFF;
}
