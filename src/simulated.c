#include "cache_project.h"

void process_grid_optimized_simulated(Tile *grid,
                                      int rows,
                                      int columns,
                                      Cache *cache) {

    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            Tile *tile = &grid[row * columns + column];
            int sum = 0;
            
            for (int lane = 0; lane < TILE_LANES; lane++) {

                cache_access(cache, (int) value_byte_offset(row, column, lane, columns), 0);
                short value = tile->values[lane];

                cache_access(cache, (int)delta_byte_offset(row, column, lane, columns), 0);
                short delta = tile->deltas[lane];

                int temp = (short)(value + delta);
                cache_access(cache, (int)value_byte_offset(row, column, lane, columns), 1);
                
                tile->values[lane] = temp;
                sum += temp;

            }
            cache_access(cache, (int)checksum_byte_offset(row, column, columns), 1);
            tile->checksum = sum;
            cache_access(cache, (int)dirty_byte_offset(row, column, columns), 1);
            tile->dirty = 1;
            
        }
    }}


CacheChoice choose_cache_configuration(void) {
    CacheChoice choice;

    choice.replacement_policy = REPLACEMENT_FIFO;
    choice.write_policy = WRITE_BACK;
    choice.allocation_policy = NO_WRITE_ALLOCATE;
    return choice;
}
