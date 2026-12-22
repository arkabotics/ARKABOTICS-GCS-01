#include <gcs/domain/media/Video.h>

namespace gcs::video
{
bool Failure::retryable() const
{
    return code == Error::SourceUnavailable || code == Error::Timeout ||
           code == Error::Interrupted || code == Error::DecodeFailed;
}

bool valid(const Source& source)
{
    if (const auto* test = std::get_if<TestPattern>(&source)) {
        return test->frameLimit >= 0;
    }
    if (const auto* camera = std::get_if<Camera>(&source)) {
        return camera->index <= 255;
    }
    const auto& clip = std::get<Clip>(source);
    if (clip.offset.count() < 0 || clip.offset > std::chrono::hours(24 * 365))
        return false;
    const auto& path = clip.localPath;
    // A normalized drive prefix is the only permitted colon. Providers enforce
    // platform-specific local volume and open-handle restrictions.
    const bool drive = path.size() > 3 && path[3] != '/' && path[1] == ':' && path[2] == '/' &&
                       ((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z'));
    return !path.empty() && path.size() <= 4096 && path.find('\0') == std::string::npos &&
           path.find(':', drive ? 2 : 0) == std::string::npos &&
           path.find('\\') == std::string::npos && !path.starts_with("//");
}

const char* name(Phase phase)
{
    switch (phase) {
    case Phase::Idle:
        return "idle";
    case Phase::Opening:
        return "opening";
    case Phase::Running:
        return "running";
    case Phase::Stalled:
        return "stalled";
    case Phase::Stopping:
        return "stopping";
    case Phase::Ended:
        return "ended";
    case Phase::Unavailable:
        return "unavailable";
    case Phase::Interrupted:
        return "interrupted";
    case Phase::Failed:
        return "failed";
    }
    return "unknown";
}

const char* name(Stage stage)
{
    switch (stage) {
    case Stage::Admission:
        return "admission";
    case Stage::Input:
        return "input";
    case Stage::Decode:
        return "decode";
    case Stage::Display:
        return "display";
    case Stage::Shutdown:
        return "shutdown";
    }
    return "unknown";
}

const char* name(Error code)
{
    switch (code) {
    case Error::None:
        return "none";
    case Error::InvalidRequest:
        return "invalid-request";
    case Error::SourceUnavailable:
        return "source-unavailable";
    case Error::UnsupportedFormat:
        return "unsupported-format";
    case Error::BackendUnavailable:
        return "backend-unavailable";
    case Error::MissingPlugin:
        return "missing-plugin";
    case Error::DecodeFailed:
        return "decode-failed";
    case Error::Interrupted:
        return "source-interrupted";
    case Error::Timeout:
        return "timeout";
    case Error::OutputUnavailable:
        return "output-unavailable";
    case Error::CleanupFailed:
        return "cleanup-failed";
    }
    return "unknown";
}
} // namespace gcs::video
