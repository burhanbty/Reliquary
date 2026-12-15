#include "video_set_cli.h"
#include "password_input.h"

#include "media_storage.h"
#include "safe_output.h"
#include "video_set.h"
#include "video_set_workflow.h"
#include "directory_publish.h"
#include "crypto.h"
#include "integrity.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <string_view>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace video_set_cli {
namespace {

using namespace video_set;

constexpr int kExitUsage = 2;
constexpr int kExitIncomplete = 3;
constexpr int kExitCorrupt = 4;
constexpr int kExitHash = 5;
constexpr int kExitUnsupportedCodec =
    video_set_workflow::kUnsupportedVideoCodecExitCode;

// A downloaded video this build cannot decode because of its codec (AV1).
// Kept apart from corrupt videos: the data may be intact, only the download
// format is wrong, and "download it again" would fetch the same codec.
struct UnsupportedVideo {
    std::filesystem::path path;
    std::string detail;
};

class UnsupportedCodecVideos : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

[[noreturn]] void throw_unsupported_codec(
    const std::vector<UnsupportedVideo> &videos) {
    const auto name = videos.front().path.filename().u8string();
    throw UnsupportedCodecVideos(
        std::to_string(videos.size()) +
        (videos.size() == 1 ? " downloaded video uses"
                            : " downloaded videos use") +
        " a video codec Reliquary cannot decode. \"" +
        std::string(name.begin(), name.end()) + "\": " +
        videos.front().detail);
}

struct Options {
    std::string input;
    std::string output;
    std::string manifest;
    std::string videos_dir;
    std::string output_name;
    std::string profile = "resilient";
    std::string password;
    bool password_stdin = false;
    std::string container = "mkv";
    uint64_t target_seconds = kDefaultTargetDurationSeconds;
    uint64_t max_video_mib = kDefaultMaximumVideoSizeBytes / (1024 * 1024);
    double reserve_percent = kDefaultReservePercent;
    uint32_t upload_batch_size = 10;
    bool resume = false;
    bool restart_recovery = false;
    bool overwrite = false;
    bool plan_only = false;
    bool jsonl_progress = false;
    uint64_t operation_id = 0;
};

std::string json_escape(const std::string_view value) {
    std::ostringstream out;
    for (const unsigned char character : value) {
        switch (character) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (character < 0x20) {
                    out << "\\u" << std::hex << std::setw(4)
                        << std::setfill('0') << static_cast<int>(character)
                        << std::dec;
                } else {
                    out << static_cast<char>(character);
                }
        }
    }
    return out.str();
}

struct ProgressUpdate {
    std::string type = "progress";
    std::string phase;
    std::string message;
    std::string secondary_message;
    std::string current_item;
    std::optional<uint64_t> current;
    std::optional<uint64_t> total;
    std::optional<uint64_t> completed;
    std::optional<uint64_t> progress_current;
    std::optional<uint64_t> progress_total;
    bool determinate = false;
    std::optional<uint64_t> candidates;
    std::optional<uint64_t> checked;
    std::optional<uint64_t> verified;
    std::optional<uint64_t> expected_parts;
    std::optional<uint64_t> returned_parts;
    std::optional<uint64_t> missing;
    std::optional<uint64_t> corrupt;
    std::optional<uint64_t> duplicates;
    std::optional<uint64_t> conflicts;
    std::string status;
    std::string sha256;
    std::string output_path;
    std::string file_name;
    std::optional<uint64_t> file_size;
    std::string profile_name;
    std::optional<uint64_t> part_count;
    std::string suggested_action;
    bool can_retry = false;
    std::optional<int> exit_code;
    std::vector<uint32_t> missing_part_numbers;
    std::vector<std::string> unreadable_videos;
};

class ProgressReporter {
public:
    ProgressReporter(const Options &options, std::string operation)
        : enabled_(options.jsonl_progress), id_(options.operation_id),
          operation_(std::move(operation)) {}

    void emit(const ProgressUpdate &update) const {
        if (!enabled_) return;
        std::ostringstream out;
        out << "{\"type\":\"" << json_escape(update.type)
            << "\",\"operation_id\":" << id_
            << ",\"operation\":\"" << json_escape(operation_) << '"';
        const auto string_field = [&](const char *name,
                                      const std::string &value) {
            if (!value.empty()) out << ",\"" << name << "\":\""
                                    << json_escape(value) << '"';
        };
        const auto number_field = [&](const char *name,
                                      const std::optional<uint64_t> value) {
            if (value) out << ",\"" << name << "\":" << *value;
        };
        string_field("phase", update.phase);
        string_field("message", update.message);
        string_field("secondary_message", update.secondary_message);
        string_field("current_item", update.current_item);
        number_field("current", update.current);
        number_field("total", update.total);
        number_field("completed", update.completed);
        number_field("progress_current", update.progress_current);
        number_field("progress_total", update.progress_total);
        if (update.progress_current || update.progress_total)
            out << ",\"determinate\":"
                << (update.determinate ? "true" : "false");
        number_field("candidates", update.candidates);
        number_field("checked", update.checked);
        number_field("verified", update.verified);
        number_field("expected_parts", update.expected_parts);
        number_field("returned_parts", update.returned_parts);
        number_field("missing", update.missing);
        number_field("corrupt", update.corrupt);
        number_field("duplicates", update.duplicates);
        number_field("conflicts", update.conflicts);
        string_field("status", update.status);
        string_field("sha256", update.sha256);
        string_field("output_path", update.output_path);
        string_field("file_name", update.file_name);
        number_field("file_size", update.file_size);
        string_field("profile_name", update.profile_name);
        number_field("part_count", update.part_count);
        string_field("suggested_action", update.suggested_action);
        if (update.can_retry) out << ",\"can_retry\":true";
        if (update.exit_code)
            out << ",\"exit_code\":" << *update.exit_code;
        if (!update.missing_part_numbers.empty()) {
            out << ",\"missing_part_numbers\":[";
            for (size_t i = 0; i < update.missing_part_numbers.size(); ++i) {
                if (i != 0) out << ',';
                out << update.missing_part_numbers[i];
            }
            out << ']';
        }
        if (!update.unreadable_videos.empty()) {
            out << ",\"unreadable_videos\":[";
            for (size_t i = 0; i < update.unreadable_videos.size(); ++i) {
                if (i != 0) out << ',';
                out << '"' << json_escape(update.unreadable_videos[i]) << '"';
            }
            out << ']';
        }
        out << '}';
        std::cerr << out.str() << '\n' << std::flush;
    }

private:
    bool enabled_ = false;
    uint64_t id_ = 0;
    std::string operation_;
};

