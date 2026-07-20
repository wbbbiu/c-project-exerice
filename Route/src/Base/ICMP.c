#include "Base/ICMP.h"

int ICMP_insert(ICMPHash *hash, uint32_t ip, uint16_t id)
{
    if (hash->used_count >= 20) {
        ICMP_lru(hash);
    }
    int index = hash->used_count;
    hash->icmps[index].lan_key = (uint64_t)ip << 16 | (uint64_t)id;
    hash->used_count++;
    clock_gettime(CLOCK_MONOTONIC, &(hash->icmps[index].ts));
    return hash->icmps[index].id;
}
uint64_t WAN_ICMP_query(ICMPHash *hash, uint16_t id)
{
    for (int i = 0; i < hash->used_count; i++) {
        if (hash->icmps[i].id == id) {
            clock_gettime(CLOCK_MONOTONIC, &hash->icmps[i].ts);
            return hash->icmps[i].lan_key;
        }
    }
    return 0;
}
uint16_t LAN_ICMP_Query(ICMPHash *hash, uint32_t ip, uint16_t id)
{
    uint64_t key = (uint64_t)ip << 16 | (uint64_t)id;
    for (int i = 0; i < hash->used_count; i++) {
        if (hash->icmps[i].lan_key == key) {
            clock_gettime(CLOCK_MONOTONIC, &hash->icmps[i].ts);
            return hash->icmps[i].id;
        }
    }
    return ICMP_insert(hash, ip, id);
}
int ICMP_lru(ICMPHash *hash)
{
    struct timespec min_ts;
    int index = 0;
    for (int i = 0; i < hash->used_count; i++) {
        struct timespec ts = hash->icmps[i].ts;
        if (i == 0) {
            min_ts = ts;
        }
        if (ts.tv_sec < min_ts.tv_sec) {
            min_ts = ts;
            index = i;
        }
        if (ts.tv_sec == min_ts.tv_sec && ts.tv_nsec < min_ts.tv_nsec) {
            min_ts = ts;
            index = i;
        }
    }
    hash->icmps[index] = hash->icmps[hash->used_count - 1];
    hash->used_count--;
    return 1;
}
int ICMP_init(ICMPHash *hash)
{
    memset(hash, 0, sizeof(ICMPHash));
    for (int i = 0; i < 20; i++) {
        hash->icmps[i].id = 10 + i;
    }
    return 1;
}