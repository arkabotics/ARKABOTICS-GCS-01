#include "Frame.h"
#include <QtTest/QTest>
#include <gcs/media/RecordingPorts.h>

#include <array>

using namespace gcs::video;

namespace
{
using Sample = std::unique_ptr<GstSample, decltype(&gst_sample_unref)>;
Sample rawSample(GstBuffer* buffer)
{
    auto* caps = gst_caps_from_string("video/x-raw,format=BGRx,width=4,height=2,framerate=30/1");
    Sample sample(gst_sample_new(buffer, caps, nullptr, nullptr), gst_sample_unref);
    gst_buffer_unref(buffer);
    gst_caps_unref(caps);
    return sample;
}
} // namespace

class FrameTest final : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        QVERIFY(gst_init_check(nullptr, nullptr, nullptr));
    }

    void recordingCreditsFollowOwnership()
    {
        const auto live = std::make_shared<std::atomic_size_t>(0);
        QImage image(32, 16, QImage::Format_RGB32);
        image.fill(Qt::black);
        auto first = std::make_unique<RecordingFrame>(image, live);
        QCOMPARE(first->occupancy, 1U);
        QVERIFY(first->pixels.constBits() != image.constBits());
        auto writer = std::move(first);
        {
            RecordingFrame next(image, live);
            QCOMPARE(next.occupancy, 2U);
            QCOMPARE(live->load(), 2U);
        }
        QCOMPARE(live->load(), 1U);
        writer.reset();
        QCOMPARE(live->load(), 0U);
    }

    void mappedLease()
    {
        alignas(4) std::array<unsigned char, 32> bytes{};
        int releases{};
        auto* buffer = gst_buffer_new_wrapped_full(
            GST_MEMORY_FLAG_READONLY, bytes.data(), bytes.size(), 0, bytes.size(), &releases,
            [](gpointer count) { ++*static_cast<int*>(count); });
        GST_BUFFER_PTS(buffer) = 0;
        auto sample = rawSample(buffer);
        FrameReader reader;
        QImage held;
        Observation frame{};
        const auto result =
            reader.submitSample(sample.get(), "raw", [&](Observation metadata, QImage image) {
                held = std::move(image);
                frame = std::move(metadata);
            });
        QCOMPARE(result, Error::None);
        QVERIFY(frame.pts.has_value());
        QCOMPARE(frame.pts->count(), 0);
        sample.reset();
        QVERIFY(held.constBits() == bytes.data());
        QCOMPARE(releases, 0);
        auto alias = held;
        held = {};
        QCOMPARE(releases, 0);
        alias = {};
        QCOMPARE(releases, 1);
    }

    void invalidBuffers()
    {
        FrameReader reader;
        const Submit reject = [](const Observation&, const QImage&) {
            QFAIL("An invalid frame reached the consumer");
        };
        const auto truncated = rawSample(gst_buffer_new_allocate(nullptr, 31, nullptr));
        QCOMPARE(reader.submitSample(truncated.get(), "raw", reject), Error::UnsupportedFormat);
        auto* corrupt = gst_buffer_new_allocate(nullptr, 32, nullptr);
        GST_BUFFER_FLAG_SET(corrupt, GST_BUFFER_FLAG_CORRUPTED);
        const auto bad = rawSample(corrupt);
        QCOMPARE(reader.submitSample(bad.get(), "raw", reject), Error::DecodeFailed);
        auto* split = gst_buffer_new_allocate(nullptr, 16, nullptr);
        gst_buffer_append_memory(split, gst_allocator_alloc(nullptr, 16, nullptr));
        const auto fragmented = rawSample(split);
        QCOMPARE(reader.submitSample(fragmented.get(), "raw", reject), Error::UnsupportedFormat);
    }
};
QTEST_GUILESS_MAIN(FrameTest)
#include "FrameTest.moc"
