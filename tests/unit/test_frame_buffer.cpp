#include <gtest/gtest.h>
#include "vision/frame_buffer.h"

using namespace sentinel;

TEST(FrameBufferTest, EmptyOnConstruction) {
    FrameBuffer<4> buf;
    EXPECT_TRUE(buf.Empty());
    EXPECT_EQ(buf.Size(), 0);
}

TEST(FrameBufferTest, PushAndPop) {
    FrameBuffer<4> buf;

    FrameData frame;
    frame.frame_id = 42;
    frame.width = 640;
    frame.height = 480;
    frame.is_thermal = true;

    EXPECT_TRUE(buf.Push(std::move(frame)));
    EXPECT_EQ(buf.Size(), 1);

    auto result = buf.Pop();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->frame_id, 42);
    EXPECT_TRUE(result->is_thermal);
    EXPECT_TRUE(buf.Empty());
}

TEST(FrameBufferTest, FullBufferDropsFrame) {
    FrameBuffer<4> buf;  // capacity=4, usable=3 (SPSC ring buffer)

    for (int i = 0; i < 3; i++) {
        FrameData frame;
        frame.frame_id = i;
        EXPECT_TRUE(buf.Push(std::move(frame)));
    }

    EXPECT_TRUE(buf.Full());

    FrameData extra;
    extra.frame_id = 99;
    EXPECT_FALSE(buf.Push(std::move(extra)));
}

TEST(FrameBufferTest, FifoOrder) {
    FrameBuffer<8> buf;

    for (uint64_t i = 0; i < 5; i++) {
        FrameData frame;
        frame.frame_id = i;
        buf.Push(std::move(frame));
    }

    for (uint64_t i = 0; i < 5; i++) {
        auto result = buf.Pop();
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->frame_id, i);
    }

    EXPECT_TRUE(buf.Empty());
}