struct Candidate {
    std::filesystem::path video;
    PartEnvelopeV1 envelope;
    // Verified logical payload kept from the scan, or empty when the scan
    // discarded it. Recovery reuses it instead of decoding the video again.
    std::filesystem::path payload;
};

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](const unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool is_video_path(const std::filesystem::path &path) {
    const auto ext = lower(path.extension().string());
    return ext == ".mkv" || ext == ".mp4" || ext == ".webm" ||
           ext == ".avi" || ext == ".mov";
}

void print_help(const char *program) {
    std::cout
        << "Video Set commands (file encode/decode only; streaming is unsupported):\n"
        << "  " << program << " set-plan <input-file> <output-root> [options]\n"
        << "  " << program << " set-encode <input-file> <output-root> [options]\n"
        << "  " << program << " set-status --manifest <set_manifest.json>\n"
        << "  " << program << " set-inspect <video-or-folder> [--password-stdin | --password <pwd>]\n"
        << "  " << program << " set-recover <manifest-or-video-folder> <output-folder> [options]\n"
        << "\nEncode options:\n"
        << "  --reliability-profile <resilient|high-capacity|balanced|durable>\n"
        << "  --target-duration-seconds <seconds>   (project default: 600)\n"
        << "  --max-video-size-mib <MiB>           (project default: 1500; 0 disables)\n"
        << "  --reserve-percent <0..99>            (project default: 10)\n"
        << "  --output-container <mkv>             (current supported container)\n"
        << "  --resume  --overwrite  --plan-only  --upload-batch-size <count>\n"
        << "  --password-stdin                     (read the password from standard input;\n"
        << "                                        prompts without echo in a console)\n"
        << "  --password <pwd>                     (visible to other processes; prefer\n"
        << "                                        --password-stdin. Never written to metadata)\n"
        << "\nRecovery options:\n"
        << "  --manifest <json> --videos-dir <folder> --output-dir <folder>\n"
        << "  --output-name <safe-name> --resume --restart-recovery --overwrite\n"
        << "\nExit codes: 3 incomplete, 4 corrupt or conflicting parts, 5 full-file SHA-256\n"
        << "mismatch, " << kExitUnsupportedCodec
        << " downloaded videos use a codec this build cannot decode (AV1;\n"
        << "download the H.264/avc1 versions instead).\n"
        << "\n" << kRealYoutubeValidation.cli_statement << "\n"
        << "Always verify successful recovery using the final full-file SHA-256 result.\n"
        << "\nResilient remains the default. High Capacity is explicit opt-in. The size defaults\n"
        << "are conservative Reliquary project settings, not a YouTube guarantee. Upload and\n"
        << "download remain manual; filenames and playlist order are not identities.\n";
}

uint64_t parse_u64(const std::string &text, const char *name) {
    std::size_t used = 0;
    const uint64_t value = std::stoull(text, &used);
    if (used != text.size()) throw std::invalid_argument(std::string("invalid ") + name);
    return value;
}

double parse_double(const std::string &text, const char *name) {
    std::size_t used = 0;
    const double value = std::stod(text, &used);
    if (used != text.size() || !std::isfinite(value))
        throw std::invalid_argument(std::string("invalid ") + name);
    return value;
}

Options parse_options(const int argc, char *argv[], const std::string &command) {
    Options options;
    std::vector<std::string> positional;
    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto require = [&](const char *name) -> std::string {
            if (i + 1 >= argc) throw std::invalid_argument(std::string("missing value for ") + name);
            return argv[++i];
        };
        if (arg == "--reliability-profile" || arg == "--profile") options.profile = require(arg.c_str());
        else if (arg == "--target-duration-seconds" || arg == "--target-seconds")
            options.target_seconds = parse_u64(require(arg.c_str()), "target duration");
        else if (arg == "--max-video-size-mib")
            options.max_video_mib = parse_u64(require(arg.c_str()), "maximum video size");
        else if (arg == "--reserve-percent")
            options.reserve_percent = parse_double(require(arg.c_str()), "reserve percentage");
        else if (arg == "--upload-batch-size")
            options.upload_batch_size = static_cast<uint32_t>(parse_u64(require(arg.c_str()), "upload batch size"));
        else if (arg == "--manifest") options.manifest = require("--manifest");
        else if (arg == "--videos-dir") options.videos_dir = require("--videos-dir");
        else if (arg == "--output-dir") options.output = require("--output-dir");
        else if (arg == "--output-name") options.output_name = require("--output-name");
        else if (arg == "--password") options.password = require("--password");
        else if (arg == "--password-stdin") options.password_stdin = true;
        else if (arg == "--output-container" || arg == "--container")
            options.container = lower(require(arg.c_str()));
        else if (arg == "--resume") options.resume = true;
        else if (arg == "--restart-recovery") options.restart_recovery = true;
        else if (arg == "--overwrite") options.overwrite = true;
        else if (arg == "--plan-only") options.plan_only = true;
        else if (arg == "--report-format") (void) require("--report-format");
        else if (arg == "--progress-format") {
            if (require("--progress-format") != "jsonl")
                throw std::invalid_argument(
                    "--progress-format currently accepts only jsonl");
            options.jsonl_progress = true;
        }
        else if (arg == "--operation-id")
            options.operation_id = parse_u64(
                require("--operation-id"), "operation id");
        else if (arg == "--help" || arg == "-h") { print_help(argv[0]); throw std::runtime_error("__help__"); }
        else if (!arg.empty() && arg[0] == '-') throw std::invalid_argument("unknown Video Set option: " + arg);
        else positional.push_back(arg);
    }
    if (command == "set-status") {
        if (options.manifest.empty() && !positional.empty()) options.manifest = positional.front();
        if (options.manifest.empty()) throw std::invalid_argument("set-status requires --manifest");
    } else if (command == "set-inspect") {
        if (positional.empty()) throw std::invalid_argument("set-inspect requires a video or folder");
        options.input = positional[0];
    } else {
        if (!options.manifest.empty() && command == "set-recover") options.input = options.manifest;
        else if (!positional.empty()) options.input = positional[0];
        if (options.output.empty() && positional.size() > 1) options.output = positional[1];
        if (options.input.empty() || options.output.empty())
            throw std::invalid_argument(command + " requires input and output paths");
    }
    if (options.container != "mkv")
        throw std::invalid_argument("Video Set currently supports only the mkv output container");
    if (options.jsonl_progress && options.operation_id == 0)
        throw std::invalid_argument(
            "--progress-format jsonl requires a non-zero --operation-id");
    if (options.password_stdin) {
        if (!options.password.empty())
            throw std::invalid_argument("use either --password or --password-stdin, not both");
        options.password = password_input::read_password_from_stdin("Password: ");
    }
    return options;
}

PlanOptions plan_options(const Options &options) {
    PlanOptions result;
    result.profile = parse_reliability_profile(options.profile);
    result.target_duration_seconds = options.target_seconds;
    if (options.max_video_mib > std::numeric_limits<uint64_t>::max() / (1024ull * 1024ull))
        throw std::overflow_error("maximum video size overflow");
    result.maximum_actual_video_size_bytes = options.max_video_mib * 1024ull * 1024ull;
    result.reserve_percent = options.reserve_percent;
    return result;
}

void print_plan(const SetPlan &plan) {
    uint64_t total_estimated = 0;
    double total_duration = 0;
    std::cout << "Video Set plan\n"
              << "  Set ID: " << id_hex(plan.set_id) << "\n"
              << "  Source: " << plan.original_filename << " (" << plan.original_file_size << " bytes)\n"
              << "  Source SHA-256: " << plan.original_file_sha256.hexValue() << "\n"
              << "  Profile/config: " << plan.profile_name << " / " << plan.config_id << "\n"
              << "  Geometry: " << plan.block_size << "x" << plan.block_size << ", "
              << plan.bits_per_symbol << "-bit, signal " << plan.signal_strength
              << ", repair " << plan.repair_percent << "%\n"
              << "  Target duration: " << plan.target_duration_seconds << " s\n"
              << "  Maximum actual size: " << (plan.maximum_actual_video_size_bytes == 0 ?
                    std::string("disabled") : std::to_string(plan.maximum_actual_video_size_bytes) + " bytes") << "\n"
              << "  Reserve: " << plan.reserve_percent << "%\n"
              << "  Selected chunk payload: " << plan.selected_chunk_payload_bytes << " bytes\n"
              << "  Parts: " << plan.parts.size() << "\n";
    for (const auto &p : plan.parts) {
        total_estimated += p.estimated_output_bytes;
        total_duration += p.estimated_duration_seconds;
        std::cout << "    P" << std::setw(4) << std::setfill('0') << p.part_index + 1
                  << ": offset=" << p.chunk_offset << " bytes=" << p.chunk_size
                  << " frames=" << p.estimated_frames << " duration="
                  << std::fixed << std::setprecision(2) << p.estimated_duration_seconds
                  << "s estimated-video=" << p.estimated_output_bytes << " bytes\n";
    }
    std::cout << "  Estimated total video bytes: " << total_estimated
              << "\n  Estimated total video duration: " << total_duration
              << " s\n  Temporary disk: one logical part plus one video\n"
              << "  Recovery disk required: at least " << plan.original_file_size
              << " bytes plus filesystem overhead\n";
}

// Password check stored in the manifest (see SetPlan::password_check).
std::string password_check_for(const std::string &password,
                               const std::string &salt_hex) {
    const Id128 salt = id_from_hex(salt_hex);
    auto key = derive_key(
        std::span(reinterpret_cast<const std::byte *>(password.data()), password.size()),
        std::span<const std::byte, 16>(salt.data(), salt.size()));
    std::vector<std::byte> material;
    constexpr std::string_view tag = "reliquary.video_set.resume_password_check.v1";
    for (const char ch : tag) material.push_back(static_cast<std::byte>(ch));
    material.insert(material.end(), key.begin(), key.end());
    secure_zero(key);
    const std::string check = lower(sha256(material).hexValue());
    secure_zero(material);
    return check;
}

