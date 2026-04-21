#pragma once

#include <memory>
#include <string>
#include <vector>

namespace sentinel {

class TrtEngine {
public:
    TrtEngine();
    ~TrtEngine();

    TrtEngine(const TrtEngine&) = delete;
    TrtEngine& operator=(const TrtEngine&) = delete;

    bool LoadEngine(const std::string& engine_path);

    // Run inference on preprocessed input buffer (device memory)
    // Returns true if inference completed successfully
    bool Infer(const void* input, void* output, int batch_size = 1);

    int InputWidth() const { return input_width_; }
    int InputHeight() const { return input_height_; }
    int NumClasses() const { return num_classes_; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    int input_width_ = 640;
    int input_height_ = 640;
    int num_classes_ = 6;  // thermal anomaly classes
    bool loaded_ = false;
};

}  // namespace sentinel
