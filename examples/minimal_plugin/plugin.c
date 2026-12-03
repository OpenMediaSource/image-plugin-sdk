// Minimal plugin ABI example. It exports the single entry point and answers
// every operation with IVP_STATUS_UNSUPPORTED. Use it as the starting point
// for a real plugin.

#include "imageplugin/plugin.h"

static void copy_error(char* dst, uint32_t cap, const char* src)
{
    uint32_t i = 0;
    if (cap == 0)
        return;
    while (src[i] != '\0' && i + 1 < cap) {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = '\0';
}

static const IvpPluginInfo kInfo = {
    sizeof(IvpPluginInfo),
    IVP_PLUGIN_ABI_VERSION,
    IVP_CAP_VENDOR,
    0,
    "example.minimal",
    "1.0.0"
};

static const IvpPluginInfo* plugin_info(void)
{
    return &kInfo;
}

static IvpStatus plugin_create(void** out_instance)
{
    if (out_instance == 0)
        return IVP_STATUS_INVALID_ARGUMENT;
    *out_instance = (void*)1; // non-NULL opaque handle
    return IVP_STATUS_OK;
}

static void plugin_destroy(void* instance)
{
    (void)instance;
}

static IvpStatus plugin_invoke(void* instance, const IvpInvokeRequest* request,
                               IvpInvokeResponse* response)
{
    (void)instance;
    (void)request;
    if (response != 0) {
        response->status = IVP_STATUS_UNSUPPORTED;
        response->buffer_count = 0;
        copy_error(response->error_text, IVP_MAX_ERROR_TEXT,
                   "example plugin implements no operations");
    }
    return IVP_STATUS_UNSUPPORTED;
}

static void plugin_cancel(void* instance, uint32_t request_id)
{
    (void)instance;
    (void)request_id;
}

static const char* plugin_last_error(void* instance)
{
    (void)instance;
    return "";
}

static const IvpPluginApi kApi = {
    sizeof(IvpPluginApi),
    IVP_PLUGIN_ABI_VERSION,
    plugin_info,
    plugin_create,
    plugin_destroy,
    plugin_invoke,
    plugin_cancel,
    plugin_last_error
};

IVP_PLUGIN_EXPORT const IvpPluginApi* ivPluginGetApiV2(uint32_t host_abi_version)
{
    if (host_abi_version < IVP_PLUGIN_ABI_VERSION)
        return 0;
    return &kApi;
}