void record_encryption_policy(SetPlan &plan, const std::string &password) {
    if (password.empty()) {
        plan.encryption_mode = "none";
        plan.password_check_salt.clear();
        plan.password_check.clear();
        return;
    }
    plan.encryption_mode = "password";
    plan.password_check_salt = lower(id_hex(generate_set_id()));
    plan.password_check = password_check_for(password, plan.password_check_salt);
}

ms_encoding_mode_t mode_for(const ReliabilityProfile profile) {
    return profile == ReliabilityProfile::HighCapacity ?
        MS_ENCODING_MODE_HIGH_CAPACITY : MS_ENCODING_MODE_RESILIENT;
}

ms_status_t decode_video_status(const std::filesystem::path &video,
                                const std::filesystem::path &payload,
                                const std::string &password,
                                ms_result_t *result = nullptr) {
    const std::string video_text = video.string();
    const std::string payload_text = payload.string();
    ms_decode_options_t options{};
    options.input_path = video_text.c_str();
    options.output_path = payload_text.c_str();
    options.password = password.c_str();
    options.password_len = password.size();
    return ms_decode(&options, result);
}

bool decode_video(const std::filesystem::path &video,
                  const std::filesystem::path &payload,
                  const std::string &password, ms_result_t *result = nullptr) {
    return decode_video_status(video, payload, password, result) == MS_OK;
}

bool envelope_matches(const PartEnvelopeV1 &actual, const SetPlan &plan,
                      const PartPlan &part) {
    return actual.set_id == plan.set_id && actual.part_index == part.part_index &&
        actual.part_count == plan.parts.size() && actual.part_id == part.part_id &&
        actual.original_file_size == plan.original_file_size &&
        actual.chunk_offset == part.chunk_offset && actual.chunk_size == part.chunk_size &&
        actual.original_file_sha256 == plan.original_file_sha256 &&
        actual.chunk_sha256 == part.chunk_sha256 &&
        actual.descriptor_hash == plan.descriptor_hash &&
        actual.encoder_config_id == plan.config_id;
}

std::filesystem::path staging_path_for(const std::filesystem::path &output_root,
                                       const SetPlan &plan) {
    std::string base = sanitize_filename(plan.original_filename);
    if (const auto dot = base.find_last_of('.'); dot != std::string::npos)
        base.resize(dot);
    return output_root / std::filesystem::u8path(
        "." + base + "_" + plan.original_file_sha256.hexValue().substr(0, 8) + ".vsx-staging");
}

std::filesystem::path final_path_for(const std::filesystem::path &output_root,
                                     const SetPlan &plan) {
    std::string base = sanitize_filename(plan.original_filename);
    if (const auto dot = base.find_last_of('.'); dot != std::string::npos)
        base.resize(dot);
    return output_root / std::filesystem::u8path(
        base + "_" + id_hex(plan.set_id).substr(0, 8));
}

