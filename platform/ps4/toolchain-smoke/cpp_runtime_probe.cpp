// Compile-only probe for C++ facilities used by the upstream runtime.
// This does not claim that the full runtime or its Windows dependencies are ported.
#include <chrono>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// Keep an externally visible symbol so -Wunused-function does not reject
// this compile-only translation unit.
void ps4_cpp_runtime_probe() {
    std::mutex lock;
    std::vector<std::string> paths;
    std::filesystem::path root{"/data/ps4lgp"};
    std::thread worker([&] {
        std::lock_guard<std::mutex> guard(lock);
        paths.push_back((root / "saves").string());
    });
    worker.join();
    const auto elapsed = std::chrono::steady_clock::now().time_since_epoch();
    (void)elapsed;
}
