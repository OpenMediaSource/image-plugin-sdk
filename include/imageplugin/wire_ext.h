#ifndef IMAGEPLUGIN_WIRE_EXT_H
#define IMAGEPLUGIN_WIRE_EXT_H

// Negotiated extensions on top of the wire protocol in imageplugin/process.h.
//
// Why a separate header instead of more fields in process.h: the frame layout
// is the pinned v1 contract and stays append-only. These bits do not add or move
// a byte; they refine *which* descriptor owns a byte region and what
// desc.offset means, so both sides must agree before using them. Every one of
// them is advertised through HELLO_ACK and only applied when the peer offered
// the matching bit, which is why an older sandbox or an older client silently
// keeps the previous transport instead of failing.
//
// The definitions live here, in the contract, because both ends depend on the
// contract - not on each other. The sandbox and the client runtime each include
// this header from the SDK, so there is exactly one definition of every bit and
// neither repository needs the other to compile.
//
// The wire layout itself is unchanged. A frame is still
//
//     IvpInvokePayload / IvpResultPayload
//     IvpBufferDesc[buffer_count]
//     config bytes
//     buffer bytes at desc.offset
//
// Only *which* descriptors own a byte region - and what desc.offset means - is
// refined.

#include <stdint.h>

// ---------------------------------------------------------------------------
// Stage 1: streaming (no staging copies)
// ---------------------------------------------------------------------------

// Output descriptor whose capacity bytes are NOT on the wire.
//
// desc.size is the capacity the sandbox must allocate locally for the plugin.
// The host does not ship a (usually zero-filled) capacity-sized block up the
// pipe, and the sandbox streams the produced pixels back in RESULT instead of
// staging them in a second copy.
#define IVP_BUFFER_FLAG_OMIT_DATA 0x40000000u

// HELLO_ACK.flags bit: the sandbox understands IVP_BUFFER_FLAG_OMIT_DATA.
#define IVP_ACK_FLAG_STREAM_OUTPUTS 0x00000001u

// ---------------------------------------------------------------------------
// Stage 2: shared arena (zero copy)
// ---------------------------------------------------------------------------

// HELLO_ACK.flags bit: the sandbox can map the shared arena and resolve
// IVP_BUFFER_FLAG_SHARED descriptors against it.
#define IVP_ACK_FLAG_SHARED_ARENA 0x00000002u

// Buffer descriptor bit: the pixels live in the shared arena at desc.offset, so
// no bytes accompany this buffer on the wire in either direction. For outputs
// this also implies the OMIT_DATA behaviour.
#define IVP_BUFFER_FLAG_SHARED 0x20000000u

// Host -> sandbox: map this section once, before the first INVOKE. Sent only
// when the sandbox advertised IVP_ACK_FLAG_SHARED_ARENA, so a build that
// predates the arena never sees it. 0x0100 keeps it clear of the SDK's message
// types. Answered with PONG (request_id 0) so the host knows the mapping is
// live before it sends arena offsets.
#define IVP_MSG_ATTACH 0x0100u

typedef struct IvpAttachPayload
{
    uint32_t struct_size;
    uint32_t flags;      // reserved, must be 0
    uint64_t handle;     // section handle value; identical in both processes
    uint64_t size;       // bytes to map
} IvpAttachPayload;

#endif // IMAGEPLUGIN_WIRE_EXT_H