// Check actual filesystem entries, not just lexical prefixes. Do not traverse
// symlinks, dangling links, junctions, mount points or other Windows reparse
// points. Hardlinks also matter: the manifest backup uses copy_file.
// These checks reject an unsafe on-disk tree, but are not a lock: path-based
// codec/iostream APIs still leave a check/open race with a concurrent local
// writer. Recheck before writes; do not treat staging as a shared workspace.
void check_encode_entry(const std::filesystem::path &path) {
    std::error_code error;
    const auto status = std::filesystem::symlink_status(path, error);
    if (error && error != std::errc::no_such_file_or_directory)
        throw std::filesystem::filesystem_error("cannot inspect encode path", path, error);
    if (std::filesystem::is_symlink(status))
        throw std::runtime_error("unsafe symlink in encode path: " + path.string());
#if defined(_WIN32)
    const auto attributes = GetFileAttributesW(path.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("unsafe reparse point in encode path: " + path.string());
    if (attributes == INVALID_FILE_ATTRIBUTES && GetLastError() != ERROR_FILE_NOT_FOUND &&
        GetLastError() != ERROR_PATH_NOT_FOUND)
        throw std::runtime_error("cannot inspect encode path attributes: " + path.string());
#endif
    if (std::filesystem::is_regular_file(status) && std::filesystem::hard_link_count(path) != 1)
        throw std::runtime_error("unsafe hard link in encode path: " + path.string());
    if (std::filesystem::exists(status) && !std::filesystem::is_directory(status) &&
        !std::filesystem::is_regular_file(status))
        throw std::runtime_error("unsafe special file in encode path: " + path.string());
}

void check_encode_path(const std::filesystem::path &path) {
    auto current = path.root_path();
    for (const auto &component : path.relative_path()) {
        current /= component;
        check_encode_entry(current);
    }
}

void check_encode_tree(const std::filesystem::path &path) {
    check_encode_path(path);
    if (!std::filesystem::is_directory(path)) return;
    for (const auto &entry : std::filesystem::recursive_directory_iterator(path))
        check_encode_entry(entry.path());
}

bool completed_encode_part(const std::filesystem::path &video, const PartPlan &part) {
    return part.local_decode_state == "Exact" && std::filesystem::is_regular_file(video) &&
        std::filesystem::file_size(video) == part.actual_output_bytes &&
        lower(sha256_file(video).hexValue()) == lower(part.video_sha256);
}

void remove_scoped(const std::filesystem::path &target,
                   const std::filesystem::path &root) {
    const auto absolute_target = std::filesystem::absolute(target).lexically_normal();
    const auto absolute_root = std::filesystem::absolute(root).lexically_normal();
    const auto relative = absolute_target.lexically_relative(absolute_root);
    // Compare the first component, not a string prefix: "..cache" is a valid
    // child name, and path::native() is not a wide string off Windows.
    if (relative.empty() || *relative.begin() == std::filesystem::path("..") ||
        absolute_target == absolute_root)
        throw std::runtime_error("refusing to remove a path outside the requested output root");
    std::filesystem::remove_all(absolute_target);
}

void atomic_publish_with_optional_replace(
    const std::filesystem::path &staged,
    const std::filesystem::path &target,
    const std::filesystem::path &scope_root,
    const bool overwrite) {
    if (!std::filesystem::exists(target)) {
        if (std::filesystem::is_directory(staged)) {
            publish_directory_with_retry(staged, target, [&] {
                check_encode_tree(staged);
                check_encode_tree(target);
                if (std::filesystem::exists(target))
                    throw std::runtime_error("output exists; refusing publication");
            });
        } else {
            std::filesystem::rename(staged, target);
        }
        return;
    }
    if (!overwrite)
        throw std::runtime_error("output exists; use --overwrite");
    auto backup = target;
    backup += ".vsx-replace-backup";
    if (std::filesystem::exists(backup))
        throw std::runtime_error(
            "safe overwrite backup already exists; refusing replacement");
    std::filesystem::rename(target, backup);
    try {
        std::filesystem::rename(staged, target);
    } catch (...) {
        std::error_code restore_error;
        std::filesystem::rename(backup, target, restore_error);
        if (restore_error)
            throw std::runtime_error(
                "new publish and automatic restoration both failed; "
                "the prior output remains at " + backup.string());
        throw;
    }
    remove_scoped(backup, scope_root);
}

void write_recovery_state(const std::filesystem::path &path, const SetPlan &plan,
                          const std::filesystem::path &partial,
                          const std::set<uint32_t> &completed,
                          const std::string &state) {
    SafeOutputFile safe(path);
    std::ofstream out(safe.partial_path());
    out << "{\n  \"schema\": \"vidstorex.video_set.recovery\",\n  \"version\": 1,\n"
        << "  \"set_id\": \"" << id_hex(plan.set_id) << "\",\n"
        << "  \"descriptor_hash\": \"" << plan.descriptor_hash.hexValue() << "\",\n"
        << "  \"temporary_path\": \"" << partial.filename().generic_string() << "\",\n"
        << "  \"original_size\": " << plan.original_file_size << ",\n"
        << "  \"original_sha256\": \"" << plan.original_file_sha256.hexValue() << "\",\n"
        << "  \"state\": \"" << state << "\",\n  \"completed\": [";
    bool first = true;
    for (const auto index : completed) {
        if (!first) out << ','; first = false;
        const auto &p = plan.parts[index];
        out << "{\"part_index\":" << index << ",\"offset\":" << p.chunk_offset
            << ",\"length\":" << p.chunk_size << ",\"chunk_sha256\":\""
            << p.chunk_sha256.hexValue() << "\"}";
    }
    out << "]\n}\n";
    out.close(); safe.commit();
}

std::set<uint32_t> read_completed_state(const std::filesystem::path &state,
                                        const SetPlan &plan,
                                        const std::filesystem::path &partial) {
    std::set<uint32_t> completed;
    if (!std::filesystem::exists(state) || !std::filesystem::exists(partial)) return completed;
    std::ifstream in(state);
    const std::string text((std::istreambuf_iterator<char>(in)), {});
    if (text.find(id_hex(plan.set_id)) == std::string::npos ||
        text.find(plan.descriptor_hash.hexValue()) == std::string::npos ||
        std::filesystem::file_size(partial) != plan.original_file_size) return completed;
    for (const auto &part : plan.parts) {
        const std::string marker = "\"part_index\":" + std::to_string(part.part_index);
        if (text.find(marker) != std::string::npos &&
            sha256_file_range(partial, part.chunk_offset, part.chunk_size) == part.chunk_sha256)
            completed.insert(part.part_index);
    }
    return completed;
}

std::vector<std::filesystem::path> collect_videos(const std::filesystem::path &input) {
    std::vector<std::filesystem::path> videos;
    if (std::filesystem::is_regular_file(input) && is_video_path(input)) videos.push_back(input);
    else if (std::filesystem::is_directory(input)) {
        for (const auto &entry : std::filesystem::recursive_directory_iterator(input,
                 std::filesystem::directory_options::skip_permission_denied))
            if (entry.is_regular_file() && is_video_path(entry.path())) videos.push_back(entry.path());
    }
    std::sort(videos.begin(), videos.end());
    return videos;
}

std::filesystem::path unique_scan_directory(const std::filesystem::path &parent) {
    const auto token = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = parent / (".vsx-scan-" + std::to_string(token));
    std::filesystem::create_directories(path);
    return path;
}

std::vector<Candidate> scan_candidates(const std::vector<std::filesystem::path> &videos,
                                       const std::filesystem::path &temporary,
                                       const std::string &password,
                                       std::vector<std::filesystem::path> &corrupt_videos,
                                       std::vector<UnsupportedVideo> &unsupported_videos,
                                       const ProgressReporter *progress = nullptr,
                                       const bool keep_payloads = false) {
    std::vector<Candidate> candidates;
    std::size_t ordinal = 0;
    for (const auto &video : videos) {
        if (progress) progress->emit({
            .phase = "decoding_video",
            .message = "Checking embedded Video Set information",
            .secondary_message = "The original file is not being rebuilt yet.",
            .current_item = video.filename().string(),
            .current = ordinal + 1,
            .total = videos.size(),
            .completed = ordinal,
            .progress_current = ordinal,
            .progress_total = videos.size(),
            .determinate = true,
            .candidates = videos.size(),
            .checked = ordinal,
            .verified = candidates.size(),
            .corrupt = corrupt_videos.size()
        });
        const auto payload = temporary / ("scan-" + std::to_string(ordinal++) + ".payload");
        const ms_status_t decoded = decode_video_status(video, payload, password);
        if (decoded == MS_ERR_UNSUPPORTED_CODEC) {
            const char *detail = ms_last_error_detail();
            unsupported_videos.push_back(
                {video, detail && *detail ? detail : ms_status_string(decoded)});
            std::error_code ignored; std::filesystem::remove(payload, ignored);
            continue;
        }
        if (decoded != MS_OK) {
            corrupt_videos.push_back(video);
            if (progress) progress->emit({
                .phase = "reading_metadata",
                .message = "Checking embedded Video Set information",
                .current_item = video.filename().string(),
                .current = ordinal,
                .total = videos.size(),
                .completed = ordinal,
                .progress_current = ordinal,
                .progress_total = videos.size(),
                .determinate = true,
                .candidates = videos.size(),
                .checked = ordinal,
                .verified = candidates.size(),
                .corrupt = corrupt_videos.size()
            });
            continue;
        }
        PartEnvelopeV1 envelope;
        std::string error;
        if (!verify_logical_payload(payload, &envelope, &error)) {
            if (parse_envelope_file(payload).kind != ParseKind::NotVideoSet)
                corrupt_videos.push_back(video);
            std::error_code ignored; std::filesystem::remove(payload, ignored);
            continue;
        }
        if (keep_payloads) {
            candidates.push_back({video, envelope, payload});
        } else {
            candidates.push_back({video, envelope});
            std::error_code ignored; std::filesystem::remove(payload, ignored);
        }
        if (progress) progress->emit({
            .phase = "reading_metadata",
            .message = "Checking embedded Video Set information",
            .current_item = video.filename().string(),
            .current = ordinal,
            .total = videos.size(),
            .completed = ordinal,
            .progress_current = ordinal,
            .progress_total = videos.size(),
            .determinate = true,
            .candidates = videos.size(),
            .checked = ordinal,
            .verified = candidates.size(),
            .corrupt = corrupt_videos.size()
        });
    }
    return candidates;
}

SetPlan plan_from_envelopes(const std::vector<Candidate> &candidates,
                            const std::string &set_id) {
    const auto first = std::find_if(candidates.begin(), candidates.end(),
        [&](const Candidate &c) { return id_hex(c.envelope.set_id) == set_id; });
    if (first == candidates.end()) throw std::runtime_error("no usable Video Set parts found");
    const auto &e = first->envelope;
    SetPlan plan;
    plan.set_id = e.set_id;
    plan.original_filename = sanitize_filename(e.original_filename);
    plan.original_file_size = e.original_file_size;
    plan.original_file_sha256 = e.original_file_sha256;
    plan.profile = reliability_profile_from_id(e.profile_stable_id);
    plan.profile_name = std::string(reliability_profile_definition(plan.profile).cli_name);
    plan.config_id = e.encoder_config_id;
    plan.block_size = e.block_size;
    plan.bits_per_symbol = e.bits_per_symbol;
    plan.signal_strength = e.signal_milli / 1000.0;
    plan.repair_percent = e.repair_basis_points / 100.0;
    plan.width = e.width; plan.height = e.height; plan.fps = e.fps;
    plan.descriptor_hash = e.descriptor_hash;
    plan.parts.resize(e.part_count);
    std::vector<bool> seen(e.part_count);
    for (const auto &candidate : candidates) {
        const auto &x = candidate.envelope;
        if (id_hex(x.set_id) != set_id || x.part_index >= plan.parts.size()) continue;
        if (x.original_file_size != plan.original_file_size ||
            x.original_file_sha256 != plan.original_file_sha256 ||
            x.part_count != plan.parts.size() || x.descriptor_hash != plan.descriptor_hash)
            continue;
        if (!seen[x.part_index]) {
            auto &p = plan.parts[x.part_index];
            p.part_index = x.part_index; p.part_id = x.part_id;
            p.chunk_offset = x.chunk_offset; p.chunk_size = x.chunk_size;
            p.chunk_sha256 = x.chunk_sha256; seen[x.part_index] = true;
        }
    }
    return plan;
}

int do_plan(const Options &options) {
    const ProgressReporter progress(options, "plan");
    progress.emit({.phase = "hashing_source",
                   .message = "Reading and hashing the source file"});
    auto plan = plan_file(options.input, plan_options(options));
    populate_chunk_hashes(options.input, plan);
    progress.emit({.type = "result", .phase = "completed",
                   .message = "Video Set plan is ready",
                   .total = plan.parts.size(),
                   .status = "plan_ready"});
    print_plan(plan);
    return 0;
}

int do_encode(const Options &options) {
    const ProgressReporter progress(options, "encode");
    const std::filesystem::path source = options.input;
    const auto output_root = std::filesystem::absolute(options.output).lexically_normal();
    check_encode_path(output_root);
    progress.emit({.phase = "hashing_source",
                   .message = "Reading and hashing the source file"});
    const auto source_before = sha256_file(source);
    progress.emit({.phase = "calculating_plan",
                   .message = "Calculating the Video Set plan"});
    auto plan = plan_file(source, plan_options(options));
    populate_chunk_hashes(source, plan);
    if (plan.original_file_sha256 != source_before) throw std::runtime_error("source changed while hashing");
    auto staging = staging_path_for(output_root, plan);
    check_encode_tree(staging);
    if (options.resume && std::filesystem::exists(staging / "set_manifest.json")) {
        auto resumed = read_manifest(staging / "set_manifest.json");
        if (resumed.original_file_sha256 != plan.original_file_sha256 ||
            resumed.original_file_size != plan.original_file_size ||
            resumed.target_duration_seconds != plan.target_duration_seconds ||
            resumed.maximum_actual_video_size_bytes != plan.maximum_actual_video_size_bytes ||
            resumed.reserve_percent != plan.reserve_percent || resumed.profile != plan.profile)
            throw std::runtime_error("staging manifest does not match source or split policy; refusing mixed resume");
        plan = std::move(resumed);
    } else if (std::filesystem::exists(staging)) {
        if (!options.overwrite) throw std::runtime_error("staging set already exists; use --resume or --overwrite");
        remove_scoped(staging, output_root);
    }
    const auto final = final_path_for(output_root, plan);
    check_encode_tree(final);
    if (std::filesystem::exists(final) && !options.overwrite && !options.plan_only)
        throw std::runtime_error("output exists; use --overwrite");
    // Preflight every part before modifying even the manifest or backup.
    for (const auto &part : plan.parts) {
        const auto video = staging / "videos" / std::filesystem::u8path(part.expected_video_filename);
        if (std::filesystem::exists(video) && !options.overwrite &&
            !(options.resume && completed_encode_part(video, part)))
            throw std::runtime_error("video output exists; use --overwrite");
    }
    // A resumed set must keep the encryption of the parts already written:
    // otherwise it "succeeds" yet no single password recovers every part.
    // Checked before the manifest or any part is written.
    if (!options.plan_only) {
        if (plan.encryption_mode == "none" || plan.encryption_mode == "password") {
            if ((plan.encryption_mode == "password") == options.password.empty())
                throw std::runtime_error(
                    plan.encryption_mode == "password"
                        ? "this Video Set was started with a password; resume it with the same password"
                        : "this Video Set was started without a password; resume it without one or use --overwrite");
            if (plan.encryption_mode == "password" &&
                password_check_for(options.password, plan.password_check_salt) != plan.password_check)
                throw std::runtime_error(
                    "the password differs from the one used for the parts already encoded; "
                    "resume with the original password");
        } else {
            // Manifest from an older version: verify one completed part
            // directly before trusting the given password for the rest.
            for (const auto &part : plan.parts) {
                const auto video = staging / "videos" / std::filesystem::u8path(part.expected_video_filename);
                if (!completed_encode_part(video, part)) continue;
                std::filesystem::create_directories(staging / "recovery");
                const auto probe = staging / "recovery" / "resume-password-check.payload";
                const auto status = decode_video_status(video, probe, options.password);
                const auto plain = options.password.empty() || status != MS_OK
                    ? MS_ERR_CRYPTO : decode_video_status(video, probe, std::string());
                std::error_code ignored;
                std::filesystem::remove(probe, ignored);
                if (status != MS_OK)
                    throw std::runtime_error(
                        "the completed parts cannot be decoded with the given password setting; "
                        "resume with the original password (or none)");
                if (plain == MS_OK)
                    throw std::runtime_error(
                        "the completed parts are not encrypted; resume without a password or use --overwrite");
                break;
            }
        }
        if (plan.encryption_mode.empty() || !options.resume)
            record_encryption_policy(plan, options.password);
    }
    const auto save_manifest = [&] {
        check_encode_tree(staging);
        write_manifest_atomic(staging / "set_manifest.json", plan);
    };
    std::filesystem::create_directories(staging / "videos");
    std::filesystem::create_directories(staging / "returned");
    std::filesystem::create_directories(staging / "recovery");
    save_manifest();
    print_plan(plan);
    if (options.plan_only) return 0;

    for (std::size_t index = 0; index < plan.parts.size(); ++index) {
        auto &part = plan.parts[index];
        const auto video = staging / "videos" /
            std::filesystem::u8path(part.expected_video_filename);
        check_encode_tree(staging);
        if (options.resume && completed_encode_part(video, part)) {
            std::cout << "Resume: verified part " << index + 1 << " already complete\n";
            progress.emit({.phase = "verifying_part",
                           .message = "Part already verified exactly",
                           .current_item = part.expected_video_filename,
                           .current = index + 1,
                           .total = plan.parts.size(),
                           .completed = index + 1,
                           .progress_current = index + 1,
                           .progress_total = plan.parts.size(),
                           .determinate = true});
            continue;
        }
        if (std::filesystem::exists(video) && !options.overwrite)
            throw std::runtime_error("video output exists; use --overwrite");
        progress.emit({.phase = "encoding_part",
                       .message = "Encoding Video Set part",
                       .current_item = part.expected_video_filename,
                       .current = index + 1,
                       .total = plan.parts.size(),
                       .completed = index,
                       .progress_current = index,
                       .progress_total = plan.parts.size(),
                       .determinate = true});
        const auto payload = staging / (".part-" + std::to_string(index) + ".payload");
        const auto decoded = staging / (".part-" + std::to_string(index) + ".decoded");
        part.local_encode_state = "Encoding";
        part.local_decode_state = "Pending";
        save_manifest();
        write_logical_payload(source, plan, part, payload);
        // Encode to a fresh sibling and publish separately. The codec/API's
        // replacing writer must never receive an existing manifest target.
        // A short scratch stem also avoids nesting the long deterministic part
        // name inside the API's own SafeOutputFile name (Windows MAX_PATH).
        SafeOutputFile pending_video(video.parent_path() / "encode.mkv");
        const std::string payload_text = payload.string();
        const std::string video_text = pending_video.partial_path().string();
        ms_encode_options_t encode{};
        encode.input_path = payload_text.c_str(); encode.output_path = video_text.c_str();
        encode.password = options.password.c_str(); encode.password_len = options.password.size();
        encode.encrypt = options.password.empty() ? 0 : 1;
        encode.hash_algorithm = MS_HASH_CRC32;
        encode.encoding_mode = mode_for(plan.profile);
        encode.repair_ratio = plan.repair_percent / 100.0;
        encode.repair_ratio_is_set = 1;
        ms_result_t result{};
        const auto status = ms_encode(&encode, &result);
        if (status != MS_OK) {
            part.local_encode_state = "Failed";
            part.notes = ms_status_string(status);
            save_manifest();
            // The detail names the path that failed; keep it out of the
            // manifest, which must not carry absolute local paths.
            std::string reason = ms_status_string(status);
            if (const char *detail = ms_last_error_detail(); detail && *detail)
                reason += std::string(" (") + detail + ")";
            throw std::runtime_error("part encode failed: " + reason);
        }
        check_encode_tree(staging);
        atomic_publish_with_optional_replace(
            pending_video.partial_path(), video, staging, options.overwrite);
        part.local_encode_state = "Encoded";
        part.actual_frames = result.total_frames;
        part.actual_duration_seconds = plan.fps > 0 ? static_cast<double>(result.total_frames) / plan.fps : 0;
        part.actual_output_bytes = std::filesystem::file_size(video);
        part.video_sha256 = lower(sha256_file(video).hexValue());
        if (plan.maximum_actual_video_size_bytes != 0 &&
            part.actual_output_bytes > plan.maximum_actual_video_size_bytes) {
            if (index == 0 && plan.adaptive_retry_count < 3) {
                const long double scaled = static_cast<long double>(plan.selected_chunk_payload_bytes) *
                    plan.maximum_actual_video_size_bytes / part.actual_output_bytes * 0.95L;
                const uint64_t reduced = static_cast<uint64_t>((std::max)(1.0L, std::floor(scaled)));
                std::error_code ignored;
                std::filesystem::remove(video, ignored); std::filesystem::remove(payload, ignored);
                PlanOptions replanned = plan_options(options);
                replanned.deterministic_set_id = plan.set_id;
                replanned.forced_chunk_payload_bytes = reduced;
                const uint32_t retries = plan.adaptive_retry_count + 1;
                plan = plan_file(source, replanned);
                plan.adaptive_retry_count = retries;
                populate_chunk_hashes(source, plan);
                save_manifest();
                index = static_cast<std::size_t>(-1);
                continue;
            }
            part.local_encode_state = "Failed size cap";
            part.notes = "actual video exceeds hard size cap";
            save_manifest();
            throw std::runtime_error("actual video exceeds hard size cap; set remains in staging");
        }
        ms_result_t decoded_result{};
        progress.emit({.phase = "verifying_part",
                       .message = "Verifying the encoded part locally",
                       .current_item = part.expected_video_filename,
                       .current = index + 1,
                       .total = plan.parts.size(),
                       .completed = index,
                       .progress_current = index,
                       .progress_total = plan.parts.size(),
                       .determinate = true});
        if (!decode_video(video, decoded, options.password, &decoded_result)) {
            part.local_decode_state = "Failed";
            save_manifest();
            throw std::runtime_error("local verification decode failed");
        }
        PartEnvelopeV1 actual;
        std::string verification_error;
        if (!verify_logical_payload(decoded, &actual, &verification_error) ||
            !envelope_matches(actual, plan, part)) {
            part.local_decode_state = "Failed";
            part.notes = verification_error.empty() ? "embedded metadata mismatch" : verification_error;
            save_manifest();
            throw std::runtime_error("local part verification failed: " + part.notes);
        }
        part.local_decode_state = "Exact";
        part.local_encode_state = "Locally verified";
        part.notes.clear();
        std::error_code ignored;
        std::filesystem::remove(payload, ignored); std::filesystem::remove(decoded, ignored);
        save_manifest();
        progress.emit({.phase = "verifying_part",
                       .message = "Part verified exactly",
                       .current_item = part.expected_video_filename,
                       .current = index + 1,
                       .total = plan.parts.size(),
                       .completed = index + 1,
                       .progress_current = index + 1,
                       .progress_total = plan.parts.size(),
                       .determinate = true});
        std::cout << "Part " << index + 1 << '/' << plan.parts.size() << " locally verified exact\n";
    }
    if (sha256_file(source) != source_before) throw std::runtime_error("source file changed during encode");
    plan.aggregate_state = infer_status(plan);
    check_encode_tree(staging);
    write_reports(staging, plan);
    write_manual_workflow_files(staging, plan, options.upload_batch_size);
    save_manifest();
    progress.emit({.phase = "finalizing",
                   .message = "Publishing the verified Video Set"});
    check_encode_tree(final);
    atomic_publish_with_optional_replace(
        staging, final, output_root, options.overwrite);
    std::cout << "Video Set locally verified and atomically published: " << final.string() << "\n";
    progress.emit({.type = "result", .phase = "completed",
                   .message = "Video Set locally verified",
                   .total = plan.parts.size(),
                   .completed = plan.parts.size(),
                   .progress_current = plan.parts.size(),
                   .progress_total = plan.parts.size(),
                   .determinate = true,
                   .status = "locally_verified",
                   .output_path = final.string()});
    return 0;
}

int do_status(const Options &options) {
    const auto plan = read_manifest(options.manifest);
    std::vector<uint32_t> missing;
    const auto root = std::filesystem::path(options.manifest).parent_path();
    for (const auto &p : plan.parts) {
        const auto video = root / "videos" /
            std::filesystem::u8path(p.expected_video_filename);
        if (!std::filesystem::exists(video)) missing.push_back(p.part_index);
    }
    std::cout << "Set ID: " << id_hex(plan.set_id) << "\nSource: " << plan.original_filename
              << "\nProfile/config: " << plan.profile_name << " / " << plan.config_id
              << "\nParts: " << plan.parts.size() - missing.size() << '/' << plan.parts.size()
              << "\nStatus: " << infer_status(plan, missing) << "\n";
    if (!missing.empty()) {
        std::cout << "Missing parts:";
        for (const auto index : missing) std::cout << ' ' << index + 1;
        std::cout << '\n';
        return kExitIncomplete;
    }
    return 0;
}

int do_inspect(const Options &options) {
    const ProgressReporter progress(options, "scan");
    progress.emit({.phase = "discovering_files",
                   .message = "Discovering downloaded videos",
                   .secondary_message =
                       "The original file is not being rebuilt yet."});
    const auto videos = collect_videos(options.input);
    if (videos.empty()) throw std::runtime_error("no supported video files found");
    progress.emit({.phase = "reading_metadata",
                   .message = "Checking embedded Video Set information",
                   .secondary_message =
                       "The original file is not being rebuilt yet.",
                   .total = videos.size(),
                   .progress_current = 0,
                   .progress_total = videos.size(),
                   .determinate = true,
                   .candidates = videos.size(),
                   .checked = 0,
                   .verified = 0,
                   .corrupt = 0});
    const auto temporary = unique_scan_directory(std::filesystem::temp_directory_path());
    std::vector<std::filesystem::path> corrupt;
    std::vector<UnsupportedVideo> unsupported;
    const auto candidates = scan_candidates(
        videos, temporary, options.password, corrupt, unsupported, &progress);
    std::error_code ignored; std::filesystem::remove_all(temporary, ignored);
    std::map<std::string, std::map<uint32_t, std::vector<Candidate>>> sets;
    for (const auto &c : candidates)
        sets[id_hex(c.envelope.set_id)][c.envelope.part_index].push_back(c);
    bool conflict_found = false;
    uint64_t expected_total = 0;
    uint64_t returned_total = 0;
    uint64_t duplicate_total = 0;
    uint64_t conflict_total = 0;
    uint64_t missing_total = 0;
    constexpr size_t max_issue_examples = 8;
    std::vector<uint32_t> missing_part_numbers;
    for (const auto &[set_id, parts] : sets) {
        const auto first = std::find_if(candidates.begin(), candidates.end(),
            [&](const Candidate &c) { return id_hex(c.envelope.set_id) == set_id; });
        std::cout << "Set " << set_id << ": " << first->envelope.original_filename
                  << ", available " << parts.size() << '/' << first->envelope.part_count << " parts";
        std::size_t duplicate_count = 0;
        std::size_t conflict_count = 0;
        for (const auto &[index, group] : parts) {
            if (group.size() < 2) continue;
            const auto &expected = group.front().envelope;
            const bool conflict = std::any_of(
                group.begin() + 1, group.end(), [&](const Candidate &candidate) {
                    const auto &actual = candidate.envelope;
                    return actual.part_id != expected.part_id ||
                           actual.chunk_sha256 != expected.chunk_sha256 ||
                           actual.chunk_offset != expected.chunk_offset ||
                           actual.chunk_size != expected.chunk_size ||
                           actual.descriptor_hash != expected.descriptor_hash;
                });
            if (conflict) ++conflict_count;
            else duplicate_count += group.size() - 1;
        }
        conflict_found = conflict_found || conflict_count != 0;
        const auto missing_count =
            first->envelope.part_count > parts.size()
                ? first->envelope.part_count - parts.size() : 0;
        expected_total += first->envelope.part_count;
        returned_total += parts.size();
        duplicate_total += duplicate_count;
        conflict_total += conflict_count;
        missing_total += missing_count;
        if (options.jsonl_progress && sets.size() == 1 && missing_count != 0) {
            for (uint32_t index = 0; index < first->envelope.part_count &&
                    missing_part_numbers.size() < max_issue_examples; ++index) {
                if (!parts.contains(index)) missing_part_numbers.push_back(index + 1);
            }
        }
        std::cout << ", duplicates " << duplicate_count
                  << ", conflicts " << conflict_count
                  << ", missing " << missing_count << "\n";
    }
    if (!unsupported.empty()) {
        std::cout << "Unsupported codec videos: " << unsupported.size() << "\n";
        // Unrelated AV1 files next to a complete set are only noted; when no
        // set is complete they are the likely cause and must be named.
        if (sets.empty() || missing_total != 0)
            throw_unsupported_codec(unsupported);
    }
    if (!corrupt.empty()) std::cout << "Corrupt/unreadable videos: " << corrupt.size() << "\n";
    std::vector<std::string> unreadable_videos;
    if (options.jsonl_progress) {
        for (size_t i = 0; i < (std::min)(corrupt.size(), max_issue_examples); ++i) {
            const auto name = corrupt[i].filename().u8string();
            unreadable_videos.emplace_back(name.begin(), name.end());
        }
    }
    progress.emit({.phase = "completed",
                   .message = "Downloaded video scan complete",
                   .progress_current = videos.size(),
                   .progress_total = videos.size(),
                   .determinate = true,
                   .candidates = videos.size(),
                   .checked = videos.size(),
                   .verified = candidates.size(),
                   .expected_parts = expected_total,
                   .returned_parts = returned_total,
                   .missing = missing_total,
                   .corrupt = corrupt.size(),
                   .duplicates = duplicate_total,
                   .conflicts = conflict_total,
                   .status = sets.empty() ? "no_video_set" :
                       (corrupt.empty() && !conflict_found &&
                        missing_total == 0 ? "scan_complete" :
                                             "scan_needs_attention"),
                   .missing_part_numbers = std::move(missing_part_numbers),
                   .unreadable_videos = std::move(unreadable_videos)});
    if (sets.empty()) return kExitCorrupt;
    return corrupt.empty() && !conflict_found ? 0 : kExitCorrupt;
}

int do_recover(const Options &options) {
    const ProgressReporter progress(options, "recover");
    progress.emit({.phase = "preparing",
                   .message = "Preparing recovery",
                   .secondary_message =
                       "Verified parts will be decoded and written to the original file."});
    std::filesystem::path input = options.input;
    std::filesystem::path output = options.output;
    std::filesystem::create_directories(output);
    std::optional<SetPlan> manifest_plan;
    std::filesystem::path manifest_path;
    std::filesystem::path video_source = input;
    if (std::filesystem::is_regular_file(input) && input.filename() == "set_manifest.json") {
        manifest_path = input;
        manifest_plan = read_manifest(input);
        if (!options.videos_dir.empty()) video_source = options.videos_dir;
        else if (std::filesystem::exists(input.parent_path() / "returned") &&
                 !collect_videos(input.parent_path() / "returned").empty())
            video_source = input.parent_path() / "returned";
        else video_source = input.parent_path() / "videos";
    } else if (!options.manifest.empty() && std::filesystem::exists(options.manifest)) {
        manifest_path = options.manifest; manifest_plan = read_manifest(manifest_path);
        if (!options.videos_dir.empty()) video_source = options.videos_dir;
    }
    progress.emit({.phase = "discovering_files",
                   .message = "Finding verified Video Set parts"});
    const auto videos = collect_videos(video_source);
    if (videos.empty()) throw std::runtime_error("no supported video files found for recovery");
    const auto temporary = unique_scan_directory(output);
    std::vector<std::filesystem::path> unreadable;
    std::vector<UnsupportedVideo> unsupported;
    // Scanning already decodes every video in full. Keeping those verified
    // payloads lets recovery skip a second decode of each part (the most
    // expensive step), at the cost of holding them on disk until they are
    // written. Do that only when the output disk can hold, with margin, the
    // payloads plus the recovered file; both are bounded by the video bytes.
    uint64_t video_bytes = 0;
    for (const auto &video : videos) {
        std::error_code size_error;
        const auto size = std::filesystem::file_size(video, size_error);
        if (!size_error) video_bytes += size;
    }
    std::error_code space_error;
    const auto space = std::filesystem::space(output, space_error);
    constexpr uint64_t reuse_margin_bytes = 1ull << 30;
    const bool reuse_scan_payloads = !space_error &&
        video_bytes <= (std::numeric_limits<uint64_t>::max() - reuse_margin_bytes) / 2 &&
        space.available >= 2 * video_bytes + reuse_margin_bytes;
    const auto candidates = scan_candidates(
        videos, temporary, options.password, unreadable, unsupported, &progress,
        reuse_scan_payloads);
    if (!unsupported.empty())
        std::cout << "Unsupported codec videos: " << unsupported.size() << "\n";
    std::map<std::string, std::vector<Candidate>> groups;
    for (const auto &c : candidates) groups[id_hex(c.envelope.set_id)].push_back(c);
    if (manifest_plan) {
        const auto wanted = id_hex(manifest_plan->set_id);
        for (auto it = groups.begin(); it != groups.end();) {
            if (it->first != wanted) it = groups.erase(it); else ++it;
        }
        if (!groups.contains(wanted)) groups[wanted] = {};
    }
    if (groups.empty()) {
        std::error_code ignored; std::filesystem::remove_all(temporary, ignored);
        if (!unsupported.empty()) throw_unsupported_codec(unsupported);
        std::cerr << "No valid embedded Video Set envelopes were recovered; corrupt videos: " << unreadable.size() << "\n";
        return kExitCorrupt;
    }
    int overall = 0;
    for (auto &[set_id, group] : groups) {
        SetPlan plan = manifest_plan && id_hex(manifest_plan->set_id) == set_id ?
            *manifest_plan : plan_from_envelopes(candidates, set_id);
        std::map<uint32_t, std::vector<Candidate>> by_index;
        for (const auto &c : group) by_index[c.envelope.part_index].push_back(c);
        std::vector<uint32_t> missing, duplicates, conflicts, corrupt_indices;
        std::map<uint32_t, Candidate> chosen;
        for (uint32_t index = 0; index < plan.parts.size(); ++index) {
            auto found = by_index.find(index);
            if (found == by_index.end() || found->second.empty()) { missing.push_back(index); continue; }
            const auto &first = found->second.front();
            bool conflict = false;
            for (const auto &candidate : found->second) {
                if (candidate.envelope.part_id != first.envelope.part_id ||
                    candidate.envelope.chunk_sha256 != first.envelope.chunk_sha256 ||
                    candidate.envelope.chunk_offset != first.envelope.chunk_offset ||
                    candidate.envelope.chunk_size != first.envelope.chunk_size ||
                    candidate.envelope.descriptor_hash != plan.descriptor_hash) conflict = true;
            }
            if (conflict || !envelope_matches(first.envelope, plan, plan.parts[index])) {
                conflicts.push_back(index); continue;
            }
            if (found->second.size() > 1) duplicates.push_back(index);
            chosen.emplace(index, first);
        }
        if (!unreadable.empty()) {
            std::cout << "Unreadable/corrupt video candidates: " << unreadable.size() << "\n";
            if (manifest_plan) {
                const auto count = (std::min)(missing.size(), unreadable.size());
                corrupt_indices.insert(corrupt_indices.end(), missing.begin(),
                                       missing.begin() + static_cast<std::ptrdiff_t>(count));
            }
        }
        if (!unsupported.empty() && !missing.empty()) {
            std::error_code ignored; std::filesystem::remove_all(temporary, ignored);
            throw_unsupported_codec(unsupported);
        }
        if (manifest_plan || missing.empty()) {
            uint64_t covered = 0;
            for (const auto &part : plan.parts) {
                if (part.chunk_offset != covered || covered > plan.original_file_size ||
                    part.chunk_size > plan.original_file_size - covered) {
                    conflicts.push_back(part.part_index);
                    break;
                }
                covered += part.chunk_size;
            }
            if (covered != plan.original_file_size && conflicts.empty())
                conflicts.push_back(0);
        }
        const auto report_root = manifest_path.empty() ? output / ("recovery_" + set_id.substr(0, 8)) : manifest_path.parent_path();
        std::filesystem::create_directories(report_root / "reports");
        if (!missing.empty() || !conflicts.empty() || !corrupt_indices.empty()) {
            plan.aggregate_state = infer_status(plan, missing, conflicts, corrupt_indices);
            write_reports(report_root, plan, missing, duplicates, conflicts, corrupt_indices);
            std::cout << "Set " << set_id << ": " << plan.aggregate_state << "\n";
            overall = (conflicts.empty() && corrupt_indices.empty()) ?
                (std::max)(overall, kExitIncomplete) : (std::max)(overall, kExitCorrupt);
            continue;
        }
        const std::string final_name = sanitize_filename(options.output_name.empty() ?
            plan.original_filename : options.output_name);
        const auto final = output / std::filesystem::u8path(final_name);
        const auto recovery_dir = report_root / "recovery";
        std::filesystem::create_directories(recovery_dir);
        const auto partial = recovery_dir / (final_name + ".vsx.partial");
        const auto state = recovery_dir / "recovery_state.json";
        if (options.restart_recovery) {
            std::error_code ignored; std::filesystem::remove(partial, ignored); std::filesystem::remove(state, ignored);
        }
        if (std::filesystem::exists(final) && !options.overwrite)
            throw std::runtime_error("recovery output exists; use --overwrite");
        std::set<uint32_t> completed = options.resume ? read_completed_state(state, plan, partial) : std::set<uint32_t>{};
        uint64_t recovered_bytes = 0;
        for (const auto index : completed)
            if (index < plan.parts.size())
                recovered_bytes += plan.parts[index].chunk_size;
        if (!std::filesystem::exists(partial)) {
            std::ofstream create(partial, std::ios::binary | std::ios::trunc);
            if (plan.original_file_size > 0) {
                create.seekp(static_cast<std::streamoff>(plan.original_file_size - 1)); create.put('\0');
            }
        }
        std::fstream assembled(partial, std::ios::binary | std::ios::in | std::ios::out);
        if (!assembled) throw std::runtime_error("could not open recovery partial output");
        for (uint32_t index = 0; index < plan.parts.size(); ++index) {
            if (completed.contains(index)) { std::cout << "Resume: part " << index + 1 << " already verified\n"; continue; }
            progress.emit({.phase = "decoding_video",
                           .message = "Decoding a verified Video Set part",
                           .current_item = chosen.at(index).video.filename().string(),
                           .current = index + 1,
                           .total = plan.parts.size(),
                           .completed = completed.size(),
                           .progress_current = recovered_bytes,
                           .progress_total = plan.original_file_size,
                           .determinate = plan.original_file_size != 0});
            const auto &pick = chosen.at(index);
            std::filesystem::path payload = pick.payload;
            if (payload.empty() || !std::filesystem::is_regular_file(payload)) {
                payload = temporary / ("recover-" + set_id.substr(0, 8) + '-' + std::to_string(index) + ".payload");
                if (!decode_video(pick.video, payload, options.password)) {
                    corrupt_indices.push_back(index); break;
                }
            }
            PartEnvelopeV1 actual; std::string error;
            if (!verify_logical_payload(payload, &actual, &error) ||
                !envelope_matches(actual, plan, plan.parts[index])) {
                corrupt_indices.push_back(index); break;
            }
            progress.emit({.phase = "verifying_part",
                           .message = "Part metadata and hash verified",
                           .current_item = chosen.at(index).video.filename().string(),
                           .current = index + 1,
                           .total = plan.parts.size(),
                           .completed = completed.size(),
                           .progress_current = recovered_bytes,
                           .progress_total = plan.original_file_size,
                           .determinate = plan.original_file_size != 0});
            std::ifstream chunk(payload, std::ios::binary);
            chunk.seekg(actual.header_length);
            assembled.seekp(static_cast<std::streamoff>(actual.chunk_offset));
            std::vector<char> buffer(1024 * 1024);
            uint64_t remaining = actual.chunk_size;
            while (remaining) {
                const auto count = static_cast<std::streamsize>((std::min)(remaining, static_cast<uint64_t>(buffer.size())));
                chunk.read(buffer.data(), count);
                if (chunk.gcount() != count) { corrupt_indices.push_back(index); break; }
                assembled.write(buffer.data(), count);
                remaining -= static_cast<uint64_t>(count);
                recovered_bytes += static_cast<uint64_t>(count);
                progress.emit({.phase = "writing_chunk",
                               .message = "Writing verified bytes to the original file",
                               .current_item = chosen.at(index).video.filename().string(),
                               .current = index + 1,
                               .total = plan.parts.size(),
                               .completed = completed.size(),
                               .progress_current = recovered_bytes,
                               .progress_total = plan.original_file_size,
                               .determinate = plan.original_file_size != 0});
            }
            assembled.flush();
            if (!corrupt_indices.empty()) break;
            if (sha256_file_range(partial, actual.chunk_offset, actual.chunk_size) != actual.chunk_sha256) {
                corrupt_indices.push_back(index); break;
            }
            completed.insert(index);
            plan.parts[index].recovered_state = "Exact";
            write_recovery_state(state, plan, partial, completed, "Recovering");
            std::error_code ignored; std::filesystem::remove(payload, ignored);
        }
        assembled.close();
        if (!corrupt_indices.empty()) {
            plan.aggregate_state = "Corrupt parts detected";
            write_reports(report_root, plan, {}, duplicates, {}, corrupt_indices);
            overall = (std::max)(overall, kExitCorrupt); continue;
        }
        progress.emit({.phase = "checking_full_file",
                       .message = "Checking the final full-file SHA-256",
                       .secondary_message =
                           "Recovery is complete only if this hash matches."});
        if (sha256_file(partial) != plan.original_file_sha256) {
            plan.aggregate_state = "Failed global SHA validation";
            write_recovery_state(state, plan, partial, completed, plan.aggregate_state);
            write_reports(report_root, plan);
            overall = (std::max)(overall, kExitHash); continue;
        }
        progress.emit({.phase = "finalizing",
                       .message = "Publishing the verified original file"});
        atomic_publish_with_optional_replace(
            partial, final, output, options.overwrite);
        plan.aggregate_state = "Recovered exact";
        plan.final_output_path = final.string();
        write_recovery_state(state, plan, final, completed, plan.aggregate_state);
        write_reports(report_root, plan, {}, duplicates);
        std::cout << "Set " << set_id << ": Recovered exact\nFinal: " << final.string()
                  << "\nSHA-256: " << plan.original_file_sha256.hexValue()
                  << "\nProfile: " << plan.profile_name << "\n";
        progress.emit({.type = "result", .phase = "completed",
                       .message = "Original file recovered exactly",
                       .current = plan.parts.size(),
                       .total = plan.parts.size(),
                       .completed = plan.parts.size(),
                       .progress_current = plan.original_file_size,
                       .progress_total = plan.original_file_size,
                       .determinate = plan.original_file_size != 0,
                       .status = "recovered_exact",
                       .sha256 = plan.original_file_sha256.hexValue(),
                       .output_path = final.string(),
                       .file_name = plan.original_filename,
                       .file_size = plan.original_file_size,
                       .profile_name = plan.profile_name,
                       .part_count = plan.parts.size()});
    }
    std::error_code ignored; std::filesystem::remove_all(temporary, ignored);
    return overall;
}

} // namespace

