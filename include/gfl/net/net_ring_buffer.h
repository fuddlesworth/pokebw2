#ifndef POKEBW2_GFL_NET_NET_RING_BUFFER_H
#define POKEBW2_GFL_NET_NET_RING_BUFFER_H

#include "types.h"

// A ring buffer of bytes for the network library (net_ring_buff.c, a name the ROM does not embed; pokeplatinum's
// comm_ring_buffer.c is the same code)

typedef struct {
    u8 *pDataArea;
    int size;
    // Set by net_system.c when data from a machine arrives
    BOOL received;
    // Where reading and writing continue
    s16 startPosition;
    // volatile: the original reloads it at each use; the receive path advances it while the main loop reads the buffer
    volatile s16 endPosition;
} NetRingBuffer;

void NetRingBuffer_Init(NetRingBuffer *ring, u8 *pDataArea, int size);
// Writes size bytes, or sets the network error if they do not fit
void NetRingBuffer_Write(NetRingBuffer *ring, const u8 *pDataArea, int size);
// Reads up to size bytes, and at most max, returning how many it read
int NetRingBuffer_Read(NetRingBuffer *ring, u8 *dest, int size, int max);
u8 NetRingBuffer_ReadByte(NetRingBuffer *ring);
// A big-endian u16
int NetRingBuffer_ReadU16(NetRingBuffer *ring);
int NetRingBuffer_GetUsedSize(NetRingBuffer *ring);
int NetRingBuffer_GetFreeSize(NetRingBuffer *ring);
// Makes what has been written readable, which needs nothing here
void NetRingBuffer_Commit(NetRingBuffer *ring);

#endif // POKEBW2_GFL_NET_NET_RING_BUFFER_H
