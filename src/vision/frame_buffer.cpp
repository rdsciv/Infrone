// frame_buffer.cpp - Template instantiations for FrameBuffer
#include "vision/frame_buffer.h"

namespace sentinel {

// Explicit instantiation for the default capacity used in production
template class FrameBuffer<8>;

}  // namespace sentinel
