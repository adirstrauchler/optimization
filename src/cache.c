#include "cache_project.h"

void cache_init(Cache *cache,
                int capacity,
                int replacement_policy,
                int write_policy,
                int allocation_policy) {
    for (int i = 0; i < MAX_CACHE_LINES; i++) {
        CacheLine * cl = & (cache->lines[i]);
        cl->line_number = -1;
        cl->valid = -1;
        cl->dirty = 0;
        cl->inserted_at = 2147483647;
        cl->last_used_at = 2147483647;
    }
    cache->capacity = capacity;
    cache->replacement_policy = replacement_policy;
    cache->write_policy = write_policy;
    cache->allocation_policy = allocation_policy;
    cache->clock = 0;
    cache->random_state = 1;
    cache->hits = 0;
    cache->misses = 0;
    cache->evictions = 0;
    cache->write_backs = 0;
    cache->lower_level_writes = 0;
}

int cache_find_line(const Cache *cache, int line_number) {
    for (int i = 0; i < MAX_CACHE_LINES; i++) {
        CacheLine cl = cache->lines[i];
        if (cl.line_number == line_number) {
            return i;
        }
    }
    return -1;
}

int choose_fifo(const Cache *cache) {
    int min_inserted_at = 2147483647;
    int min_line = -1;
    for (int i = 0; i < MAX_CACHE_LINES; i++) {
        CacheLine cl = cache->lines[i];
        if (cl.inserted_at < min_inserted_at) {
            min_inserted_at = cl.inserted_at;
            min_line = i;
        }
    }
    return min_line;
}

int choose_lru(const Cache *cache) {
    int min_used_at = 2147483647;
    int min_line = -1;
    for (int i = 0; i < MAX_CACHE_LINES; i++) {
        CacheLine cl = cache->lines[i];
        if (cl.last_used_at < min_used_at) {
            min_used_at = cl.last_used_at;
            min_line = i;
        }
    }
    return min_line;
}

int choose_random(Cache *cache) {
    return cache->random_state;
}

void cache_access(Cache *cache, int byte_address, int is_write) {
    int line_number = byte_address/CACHE_LINE_BYTES;
    int line = cache_find_line(cache, line_number);
    if (line >= 0) {
        CacheLine *cl = &cache->lines[cache_find_line(cache, line_number)];
        cache->hits++;
        if (is_write && cache->write_policy == WRITE_THROUGH) {
            cache->lower_level_writes++;
            cl->last_used_at = cache->clock;
        } else if (is_write && cache->write_policy == WRITE_BACK){
            cl->dirty = 1;
            cl->last_used_at = cache->clock;
        } else {
            cl->last_used_at = cache->clock;
        }
    } else {
        cache->misses++;
        if (is_write && cache->allocation_policy == NO_WRITE_ALLOCATE){
            cache->lower_level_writes++;
            cache->clock ++;
            return;
        }
        int full = 1;
        CacheLine *cl = NULL;
        for (int j = 0; j < cache->capacity; j ++) {
            if (cache->lines[j].valid == -1) {
                full = 0;
                cl = & cache->lines[j];
                cl->line_number = line_number;
                cl->valid = 1;
                cl->dirty = 0;
                cl->inserted_at = cache->clock;
                cl->last_used_at = cache->clock;
                break;
            }
        }   
        if (full) {
            cache->evictions++;
            int del = -1;
            if (cache->replacement_policy == REPLACEMENT_FIFO) {
                del = choose_fifo(cache);
            } else if (cache->replacement_policy == REPLACEMENT_LRU) {
                del = choose_lru(cache);
            } else {
                del = choose_random(cache);
            }
            cl = &cache->lines[del];

            if (cache->allocation_policy == WRITE_ALLOCATE && cl->dirty == 1) {
                cache->write_backs++;
                cache->lower_level_writes++;
            }
        } 
        if (is_write && cache->write_policy == WRITE_THROUGH) {            
            cache->lower_level_writes++;
        }
        cl->line_number = line_number;
        cl->valid = 1;
        if (is_write && cache->allocation_policy == WRITE_ALLOCATE && cache->write_policy != WRITE_THROUGH) {
            cl->dirty = 1;
        } else {
            cl->dirty = 0;
        }
        cl->inserted_at = cache->clock;
        cl->last_used_at = cache->clock;
    }
    cache->clock ++;
}

void cache_flush(Cache *cache) {
    for (int i = 0; i < MAX_CACHE_LINES; i++) {
        int del = -1;
        if (cache->replacement_policy == REPLACEMENT_FIFO) {
            del = choose_fifo(cache);
        } else if (cache->replacement_policy == REPLACEMENT_LRU) {
            del = choose_lru(cache);
        } else {
            del = choose_random(cache);
        }
        if (del == -1) {
            return;
        }
        CacheLine *c = &cache->lines[del];
        cache->evictions++;
        if (c->dirty) {
            cache->write_backs++;
            cache->lower_level_writes++;
        }
        c->dirty = 0;
        c->inserted_at = 2147483647;
        c->last_used_at = 2147483647;
        cache->capacity++;
    }
}
