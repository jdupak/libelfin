/*
 * Comprehensive DWARF5 test fixture
 * 
 * This file tests various DWARF5 features including:
 * - Basic types and structs
 * - Enums
 * - Inline functions
 * - Loops and control flow
 * - Local and global variables
 * - Multiple scopes
 * 
 * Compile with: gcc -gdwarf-5 -O0 -c comprehensive.c -o comprehensive-gcc
 *               clang -gdwarf-5 -O0 -c comprehensive.c -o comprehensive-clang
 */

#include <stdint.h>

/* Test struct types */
typedef struct {
    int x;
    float y;
    char name[32];
} Point;

/* Test enum type */
typedef enum {
    RED = 0,
    GREEN = 1,
    BLUE = 2
} Color;

/* Test global variable */
static int global_counter = 0;

/* Test static inline function */
static inline int square(int x) {
    return x * x;
}

/* Test function with multiple parameters and local variables */
int process_point(Point* p, Color c) {
    int result = 0;
    
    /* Test conditional */
    if (p != 0) {
        switch (c) {
            case RED:   result = p->x; break;
            case GREEN: result = (int)p->y; break;
            case BLUE:  result = square(p->x); break;
        }
    }
    
    /* Test loop */
    for (int i = 0; i < 10; i++) {
        result += i;
        global_counter++;
    }
    
    return result;
}

/* Test nested scopes */
int nested_scopes(int n) {
    int outer = 1;
    {
        int inner1 = 2;
        {
            int inner2 = 3;
            {
                int inner3 = 4;
                {
                    int inner4 = 5;
                    outer = inner1 + inner2 + inner3 + inner4 + n;
                }
            }
        }
    }
    return outer;
}

/* Test array parameter */
int sum_array(int arr[], int size) {
    int sum = 0;
    for (int i = 0; i < size; i++) {
        sum += arr[i];
    }
    return sum;
}

/* Test pointer arithmetic */
int* find_value(int* arr, int size, int target) {
    for (int i = 0; i < size; i++) {
        if (arr[i] == target) {
            return &arr[i];
        }
    }
    return 0;
}

/* Main entry point */
int main() {
    Point p = {10, 20.5f, "test"};
    int arr[] = {1, 2, 3, 4, 5};
    
    int r1 = process_point(&p, GREEN);
    int r2 = nested_scopes(100);
    int r3 = sum_array(arr, 5);
    int* found = find_value(arr, 5, 3);
    
    return (r1 + r2 + r3 + (found ? *found : 0)) & 0xFF;
}
