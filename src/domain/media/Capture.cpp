#include <gcs/domain/media/Capture.h>

namespace gcs::video
{
const char* name(Pressure cause)
{
    switch (cause) {
    case Pressure::None:
        return "none";
    case Pressure::Slots:
        return "raw-slot-limit";
    case Pressure::Allocation:
        return "allocation";
    case Pressure::QueueAge:
        return "queue-age";
    case Pressure::Push:
        return "writer-push";
    case Pressure::Credit:
        return "storage-credit";
    }
    return "unknown";
}

const char* name(CapturePhase phase)
{
    switch (phase) {
    case CapturePhase::Idle:
        return "idle";
    case CapturePhase::Checking:
        return "checking";
    case CapturePhase::Armed:
        return "armed";
    case CapturePhase::Active:
        return "active";
    case CapturePhase::Draining:
        return "draining";
    case CapturePhase::Verifying:
        return "verifying";
    case CapturePhase::Saved:
        return "saved";
    case CapturePhase::Cancelled:
        return "cancelled";
    case CapturePhase::Failed:
        return "failed";
    case CapturePhase::Incomplete:
        return "incomplete";
    }
    return "unknown";
}

const char* name(CaptureError code)
{
    switch (code) {
    case CaptureError::None:
        return "none";
    case CaptureError::NoSource:
        return "no-running-source";
    case CaptureError::Unsupported:
        return "unsupported-format";
    case CaptureError::Unavailable:
        return "writer-unavailable";
    case CaptureError::Access:
        return "storage-access";
    case CaptureError::Space:
        return "insufficient-space";
    case CaptureError::Busy:
        return "storage-busy";
    case CaptureError::SourceLost:
        return "source-interrupted";
    case CaptureError::Timing:
        return "invalid-timing";
    case CaptureError::Overload:
        return "writer-overloaded";
    case CaptureError::Write:
        return "write-failed";
    case CaptureError::Finalization:
        return "finalization-failed";
    case CaptureError::Validation:
        return "validation-failed";
    case CaptureError::Publication:
        return "publication-failed";
    case CaptureError::Cancelled:
        return "cancelled";
    }
    return "unknown";
}
} // namespace gcs::video
