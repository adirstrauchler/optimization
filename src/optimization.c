#include "cache_project.h"

long process_grid_locality(Tile grid[][GRID_COLS], int rows) {
    long checksum = 0;
    for (int i = 0; i < rows; i ++) {
        for (int j = 0; j < GRID_COLS; j ++) {
            Tile *tile = &grid[i][j];
            int sum = 0;
            for (int lane = 0; lane < 12; lane ++) {
                int temp = (short)(tile->values[lane] + tile->deltas[lane]);
                tile->values[lane] = temp;
                sum += temp;
            }
            tile->checksum = sum;
            tile->dirty = 1;
            checksum += sum;
        }
    }
    return checksum;
}

int sum_values_unrolled(const short values[TILE_LANES]) {
    int check = 0;
    for (int i = 0; i < TILE_LANES; i+= 4) {
        check += (values[i] + values[i+1] + values[i+2] + values[i+3]);
    }
    return check;
}

void add_values_simd(short values[TILE_LANES],
                     const short deltas[TILE_LANES]) {
    __m128i v = _mm_loadu_si128((__m128i*)&values[0]);
    __m128i d = _mm_loadu_si128((const __m128i*)&deltas[0]);
    __m128i out = _mm_add_epi16(v, d);
    _mm_storeu_si128((__m128i*)&values[0], out);
    for (int i = 8; i < 12; i ++) {
        values[i] = values[i] + deltas[i];
    }

}

long process_grid_optimized(Tile grid[][GRID_COLS], int rows) {
    long final_sum = 0;
    for (int i = 0; i < rows; i ++) {
        for (int j = 0; j < GRID_COLS; j ++) {
            Tile *tile = &grid[i][j];
            add_values_simd(tile->values, tile->deltas);
            int sum = sum_values_unrolled(tile->values);
            tile->checksum = sum;
            tile->dirty = 1;
            final_sum += sum;
        }
    }
    return final_sum;
}
