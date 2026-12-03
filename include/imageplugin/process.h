#ifndef IMAGEPLUGIN_PROCESS_H
#define IMAGEPLUGIN_PROCESS_H

// ImagePluginSDK - out-of-process wire protocol (host <-> sandbox).
//
// The host launches one sandbox process per plugin instance. The sandbox is a
// small executable that loads the plugin shared library and bridges this byte
// protocol to the in-process plugin ABI (plugin.h). The default transport is
// the child's stdin (host -> sandbox) and stdout (sandbox -> host); stderr is
// reserved for human-readable logs and must never carry protocol bytes.
//
// Wire rules:
//   * Little-endian, 64-bit platform, natural alignment of the structs below.
//   * Every message is a fixed IvpFrameHeader followed by payload_size bytes.
//   * Payload structs are followed by their variable-length regions in the
//     order described by each struct. All offsets are relative to the start of
//     the payload.
//   * The host must validate every size/offset before reading; the sandbox
//     must never trust a header it has not bounds-checked.
//
// This header is pure C and contains no implementation.

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------------------
// Framing
// ---------------------------------------------------------------------------

typedef struct IvpFrameHeader
{
    uint32_t magic;            // IVP_FRAME_MAGIC
    uint16_t protocol_version; // IVP_PROTOCOL_VERSION
    uint16_t header_size;      // sizeof(IvpFrameHeader)
    uint16_t message_type;     // IvpMessageType
    uint16_t flags;            // IvpFrameFlags
    uint32_t request_id;       // echoed in the response; 0 for unsolicited msgs
    uint32_t payload_size;     // bytes following this header
} IvpFrameHeader;

IVP_STATIC_ASSERT(sizeof(IvpFrameHeader) == 20, "IvpFrameHeader must be 20 bytes");

enum
{
    IVP_MSG_HELLO = 1,      // host -> sandbox
    IVP_MSG_HELLO_ACK = 2,  // sandbox -> host
    IVP_MSG_INVOKE = 3,     // host -> sandbox
    IVP_MSG_RESULT = 4,     // sandbox -> host
    IVP_MSG_CANCEL = 5,     // host -> sandbox
    IVP_MSG_PING = 6,       // host -> sandbox
    IVP_MSG_PONG = 7,       // sandbox -> host
    IVP_MSG_SHUTDOWN = 8    // host -> sandbox
};

enum
{
    IVP_FRAME_FLAG_REPLY = 0x0001,
    IVP_FRAME_FLAG_ERROR = 0x0002
};

// ---------------------------------------------------------------------------
// HELLO / HELLO_ACK
// ---------------------------------------------------------------------------

typedef struct IvpHelloPayload
{
    uint32_t struct_size;
    uint32_t protocol_version;   // sender's IVP_PROTOCOL_VERSION
    uint32_t plugin_abi_version; // highest IVP_PLUGIN_ABI_VERSION the host accepts
    uint32_t max_payload_bytes;  // largest payload the host will send/accept
    uint32_t capabilities;       // IVP_CAP_* the host may use (0 = ask plugin)
    uint32_t flags;              // reserved, must be 0
    char host_name[32];          // informational, NUL-terminated
} IvpHelloPayload;

IVP_STATIC_ASSERT(sizeof(IvpHelloPayload) == 56, "IvpHelloPayload must be 56 bytes");

typedef struct IvpHelloAckPayload
{
    uint32_t struct_size;
    uint32_t protocol_version;
    uint32_t plugin_abi_version;
    uint32_t max_payload_bytes;
    uint32_t capabilities;
    uint32_t flags;
    char plugin_name[64];
    char plugin_version[32];
} IvpHelloAckPayload;

IVP_STATIC_ASSERT(sizeof(IvpHelloAckPayload) == 120, "IvpHelloAckPayload must be 120 bytes");

// ---------------------------------------------------------------------------
// INVOKE / RESULT
// ---------------------------------------------------------------------------

// An INVOKE payload is laid out as:
//
//   IvpInvokePayload
//   IvpBufferDesc[buffer_count]
//   config bytes (config_size, at config_offset)
//   buffer bytes (each desc.offset, desc.size)
//
// All offsets are relative to the first byte of the payload.
typedef struct IvpInvokePayload
{
    uint32_t struct_size;
    uint32_t opcode;        // IVP_OP_*
    uint32_t config_kind;   // IVP_CONFIG_*
    uint32_t config_size;
    uint64_t config_offset;
    uint32_t buffer_count;
    uint32_t reserved;      // must be 0
} IvpInvokePayload;

IVP_STATIC_ASSERT(sizeof(IvpInvokePayload) == 32, "IvpInvokePayload must be 32 bytes");

// A RESULT payload is laid out as:
//
//   IvpResultPayload
//   IvpBufferDesc[buffer_count]   (output descriptors as filled by the plugin)
//   output bytes                  (each desc.offset, desc.size)
//
// Only IVP_ROLE_OUTPUT buffers are echoed, in their original relative order.
// Each output descriptor carries the final size/stride and an offset to its
// bytes inside this payload. `error_text` is a NUL-terminated UTF-8 string and
// is only meaningful when status != IVP_STATUS_OK.
typedef struct IvpResultPayload
{
    uint32_t struct_size;
    uint32_t status;        // IvpStatus
    uint32_t buffer_count;
    uint32_t reserved;
    char error_text[IVP_MAX_ERROR_TEXT];
} IvpResultPayload;

IVP_STATIC_ASSERT(sizeof(IvpResultPayload) == 272, "IvpResultPayload must be 272 bytes");

// ---------------------------------------------------------------------------
// CANCEL
// ---------------------------------------------------------------------------

typedef struct IvpCancelPayload
{
    uint32_t struct_size;
    uint32_t request_id;
    uint32_t reason;        // reserved for a future IvpCancelReason enum
    uint32_t reserved;
} IvpCancelPayload;

IVP_STATIC_ASSERT(sizeof(IvpCancelPayload) == 16, "IvpCancelPayload must be 16 bytes");

#ifdef __cplusplus
} // extern "C"
#endif

#endif // IMAGEPLUGIN_PROCESS_H
