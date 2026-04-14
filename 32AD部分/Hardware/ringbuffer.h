#ifndef __RINGBUFFER_H
#define __RINGBUFFER_H

#include <stdint.h>
#include "main.h"

struct rt_ringbuffer
{
    uint16_t *buffer_ptr;
    uint16_t read_mirror : 1;
    uint16_t read_index : 15;
    uint16_t write_mirror : 1;
    uint16_t write_index : 15;
    int16_t buffer_size;
};

enum rt_ringbuffer_state
{
    RT_RINGBUFFER_EMPTY,
    RT_RINGBUFFER_FULL,
    RT_RINGBUFFER_HALFFULL,
};

void rt_ringbuffer_init(struct rt_ringbuffer *rb, uint16_t *pool, int16_t size);
void rt_ringbuffer_reset(struct rt_ringbuffer *rb);

uint32_t rt_ringbuffer_put(struct rt_ringbuffer *rb, const uint16_t *ptr, uint16_t length);
uint32_t rt_ringbuffer_put_force(struct rt_ringbuffer *rb, const uint16_t *ptr, uint16_t length);
uint32_t rt_ringbuffer_putchar(struct rt_ringbuffer *rb, const uint16_t ch);
uint32_t rt_ringbuffer_putchar_force(struct rt_ringbuffer *rb, const uint16_t ch);

uint32_t rt_ringbuffer_get(struct rt_ringbuffer *rb, uint16_t *ptr, uint16_t length);
uint32_t rt_ringbuffer_getchar(struct rt_ringbuffer *rb, uint16_t *ch);
uint32_t rt_ringbuffer_peek(struct rt_ringbuffer *rb, uint16_t **ptr);

uint32_t rt_ringbuffer_data_len(struct rt_ringbuffer *rb);
#define rt_ringbuffer_space_len(rb) ((rb)->buffer_size - rt_ringbuffer_data_len(rb))

#endif /* __RINGBUFFER_H__ */
