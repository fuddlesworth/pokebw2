#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/net/net_ring_buffer.h"
#include "gfl/net/net_system.h"

static int NetRingBuff_Peek(NetRingBuff *ring, u8 *dest, int size, int max);
static int NetRingBuff_WrapPosition(NetRingBuff *ring, int pos);
static int NetRingBuff_CalculationFreeSize(NetRingBuff *ring);

void NetRingBuff_Init(NetRingBuff *ring, u8 *pDataArea, int size) {
    ring->pDataArea = pDataArea;
    ring->size = (s16)size;
    ring->startPosition = 0;
    ring->endPosition = 0;
}

void NetRingBuff_Write(NetRingBuff *ring, const u8 *pDataArea, int size) {
    int i;
    int j;

    if (NetRingBuff_CalculationFreeSize(ring) <= size) {
        NetSystem_SetError();
        return;
    }
    j = 0;
    for (i = ring->endPosition; i < ring->endPosition + size; i++, j++) {
        GFL_ASSERT(pDataArea);
        ring->pDataArea[NetRingBuff_WrapPosition(ring, i)] = pDataArea[j];
    }
    ring->endPosition = NetRingBuff_WrapPosition(ring, i);
}

int NetRingBuff_Read(NetRingBuff *ring, u8 *dest, int size, int max) {
    int read = NetRingBuff_Peek(ring, dest, size, max);

    ring->startPosition = NetRingBuff_WrapPosition(ring, ring->startPosition + read);
    return read;
}

u8 NetRingBuff_ReadByte(NetRingBuff *ring) {
    u8 byte;

    if (NetRingBuff_Read(ring, &byte, 1, 1) == 1) {
        return byte;
    }
    GFL_ASSERT(0);
    return 0;
}

int NetRingBuff_ReadU16(NetRingBuff *ring) {
    u16 high = NetRingBuff_ReadByte(ring) << 8;

    return (u16)(high | NetRingBuff_ReadByte(ring));
}

static int NetRingBuff_Peek(NetRingBuff *ring, u8 *dest, int size, int max) {
    int i;
    int j = 0;

    for (i = ring->startPosition; i < ring->startPosition + size; i++) {
        if (ring->endPosition == NetRingBuff_WrapPosition(ring, i) || j == max) {
            return j;
        }
        dest[j] = ring->pDataArea[NetRingBuff_WrapPosition(ring, i)];
        j++;
    }
    return j;
}

// The bytes written but not read
int NetRingBuff_GetUsedSize(NetRingBuff *ring) {
    if (ring->startPosition > ring->endPosition) {
        return ring->size + ring->endPosition - ring->startPosition;
    }
    return ring->endPosition - ring->startPosition;
}

// The bytes that can be written
int NetRingBuff_GetFreeSize(NetRingBuff *ring) {
    return ring->size - NetRingBuff_GetUsedSize(ring);
}

static int NetRingBuff_WrapPosition(NetRingBuff *ring, int pos) {
    return pos % ring->size;
}

static int NetRingBuff_CalculationFreeSize(NetRingBuff *ring) {
    int end;

    if (ring->startPosition > ring->endPosition) {
        end = ring->size + ring->endPosition;
    } else {
        end = ring->endPosition;
    }
    end -= ring->startPosition;
    return ring->size - end;
}

void NetRingBuff_Commit(NetRingBuff *ring) {
}
