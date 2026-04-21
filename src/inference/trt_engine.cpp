#include "inference/trt_engine.h"
#include <fstream>
#include <spdlog/spdlog.h>

// TensorRT headers (available on Jetson with JetPack)
// #include <NvInfer.h>
// #include <cuda_runtime_api.h>

namespace sentinel {

struct TrtEngine::Impl {
    // nvinfer1::IRuntime* runtime = nullptr;
    // nvinfer1::ICudaEngine* engine = nullptr;
    // nvinfer1::IExecutionContext* context = nullptr;
    // cudaStream_t stream = nullptr;
    std::vector<char> engine_data;
    bool mock_mode = true;
};

TrtEngine::TrtEngine() : impl_(std::make_unique<Impl>()) {}
TrtEngine::~TrtEngine() = default;

bool TrtEngine::LoadEngine(const std::string& engine_path) {
    spdlog::info("Loading TensorRT engine from {}", engine_path);

    std::ifstream file(engine_path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        spdlog::warn("Engine file not found: {} (running in mock mode)", engine_path);
        impl_->mock_mode = true;
        loaded_ = true;
        return true;
    }

    auto size = file.tellg();
    file.seekg(0, std::ios::beg);
    impl_->engine_data.resize(size);
    file.read(impl_->engine_data.data(), size);

    spdlog::info("Loaded engine: {} bytes", size);

    // In production:
    // impl_->runtime = nvinfer1::createInferRuntime(logger);
    // impl_->engine = impl_->runtime->deserializeCudaEngine(data, size);
    // impl_->context = impl_->engine->createExecutionContext();
    // cudaStreamCreate(&impl_->stream);

    loaded_ = true;
    return true;
}

bool TrtEngine::Infer(const void* input, void* output, int batch_size) {
    if (!loaded_) {
        spdlog::error("Engine not loaded");
        return false;
    }

    if (impl_->mock_mode) {
        // In mock mode, zero-fill output
        // Output shape: [batch_size, num_detections, 6] (x,y,w,h,conf,class)
        size_t output_size = batch_size * 8400 * (5 + num_classes_) * sizeof(float);
        std::memset(output, 0, output_size);
        return true;
    }

    // In production:
    // void* bindings[2] = {const_cast<void*>(input), output};
    // return impl_->context->enqueueV2(bindings, impl_->stream, nullptr);
    return true;
}

}  // namespace sentinel
