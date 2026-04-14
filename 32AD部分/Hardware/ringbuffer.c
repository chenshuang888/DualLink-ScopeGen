#include "ringbuffer.h"
#include <string.h>




void rt_ringbuffer_init(struct rt_ringbuffer *rb, uint16_t *pool, int16_t size)
{
    rb->buffer_ptr = pool;
    rb->buffer_size = size;
    rb->read_mirror = 0;
    rb->read_index = 0;
    rb->write_mirror = 0;
    rb->write_index = 0;
}

void rt_ringbuffer_reset(struct rt_ringbuffer *rb)
{
    rb->read_mirror = 0;
    rb->read_index = 0;
    rb->write_mirror = 0;
    rb->write_index = 0;
}

uint32_t rt_ringbuffer_put(struct rt_ringbuffer *rb, const uint16_t *ptr, uint16_t length)
{
    uint16_t size;

    if (length > rt_ringbuffer_space_len(rb))
        length = rt_ringbuffer_space_len(rb);

    if (rb->write_index + length <= rb->buffer_size)
    {
        memcpy(&rb->buffer_ptr[rb->write_index], ptr, length);
        rb->write_index += length;
        if (rb->write_index == rb->buffer_size)
        {
            rb->write_index = 0;
            rb->write_mirror = !rb->write_mirror;
        }
    }
    else
    {
        size = rb->buffer_size - rb->write_index;
        memcpy(&rb->buffer_ptr[rb->write_index], ptr, size);
        memcpy(&rb->buffer_ptr[0], ptr + size, length - size);
        rb->write_index = length - size;
        rb->write_mirror = !rb->write_mirror;
    }

    return length;
}

uint32_t rt_ringbuffer_put_force(struct rt_ringbuffer *rb, const uint16_t *ptr, uint16_t length)
{
    uint16_t space_len = rt_ringbuffer_space_len(rb);

    if (length > rb->buffer_size)
    {
        ptr = ptr + (length - rb->buffer_size);
        length = rb->buffer_size;
    }

    rt_ringbuffer_put(rb, ptr, length);

    return length;
}

uint32_t rt_ringbuffer_putchar(struct rt_ringbuffer *rb, const uint16_t ch)
{
    if (rt_ringbuffer_space_len(rb) == 0)
        return 0;

    rb->buffer_ptr[rb->write_index] = ch;

    if (++rb->write_index >= rb->buffer_size)
    {
        rb->write_index = 0;
        rb->write_mirror = !rb->write_mirror;
    }

    return 1;
}

uint32_t rt_ringbuffer_putchar_force(struct rt_ringbuffer *rb, const uint16_t ch)
{
    rb->buffer_ptr[rb->write_index] = ch;

    if (++rb->write_index >= rb->buffer_size)
    {
        rb->write_index = 0;
        rb->write_mirror = !rb->write_mirror;
    }

    return 1;
}

uint32_t rt_ringbuffer_get(struct rt_ringbuffer *rb, uint16_t *ptr, uint16_t length)
{
    uint16_t size;

    if (length > rt_ringbuffer_data_len(rb))
        length = rt_ringbuffer_data_len(rb);

    if (rb->read_index + length <= rb->buffer_size)
    {
        memcpy(ptr, &rb->buffer_ptr[rb->read_index], length);
        rb->read_index += length;
        if (rb->read_index == rb->buffer_size)
        {
            rb->read_index = 0;
            rb->read_mirror = !rb->read_mirror;
        }
    }
    else
    {
        size = rb->buffer_size - rb->read_index;
        memcpy(ptr, &rb->buffer_ptr[rb->read_index], size);
        memcpy(ptr + size, &rb->buffer_ptr[0], length - size);
        rb->read_index = length - size;
        rb->read_mirror = !rb->read_mirror;
    }

    return length;
}

uint32_t rt_ringbuffer_getchar(struct rt_ringbuffer *rb, uint16_t *ch)
{
    if (rt_ringbuffer_data_len(rb) == 0)
        return 0;

    *ch = rb->buffer_ptr[rb->read_index];

    if (++rb->read_index >= rb->buffer_size)
    {
        rb->read_index = 0;
        rb->read_mirror = !rb->read_mirror;
    }

    return 1;
}

uint32_t rt_ringbuffer_peek(struct rt_ringbuffer *rb, uint16_t **ptr)
{
    if (rb->read_index + rt_ringbuffer_data_len(rb) <= rb->buffer_size)
    {
        *ptr = &rb->buffer_ptr[rb->read_index];
        return rt_ringbuffer_data_len(rb);
    }
    else
    {
        *ptr = &rb->buffer_ptr[rb->read_index];
        return rb->buffer_size - rb->read_index;
    }
}

uint32_t rt_ringbuffer_data_len(struct rt_ringbuffer *rb)
{
    if (rb->read_index == rb->write_index)
    {
        return rb->read_mirror == rb->write_mirror ? 0 : rb->buffer_size;
    }
    else if (rb->read_index < rb->write_index)
    {
        return rb->write_index - rb->read_index;
    }
    else
    {
        return rb->buffer_size - rb->read_index + rb->write_index;
    }
}
