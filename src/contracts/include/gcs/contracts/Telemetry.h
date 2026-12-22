#pragma once
#include <gcs/contracts/Source.h>
#include <gcs/domain/FlightSession.h>

namespace gcs::flight
{
// The existing random-access Source remains the local replay interface.
// Streaming producers deliver one time-qualified observation per worker read.
struct Descriptor {
    Binding binding;
    SourceKind kind;
    bool position{};
    bool motion{};
    bool battery{};
};
struct Fault {
    Binding binding;
    Issue issue;
    MonotonicTime detected;
};
class TelemetrySource
{
public:
    virtual ~TelemetrySource() = default;
    [[nodiscard]] virtual Descriptor describe() const = 0;
    [[nodiscard]] virtual std::variant<Sample, Fault> next(std::stop_token stop) = 0;
};
} // namespace gcs::flight
