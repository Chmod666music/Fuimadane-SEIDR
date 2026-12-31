#pragma once
namespace GranularLab {
class FxNativeWindow {
public:
    FxNativeWindow() = default;
    ~FxNativeWindow();
    FxNativeWindow(const FxNativeWindow&) = delete;
    FxNativeWindow& operator=(const FxNativeWindow&) = delete;
    // Returns true only when the X server was asked to repair a mapped window.
    bool poll(void* handle, int fallbackW, int fallbackH);
private:
    void* connection = nullptr;
    unsigned long observed = 0;
    int lastW = 0, lastH = 0, tiny = 0, retries = 0, stable = 0;
};
}
