# ImagePluginSDK

Stable, header-only C ABI for ImageViewer image plugins.

This repository is the single source of truth for the plugin contract shared by
the public ImageViewer host and the (separate) GPU plugin implementation. It
contains no implementation and no secrets.

## Layout

```
include/imagegl/        Public GPU stage API (ImageGL namespace)
include/imageplugin/    Plugin entry point and service tables
  abi.h                 IV_PLUGIN_ABI_VERSION, IvPluginApi, IvGpuApi
CMakeLists.txt          INTERFACE target ImagePluginSdk
```

## ABI rules

- Only plain-old-data types cross the module boundary.
- Never pass STL containers, exceptions, or heap ownership across the boundary.
- Buffers are allocated by the caller; the plugin never retains them.
- Structures are versioned with `struct_size`; append fields only.
- Any breaking change bumps `IV_PLUGIN_ABI_VERSION` and gets a new git tag.

## Versioning

| ABI version | Git tag | Notes |
|-------------|---------|-------|
| 1 | `sdk-v1` | Initial GPU plugin ABI |

Both the host and every plugin must pin the same tag:

```bash
git submodule add https://gitee.com/OpenMedia/image-plugin-sdk.git third_party/image-plugin-sdk
cd third_party/image-plugin-sdk
git checkout sdk-v1
```

## Plugin entry point

A plugin exports exactly one symbol:

```cpp
extern "C" IV_PLUGIN_EXPORT const IvPluginApi* ivPluginGetApi(uint32_t host_abi_version);
```

The returned `IvPluginApi` provides plugin lifetime, license activation and the
`IvGpuApi` service table. See `include/imageplugin/abi.h` for the full contract.

## License

MIT — see `LICENSE`. This covers the SDK headers only, not any plugin
implementation.
