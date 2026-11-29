#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/net/net_ring_buffer.h"
#include "gfl/net/net_system.h"

static int NetRingBuffer_Peek(NetRingBuffer *ring, u8 *dest, int size, int max);
static int NetRingBuffer_WrapPosition(NetRingBuffer *ring, int pos);
static int NetRingBuffer_CalculationFreeSize(NetRingBuffer *ring);

void NetRingBuffer_Init(NetRingBuffer *ring, u8 *pDataArea, int size) {
    ring->pDataArea = pDataArea;
    ring->size = (s16)size;
    ring->startPosition = 0;
    ring->endPosition = 0;
}

void NetRingBuffer_Write(NetRingBuffer *ring, const u8 *pDataArea, int size) {
    int i;
    int j;

    if (NetRingBuffer_CalculationFreeSize(ring) <= size) {
        NetSystem_SetError();
        return;
    }
    j = 0;
    for (i = ring->endPosition; i < ring->endPosition + size; i++, j++) {
        GFL_ASSERT(pDataArea);
        ring->pDataArea[NetRingBuffer_WrapPosition(ring, i)] = pDataArea[j];
    }
    ring->endPosition = NetRingBuffer_WrapPosition(ring, i);
}

int NetRingBuffer_Read(NetRingBuffer *ring, u8 *dest, int size, int max) {
    int read = NetRingBuffer_Peek(ring, dest, size, max);

    ring->startPosition = NetRingBuffer_WrapPosition(ring, ring->startPosition + read);
    return read;
}

u8 NetRingBuffer_ReadByte(NetRingBuffer *ring) {
    u8 byte;

    if (NetRingBuffer_Read(ring, &byte, 1, 1) == 1) {
        return byte;
    }
    GFL_ASSERT(0);
    return 0;
}

int NetRingBuffer_ReadU16(NetRingBuffer *ring) {
    u16 high = NetRingBuffer_ReadByte(ring) << 8;

    return (u16)(high | NetRingBuffer_ReadByte(ring));
}

static int NetRingBuffer_Peek(NetRingBuffer *ring, u8 *dest, int size, int max) {
    int i;
    int j = 0;

    for (i = ring->startPosition; i < ring->startPosition + size; i++) {
        if (ring->endPosition == NetRingBuffer_WrapPosition(ring, i) || j == max) {
            return j;
        }
        dest[j] = ring->pDataArea[NetRingBuffer_WrapPosition(ring, i)];
        j++;
    }
    return j;
}

// The bytes written but not read
int NetRingBuffer_GetUsedSize(NetRingBuffer *ring) {
    if (ring->startPosition > ring->endPosition) {
        return ring->size + ring->endPosition - ring->startPosition;
    }
    return ring->endPosition - ring->startPosition;
}

// The bytes that can be written
int NetRingBuffer_GetFreeSize(NetRingBuffer *ring) {
    return ring->size - NetRingBuffer_GetUsedSize(ring);
}

static int NetRingBuffer_WrapPosition(NetRingBuffer *ring, int pos) {
    return pos % ring->size;
}

static int NetRingBuffer_CalculationFreeSize(NetRingBuffer *ring) {
    int end;

    if (ring->startPosition > ring->endPosition) {
        end = ring->size + ring->endPosition;
    } else {
        end = ring->endPosition;
    }
    end -= ring->startPosition;
    return ring->size - end;
}

void NetRingBuffer_Commit(NetRingBuffer *ring) {
}
