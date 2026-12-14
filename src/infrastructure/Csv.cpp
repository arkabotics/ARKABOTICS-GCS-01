#include <gcs/infrastructure/Csv.h>

#include <algorithm>
#include <array>
#include <charconv>

namespace gcs
{
namespace
{
constexpr std::string_view header = "t_ms,lat_deg,lon_deg,alt_m,speed_mps,heading_deg,battery_pct";
constexpr std::size_t maximumLineBytes = 1024;

template <class T> bool parse(std::string_view text, T& value)
{
    const auto* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

Result<FlightState> parseRow(std::string_view row, std::size_t line, Milliseconds previous)
{
    std::array<std::string_view, 7> fields;
    for (std::size_t n = 0; n < fields.size(); ++n) {
        const auto comma = row.find(',');
        if ((comma == std::string_view::npos) != (n == fields.size() - 1)) {
            return Failure{Error::InvalidRow, line};
        }
        fields[n] = row.substr(0, comma);
        if (comma != std::string_view::npos) {
            row.remove_prefix(comma + 1);
        }
    }

    std::int64_t ms{};
    if (!parse(fields.front(), ms) || (line == 2 && ms != 0) || Milliseconds{ms} <= previous ||
        Milliseconds{ms} > maximumDuration) {
        return Failure{Error::InvalidTime, line};
    }

    RawFields raw;
    const std::array values{&raw.latitudeDeg, &raw.longitudeDeg, &raw.altitudeMslM,
                            &raw.speedMps,    &raw.headingDeg,   &raw.batteryPct};
    for (std::size_t n = 0; n < values.size(); ++n) {
        const auto text = fields[n + 1];
        if (!text.empty() && !parse(text, values[n]->emplace())) {
            return Failure{Error::InvalidNumber, line};
        }
    }
    auto sample = validate(line - 2, Milliseconds{ms}, raw);
    if (hasInvalidField(sample)) {
        return Failure{Error::InvalidValue, line};
    }
    return sample;
}
} // namespace

Result<RecordingRows> parseRecordingCsv(std::string_view bytes, const std::stop_token& stop)
{
    if (bytes.empty()) {
        return Failure{Error::EmptyRecording};
    }
    if (bytes.size() > maximumRecordingBytes) {
        return Failure{Error::Capacity};
    }
    // Count before allocation to avoid geometric growth past the decoded memory limit.
    const auto lines = static_cast<std::size_t>(std::count(bytes.begin(), bytes.end(), '\n')) +
                       (bytes.ends_with('\n') ? 0U : 1U);
    if (lines > maximumRows + 1) {
        return Failure{Error::Capacity, maximumRows + 2};
    }

    RecordingRows candidate;
    candidate.reserve(lines - 1);
    std::size_t line = 0;
    while (!bytes.empty()) {
        if (stop.stop_requested()) {
            return Failure{Error::Cancelled};
        }
        ++line;
        const auto newline = bytes.find('\n');
        auto row = bytes.substr(0, newline);
        if (newline != std::string_view::npos && row.ends_with('\r')) {
            row.remove_suffix(1);
        }
        bytes.remove_prefix(newline == std::string_view::npos ? bytes.size() : newline + 1);
        if (row.size() > maximumLineBytes) {
            return Failure{Error::Capacity, line};
        }
        if (line == 1) {
            if (row != header) {
                return Failure{Error::InvalidHeader, line};
            }
            continue;
        }
        auto parsed =
            parseRow(row, line, candidate.empty() ? Milliseconds{-1} : candidate.back().time);
        if (const auto* failure = std::get_if<Failure>(&parsed)) {
            return *failure;
        }
        candidate.push_back(std::get<FlightState>(parsed));
    }

    if (candidate.empty()) {
        return Failure{Error::EmptyRecording};
    }
    return candidate;
}

} // namespace gcs
