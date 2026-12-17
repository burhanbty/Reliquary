#include "youtube_sync_state.h"

#include "json.h"
#include "safe_output.h"

#include <algorithm>
#include <fstream>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>

namespace youtube_sync {
namespace {

// Escaped JSON string contents (without the surrounding quotes).
std::string escape(const std::string_view value) {
    const std::string quoted = json::quote(value);
    return quoted.substr(1, quoted.size() - 2);
}

std::string string_member(const json::Value &object, const std::string_view key) {
    const auto *value = object.find(key);
    return value && value->is_string() ? value->string() : std::string();
}

uint64_t number_member(const json::Value &object, const std::string_view key) {
    const auto *value = object.find(key);
    return value && value->is_number() ? value->u64() : 0;
}

UploadState parse_upload(const std::string_view value) {
    if (value == "pending") return UploadState::Pending;
    if (value == "session_created") return UploadState::SessionCreated;
    if (value == "uploading") return UploadState::Uploading;
    if (value == "uploaded") return UploadState::Uploaded;
    if (value == "session_expired") return UploadState::SessionExpired;
    if (value == "paused") return UploadState::Paused;
    return UploadState::Failed;
}

ProcessingState parse_processing(const std::string_view value) {
    if (value == "waiting") return ProcessingState::Waiting;
    if (value == "processing") return ProcessingState::Processing;
    if (value == "succeeded") return ProcessingState::Succeeded;
    if (value == "timed_out") return ProcessingState::TimedOut;
    return ProcessingState::Failed;
}

} // namespace

std::string_view privacy_name(const Privacy value) noexcept {
    switch (value) {
        case Privacy::Private: return "private";
        case Privacy::Unlisted: return "unlisted";
        case Privacy::Public: return "public";
    }
    return "private";
}

Privacy parse_privacy(const std::string_view value) {
    if (value == "private") return Privacy::Private;
    if (value == "unlisted") return Privacy::Unlisted;
    if (value == "public") return Privacy::Public;
    throw std::invalid_argument("invalid YouTube privacy value");
}

std::string_view upload_state_name(const UploadState value) noexcept {
    switch (value) {
        case UploadState::Pending: return "pending";
        case UploadState::SessionCreated: return "session_created";
        case UploadState::Uploading: return "uploading";
        case UploadState::Uploaded: return "uploaded";
        case UploadState::SessionExpired: return "session_expired";
        case UploadState::Paused: return "paused";
        case UploadState::Failed: return "failed";
    }
    return "failed";
}

std::string_view processing_state_name(const ProcessingState value) noexcept {
    switch (value) {
        case ProcessingState::Waiting: return "waiting";
        case ProcessingState::Processing: return "processing";
        case ProcessingState::Succeeded: return "succeeded";
        case ProcessingState::Failed: return "failed";
        case ProcessingState::TimedOut: return "timed_out";
    }
    return "failed";
}

void validate_sync_state(const SyncState &state,
                         const std::string_view expected_set_id) {
    if (state.set_id.empty()) throw std::invalid_argument("YouTube sync state has no set ID");
    if (!expected_set_id.empty() && state.set_id != expected_set_id)
        throw std::invalid_argument("YouTube sync state belongs to another Video Set");
    std::set<uint32_t> indices;
    for (const auto &part : state.parts) {
        if (!indices.insert(part.part_index).second)
            throw std::invalid_argument("YouTube sync state contains a duplicate part");
        if (part.upload_state == UploadState::Uploaded && part.youtube_video_id.empty())
            throw std::invalid_argument("uploaded YouTube part has no video ID");
    }
}

void write_sync_state_atomic(const std::filesystem::path &path,
                             const SyncState &state) {
    validate_sync_state(state);
    std::filesystem::create_directories(path.parent_path());
    SafeOutputFile safe(path);
    std::ofstream out(safe.partial_path(), std::ios::binary);
    out << "{\n  \"schema\": \"vidstorex.youtube_sync\",\n  \"version\": 1,\n"
        << "  \"set_id\": \"" << escape(state.set_id) << "\",\n"
        << "  \"playlist\": {\"requested_privacy\": \""
        << privacy_name(state.requested_privacy) << "\", \"actual_privacy\": \""
        << privacy_name(state.actual_privacy) << "\", \"playlist_id\": \""
        << escape(state.playlist_id) << "\", \"playlist_url\": \""
        << escape(state.playlist_url) << "\", \"created\": "
        << (state.playlist_created ? "true" : "false") << "},\n  \"parts\": [\n";
    for (std::size_t i = 0; i < state.parts.size(); ++i) {
        const auto &p = state.parts[i];
        out << "    {\"part_index\":" << p.part_index << ",\"part_id\":\""
            << escape(p.part_id) << "\",\"video_path\":\"" << escape(p.video_path)
            << "\",\"upload_state\":\"" << upload_state_name(p.upload_state)
            << "\",\"upload_session_uri\":\"" << escape(p.upload_session_uri)
            << "\",\"uploaded_bytes\":" << p.uploaded_bytes
            << ",\"youtube_video_id\":\"" << escape(p.youtube_video_id)
            << "\",\"requested_privacy\":\"" << privacy_name(p.requested_privacy)
            << "\",\"actual_privacy\":\"" << privacy_name(p.actual_privacy)
            << "\",\"playlist_item_id\":\"" << escape(p.playlist_item_id)
            << "\",\"processing_state\":\"" << processing_state_name(p.processing_state)
            << "\",\"processing_parts_done\":" << p.processing_parts_done
            << ",\"processing_parts_total\":" << p.processing_parts_total
            << ",\"returned_download_state\":\"" << escape(p.returned_download_state) << "\"}"
            << (i + 1 == state.parts.size() ? "\n" : ",\n");
    }
    out << "  ],\n  \"last_updated\": \"" << escape(state.last_updated) << "\"\n}\n";
    out.close();
    if (!out) throw std::runtime_error("could not write YouTube sync state");
    safe.commit();
}

SyncState read_sync_state(const std::filesystem::path &path,
                          const std::string_view expected_set_id) {
    std::ifstream in(path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), {});
    const json::Value root = json::parse(text, {.max_depth = 16, .max_bytes = 64u * 1024u * 1024u});
    if (!root.is_object() || string_member(root, "schema") != "vidstorex.youtube_sync" ||
        number_member(root, "version") != 1)
        throw std::runtime_error("unsupported YouTube sync state");
    SyncState state;
    state.set_id = string_member(root, "set_id");
    if (const auto *playlist = root.find("playlist"); playlist && playlist->is_object()) {
        state.requested_privacy = parse_privacy(string_member(*playlist, "requested_privacy"));
        state.actual_privacy = parse_privacy(string_member(*playlist, "actual_privacy"));
        state.playlist_id = string_member(*playlist, "playlist_id");
        state.playlist_url = string_member(*playlist, "playlist_url");
        const auto *created = playlist->find("created");
        state.playlist_created = created && created->is_bool() && created->boolean();
    }
    state.last_updated = string_member(root, "last_updated");
    if (const auto *parts = root.find("parts"); parts && parts->is_array()) {
        for (const auto &object : parts->array()) {
            if (!object.is_object()) throw std::runtime_error("invalid YouTube sync part");
            PartState part;
            const uint64_t index = number_member(object, "part_index");
            if (index > std::numeric_limits<uint32_t>::max())
                throw std::runtime_error("invalid YouTube sync part index");
            part.part_index = static_cast<uint32_t>(index);
            part.part_id = string_member(object, "part_id");
            part.video_path = string_member(object, "video_path");
            part.upload_state = parse_upload(string_member(object, "upload_state"));
            part.upload_session_uri = string_member(object, "upload_session_uri");
            part.uploaded_bytes = number_member(object, "uploaded_bytes");
            part.youtube_video_id = string_member(object, "youtube_video_id");
            part.requested_privacy = parse_privacy(string_member(object, "requested_privacy"));
            part.actual_privacy = parse_privacy(string_member(object, "actual_privacy"));
            part.playlist_item_id = string_member(object, "playlist_item_id");
            part.processing_state = parse_processing(string_member(object, "processing_state"));
            part.processing_parts_done = number_member(object, "processing_parts_done");
            part.processing_parts_total = number_member(object, "processing_parts_total");
            part.returned_download_state = string_member(object, "returned_download_state");
            state.parts.push_back(std::move(part));
        }
    }
    validate_sync_state(state, expected_set_id);
    return state;
}

} // namespace youtube_sync
