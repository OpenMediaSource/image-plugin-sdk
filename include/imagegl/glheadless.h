#ifndef GLHEADLESS_H
#define GLHEADLESS_H

namespace ImageGL
{

/**
 * @brief Initialize a headless OpenGL context and load function pointers.
 *
 * Creates a hidden window + OpenGL context suitable for offscreen rendering
 * (GPU format conversion via GlFormatConvert). The context is released
 * after init so it can be acquired by any thread via GlMakeHeadlessCurrent().
 * A context that was current on the calling thread before init is restored.
 *
 * @return 0 on success, non-zero on failure.
 */
int GlInitHeadless();

/**
 * @brief Tear down the headless OpenGL context and release resources.
 *
 * Shutdown is skipped if the calling thread still owns the context or if
 * another thread is using it.
 */
void GlShutdownHeadless();

/**
 * @brief Check whether a headless OpenGL context has been initialized.
 * @return true if GlInitHeadless() was called successfully.
 */
bool GlHasHeadlessContext();

/**
 * @brief Make the headless GL context current on the calling thread.
 *
 * Calls are serialized process-wide and may be nested. The context previously
 * current on the calling thread is restored by the final release.
 *
 * @return true on success.
 */
bool GlMakeHeadlessCurrent();

/**
 * @brief Release the headless GL context from the calling thread.
 */
void GlMakeHeadlessNotCurrent();

/**
 * @brief Check whether the calling thread currently owns the headless context.
 */
bool GlIsHeadlessCurrent();

/**
 * @brief Whether the initialized headless context is OpenGL 3.3 or newer.
 */
bool GlHeadlessSupportsGL33();

/**
 * @brief RAII helper that initializes and acquires the headless context.
 */
class GlHeadlessScope
{
public:
    GlHeadlessScope();
    ~GlHeadlessScope();

    GlHeadlessScope(const GlHeadlessScope&) = delete;
    GlHeadlessScope& operator=(const GlHeadlessScope&) = delete;

    bool IsValid() const { return valid_; }

private:
    bool valid_;
};

/**
 * @brief Register a callback invoked while the headless context is current.
 *
 * The callback runs immediately before the context is destroyed so GPU
 * resources owned by optional backends can be released safely. Only one
 * callback is supported; registering a different callback fails.
 *
 * @return true if the callback was registered (or cleared with nullptr).
 */
using GlContextShutdownHook = void (*)();
bool GlRegisterContextShutdownHook(GlContextShutdownHook hook);

} // namespace ImageGL

#endif // GLHEADLESS_H