bool is_command(const char *command) {
    if (!command) return false;
    const std::string value(command);
    return value == "set-plan" || value == "set-encode" || value == "set-status" ||
           value == "set-recover" || value == "set-inspect" || value == "set-help";
}

int run(const int argc, char *argv[]) {
    const std::string command = argv[1];
    if (command == "set-help") { print_help(argv[0]); return 0; }
    std::optional<Options> parsed_options;
    const std::string operation = command == "set-plan" ? "plan" :
        command == "set-encode" ? "encode" :
        command == "set-inspect" ? "scan" :
        command == "set-recover" ? "recover" : "none";
    try {
        parsed_options = parse_options(argc, argv, command);
        const auto &options = *parsed_options;
        if (command == "set-plan") return do_plan(options);
        if (command == "set-encode") return do_encode(options);
        if (command == "set-status") return do_status(options);
        if (command == "set-inspect") return do_inspect(options);
        return do_recover(options);
    } catch (const UnsupportedCodecVideos &error) {
        if (parsed_options && operation != "none")
            ProgressReporter(*parsed_options, operation).emit({
                .type = "error", .phase = "failed",
                .message = error.what(),
                .suggested_action =
                    "Download the H.264 (avc1) versions of the videos, then scan again.",
                .can_retry = true, .exit_code = kExitUnsupportedCodec});
        std::cerr << "Video Set error: " << error.what() << "\n";
        return kExitUnsupportedCodec;
    } catch (const std::runtime_error &error) {
        if (std::string(error.what()) == "__help__") return 0;
        if (parsed_options && operation != "none")
            ProgressReporter(*parsed_options, operation).emit({
                .type = "error", .phase = "failed",
                .message = error.what(),
                .suggested_action =
                    "Review the input, available disk space, and technical log, then retry.",
                .can_retry = true, .exit_code = 1});
        std::cerr << "Video Set error: " << error.what() << "\n";
        return 1;
    } catch (const std::exception &error) {
        if (parsed_options && operation != "none")
            ProgressReporter(*parsed_options, operation).emit({
                .type = "error", .phase = "failed",
                .message = error.what(),
                .suggested_action =
                    "Correct the command arguments and retry.",
                .can_retry = true, .exit_code = kExitUsage});
        std::cerr << "Video Set argument error: " << error.what() << "\n";
        print_help(argv[0]);
        return kExitUsage;
    }
}

} // namespace video_set_cli
