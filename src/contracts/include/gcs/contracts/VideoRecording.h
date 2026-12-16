#pragma once

#include <gcs/domain/media/Capture.h>

namespace gcs::video
{
// Application-thread commands. Admission is asynchronous. Only Saved describes
// published media. Copy the snapshot before any command or event-loop turn.
class RecordingControl
{
public:
    virtual ~RecordingControl() = default;
    [[nodiscard]] virtual bool startRecording(Destination destination) = 0;
    virtual void stopRecording() = 0;
    [[nodiscard]] virtual const CaptureState& recordingState() const = 0;
    [[nodiscard]] virtual bool recordingBusy() const = 0;
};
} // namespace gcs::video
