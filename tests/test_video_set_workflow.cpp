#include "video_set_workflow.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace {

video_set::SetPlan sample_plan(uint32_t parts = 4) {
    video_set::SetPlan plan;
    plan.original_filename = "archive.bin";
    plan.original_file_size = 4096;
    plan.profile = ReliabilityProfile::HighCapacity;
    plan.profile_name = "high-capacity";
    plan.config_id = "538F2B009FAB";
    plan.parts.resize(parts);
    for (uint32_t index = 0; index < parts; ++index) {
        auto &part = plan.parts[index];
        part.part_index = index;
        part.chunk_size = 1024;
        part.estimated_duration_seconds = 2.0;
        part.estimated_output_bytes = 2048;
    }
    return plan;
}

TEST(VideoSetWorkflow, CreateStartsAtSourceAndResilientIsDefault) {
    video_set_workflow::Controller controller;
    EXPECT_EQ(controller.view().state, video_set_workflow::State::Welcome);
    controller.choose_create();
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::SourceRequired);
    EXPECT_EQ(controller.view().selected_profile, "resilient");
    controller.select_source("archive.bin", 4096);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::ReadyToPlan);
}

TEST(VideoSetWorkflow, RecoverStartsAtReturnedVideoSelection) {
    video_set_workflow::Controller controller;
    controller.choose_recover();
    EXPECT_EQ(controller.view().path, video_set_workflow::Path::Recover);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::AwaitingReturnedVideos);
}

TEST(VideoSetWorkflow, PlanningEncodingAndLocalVerificationStayLocal) {
    video_set_workflow::Controller controller;
    controller.choose_create();
    controller.select_source("archive.bin", 4096);
    controller.begin_planning();
    EXPECT_EQ(controller.view().state, video_set_workflow::State::Planning);
    controller.apply_plan(sample_plan());
    EXPECT_EQ(controller.view().state, video_set_workflow::State::Planned);
    controller.begin_encoding();
    controller.apply_local_verification(4);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::LocallyVerified);
    EXPECT_FALSE(controller.view().final_sha_exact);
    EXPECT_NE(controller.view().primary_message.find("locally"),
              std::string::npos);
}

TEST(VideoSetWorkflow, CancelledEncodeCanResume) {
    video_set_workflow::Controller controller;
    controller.choose_create();
    controller.select_source("archive.bin", 4096);
    controller.apply_plan(sample_plan());
    controller.begin_encoding();
    controller.cancel_encoding();
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::EncodingPaused);
    EXPECT_TRUE(controller.view().can_resume);
}

TEST(VideoSetWorkflow, ScanPrecedenceSeparatesMissingCorruptAndConflict) {
    video_set_workflow::Controller controller;
    controller.choose_recover();
    video_set_workflow::ScanSummary summary;
    summary.expected_parts = 4;
    summary.returned_parts = 3;
    summary.exact_parts = 3;
    summary.missing_parts = {2};
    controller.apply_scan(summary);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::IncompleteMissingParts);
    EXPECT_FALSE(controller.view().can_recover);

    summary.missing_parts.clear();
    summary.corrupt_parts = {2};
    controller.apply_scan(summary);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::CorruptPartsDetected);

    summary.conflict_count = 1;
    controller.apply_scan(summary);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::ConflictDetected);
}

TEST(VideoSetWorkflow, CompleteScanAllowsRecoveryAndOnlyExactShaSucceeds) {
    video_set_workflow::Controller controller;
    controller.choose_recover();
    video_set_workflow::ScanSummary summary;
    summary.expected_parts = 4;
    summary.returned_parts = 4;
    summary.exact_parts = 4;
    summary.duplicate_count = 1;
    controller.apply_scan(summary);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::ReadyToRecover);
    EXPECT_TRUE(controller.view().can_recover);
    controller.begin_recovery();
    controller.apply_recovery_result("recovered/archive.bin", false);
    EXPECT_EQ(controller.view().state, video_set_workflow::State::Failed);
    EXPECT_FALSE(controller.view().final_sha_exact);

    controller.apply_scan(summary);
    controller.begin_recovery();
    controller.apply_recovery_result("recovered/archive.bin", true);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::RecoveredExact);
    EXPECT_TRUE(controller.view().final_sha_exact);
}

TEST(VideoSetWorkflow, ResumeManifestInfersAwaitingUploadOrPausedEncoding) {
    auto plan = sample_plan();
    for (auto &part : plan.parts) part.local_decode_state = "Exact";
    video_set_workflow::Controller controller;
    controller.resume_from_manifest(plan);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::AwaitingUpload);

    plan.parts.back().local_decode_state = "Pending";
    controller.resume_from_manifest(plan);
    EXPECT_EQ(controller.view().state,
              video_set_workflow::State::EncodingPaused);
}

TEST(VideoSetWorkflow, PlanSummaryUsesBackendPlanValues) {
    const auto summary = video_set_workflow::summarize_plan(sample_plan(3));
    EXPECT_EQ(summary.part_count, 3u);
    EXPECT_DOUBLE_EQ(summary.maximum_part_duration_seconds, 2.0);
    EXPECT_DOUBLE_EQ(summary.total_duration_seconds, 6.0);
    EXPECT_EQ(summary.total_estimated_output_bytes, 6144u);
    EXPECT_EQ(summary.temporary_disk_bytes, 3072u);
    EXPECT_EQ(summary.recovery_disk_bytes, 4096u);
}

TEST(VideoSetWorkflow, YtDlpArgumentsAreShellFreeAndPreserveUrlAndTemplate) {
    const std::string url =
        "https://www.youtube.com/playlist?list=PL123&feature=shared";
    const auto args = video_set_workflow::ytdlp_arguments(
        url, std::filesystem::path("C:/Returned Videos"));
    ASSERT_EQ(args.size(), 7u);
    EXPECT_EQ(args[3],
              "bv*[height=1080][vcodec^=avc1]/"
              "bv*[height=1080][vcodec!^=av01]/"
              "bv*[height<=1080][vcodec^=avc1]/"
              "bv*[height<=1080][vcodec!^=av01]/"
              "bv*[height<=1080]");
    EXPECT_NE(args[5].find("%(title)s [%(id)s].%(ext)s"),
              std::string::npos);
    EXPECT_EQ(args.back(), url);
    // Interrupted downloads must stay in resumable .part files, never under
    // the final name where a rerun would skip them as complete.
    EXPECT_NE(std::find(args.begin(), args.end(), "--part"), args.end());
    EXPECT_EQ(std::find(args.begin(), args.end(), "--no-part"), args.end());
    for (const auto &argument : args) {
        EXPECT_EQ(argument.find("--cookies"), std::string::npos);
        EXPECT_EQ(argument.find("powershell"), std::string::npos);
        EXPECT_EQ(argument.find("cmd.exe"), std::string::npos);
    }
}

TEST(VideoSetWorkflow, YtDlpSelectorPrefersH264AndKeepsAv1ForLast) {
    // yt-dlp ranks AV1 first, but the bundled FFmpeg cannot decode AV1 in
    // software. Every alternative except the final fallback must either ask
    // for H.264 (avc1) or exclude AV1, and H.264 must lead at each height.
    std::vector<std::string> alternatives;
    std::string current;
    for (const char c : video_set_workflow::kYtDlpFormatSelector) {
        if (c == '/') {
            alternatives.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    alternatives.push_back(current);
    ASSERT_EQ(alternatives.size(), 5u);
    EXPECT_EQ(alternatives.front(), "bv*[height=1080][vcodec^=avc1]");
    for (std::size_t i = 0; i + 1 < alternatives.size(); ++i) {
        const auto &alternative = alternatives[i];
        EXPECT_TRUE(alternative.find("[vcodec^=avc1]") != std::string::npos ||
                    alternative.find("[vcodec!^=av01]") != std::string::npos)
            << alternative;
        if (alternative.find("[vcodec!^=av01]") != std::string::npos) {
            const std::string height =
                alternative.substr(0, alternative.find(']') + 1);
            ASSERT_GT(i, 0u);
            EXPECT_EQ(alternatives[i - 1], height + "[vcodec^=avc1]");
        }
    }
    EXPECT_EQ(alternatives.back(), "bv*[height<=1080]");
}

TEST(VideoSetWorkflow, UnsupportedCodecExitCodeIsDistinct) {
    // 3 incomplete, 4 corrupt, 5 hash mismatch; the GUI keys its AV1 message
    // on this value, so it must not collide with them.
    EXPECT_EQ(video_set_workflow::kUnsupportedVideoCodecExitCode, 6);
}

TEST(VideoSetWorkflow, PlaylistValidationRejectsInjectionAndNonPlaylistUrls) {
    EXPECT_TRUE(video_set_workflow::is_youtube_playlist_url(
        "https://youtube.com/playlist?list=PL123"));
    EXPECT_TRUE(video_set_workflow::is_youtube_playlist_url(
        "https://music.youtube.com/playlist?feature=share&list=PL123"));
    EXPECT_FALSE(video_set_workflow::is_youtube_playlist_url(
        "https://youtube.com/watch?v=abc"));
    EXPECT_FALSE(video_set_workflow::is_youtube_playlist_url(
        "https://youtube.com/playlist?list=PL123\ncalc.exe"));
    EXPECT_FALSE(video_set_workflow::is_youtube_playlist_url(
        "https://example.com/?next=youtube.com/playlist&list=PL123"));
    EXPECT_FALSE(video_set_workflow::is_youtube_playlist_url(
        "https://notyoutube.com/playlist?list=PL123"));
    EXPECT_FALSE(video_set_workflow::is_youtube_playlist_url(
        "https://youtube.com/playlist?list="));
}

TEST(VideoSetWorkflow, YtDlpDetectionPrefersSavedThenBundledThenPath) {
    const auto executable = [](const std::string_view value) {
        return value == "C:/Program Files/yt-dlp.exe" ||
               value == "C:/App/tools/yt-dlp.exe" ||
               value == "C:/Saved Tools/yt-dlp.exe";
    };
    // The user's own selection wins over everything else.
    EXPECT_EQ(video_set_workflow::select_ytdlp_executable(
                  "C:/Program Files/yt-dlp.exe",
                  {"C:/App/tools/yt-dlp.exe"},
                  "C:/Saved Tools/yt-dlp.exe", executable),
              "C:/Saved Tools/yt-dlp.exe");
    // Without one, the shipped copy beats a possibly stale PATH install.
    EXPECT_EQ(video_set_workflow::select_ytdlp_executable(
                  "C:/Program Files/yt-dlp.exe",
                  {"C:/App/tools/yt-dlp.exe"}, {}, executable),
              "C:/App/tools/yt-dlp.exe");
    // A saved selection that no longer exists falls through.
    EXPECT_EQ(video_set_workflow::select_ytdlp_executable(
                  "C:/Program Files/yt-dlp.exe",
                  {"C:/App/tools/yt-dlp.exe"},
                  "C:/Deleted/yt-dlp.exe", executable),
              "C:/App/tools/yt-dlp.exe");
    // PATH is the last resort (developer builds ship no copy).
    EXPECT_EQ(video_set_workflow::select_ytdlp_executable(
                  "C:/Program Files/yt-dlp.exe",
                  {"C:/Missing/yt-dlp.exe"}, {}, executable),
              "C:/Program Files/yt-dlp.exe");
    EXPECT_EQ(video_set_workflow::select_ytdlp_executable(
                  {}, {"C:/Missing/yt-dlp.exe"}, {}, executable),
              "");
}

TEST(VideoSetWorkflow, YtDlpProgressParsingIsOptionalAndNonFatal) {
    const auto parsed = video_set_workflow::parse_ytdlp_progress(
        "[download] Downloading item 2 of 4\n"
        "[download] Destination: returned/part 2.mkv\n"
        "[download] 37.5% of 20MiB at 2.5MiB/s ETA 00:05");
    ASSERT_TRUE(parsed.percent.has_value());
    EXPECT_DOUBLE_EQ(*parsed.percent, 37.5);
    EXPECT_EQ(parsed.current_item, 2u);
    EXPECT_EQ(parsed.total_items, 4u);
    ASSERT_TRUE(parsed.total_bytes.has_value());
    EXPECT_EQ(*parsed.total_bytes, 20u * 1024u * 1024u);
    ASSERT_TRUE(parsed.downloaded_bytes.has_value());
    EXPECT_EQ(*parsed.downloaded_bytes, 7864320u);
    ASSERT_TRUE(parsed.speed_bytes_per_second.has_value());
    EXPECT_DOUBLE_EQ(*parsed.speed_bytes_per_second, 2621440.0);
    EXPECT_EQ(parsed.eta_seconds, 5u);
    EXPECT_EQ(parsed.destination_filename, "returned/part 2.mkv");
    const auto unknown = video_set_workflow::parse_ytdlp_progress(
        "yt-dlp output changed but the process can continue");
    EXPECT_FALSE(unknown.percent.has_value());
    EXPECT_FALSE(unknown.current_item.has_value());
}

TEST(VideoSetWorkflow, OperationProgressStartsIndeterminateAndRejectsStaleEvents) {
    using namespace video_set_workflow;
    OperationProgressModel model;
    EXPECT_EQ(model.view().state, OperationState::Idle);
    const auto first = model.begin(OperationType::Scan,
        OperationPhase::DiscoveringFiles, 1000, "Scanning", "Discovering");
    EXPECT_TRUE(model.view().is_busy);
    EXPECT_FALSE(model.view().progress_percent.has_value());
    const auto second = model.begin(OperationType::Recover,
        OperationPhase::Preparing, 2000, "Recovering");
    EXPECT_GT(second, first);
    OperationEvent stale;
    stale.operation_id = first;
    stale.operation_type = OperationType::Scan;
    stale.phase = OperationPhase::Completed;
    EXPECT_FALSE(model.apply(stale, 2100));
    EXPECT_EQ(model.view().operation_id, second);
    EXPECT_EQ(model.view().operation_type, OperationType::Recover);
}

TEST(VideoSetWorkflow, OperationProgressIsDeterminateOnlyWithAnHonestTotal) {
    using namespace video_set_workflow;
    OperationProgressModel model;
    const auto id = model.begin(OperationType::Scan,
        OperationPhase::ReadingMetadata, 1000, "Scanning");
    OperationEvent event;
    event.operation_id = id;
    event.operation_type = OperationType::Scan;
    event.phase = OperationPhase::ReadingMetadata;
    event.progress_is_determinate = true;
    event.progress_current = 10;
    event.progress_total = 0;
    EXPECT_TRUE(model.apply(event, 2000));
    EXPECT_FALSE(model.view().progress_percent.has_value());
    event.progress_current = 12;
    event.progress_total = 10;
    EXPECT_TRUE(model.apply(event, 3000));
    ASSERT_TRUE(model.view().progress_percent.has_value());
    EXPECT_DOUBLE_EQ(*model.view().progress_percent, 100.0);
    EXPECT_EQ(model.view().progress_current, 10u);
}

TEST(VideoSetWorkflow, OperationProgressWatchdogCancelAndTerminalStatesAreSafe) {
    using namespace video_set_workflow;
    OperationProgressModel model;
    const auto id = model.begin(OperationType::Encode,
        OperationPhase::EncodingPart, 1000, "Encoding");
    EXPECT_TRUE(model.tick(31000));
    EXPECT_TRUE(model.view().taking_longer_than_usual);
    EXPECT_EQ(model.view().state, OperationState::Running);
    EXPECT_TRUE(model.request_cancel(32000));
    EXPECT_TRUE(model.request_cancel(33000));
    EXPECT_EQ(model.view().state, OperationState::Cancelling);
    EXPECT_EQ(model.view().primary_message, "Cancelling...");
    EXPECT_TRUE(model.cancel(id, 34000));
    EXPECT_TRUE(model.view().can_retry);
    EXPECT_FALSE(model.view().is_busy);
    EXPECT_FALSE(model.apply(OperationEvent{.operation_id = id}, 35000));
}

TEST(VideoSetWorkflow, OperationDurationsFreezeAndRetriesStartFromZero) {
    using namespace video_set_workflow;
    OperationProgressModel model;

    const auto plan = model.begin(OperationType::Plan,
        OperationPhase::HashingSource, 1000, "Planning");
    EXPECT_TRUE(model.tick(11000));
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 10.0);
    EXPECT_TRUE(model.complete(plan, 13000, "Plan ready"));
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 12.0);
    EXPECT_EQ(model.view().finished_at_ms, 13000);
    EXPECT_FALSE(model.tick(101000));
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 12.0);

    const auto encode = model.begin(OperationType::Encode,
        OperationPhase::Preparing, 101000, "Encoding");
    EXPECT_NE(encode, plan);
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 0.0);
    EXPECT_EQ(model.view().finished_at_ms, 0);
    EXPECT_TRUE(model.tick(106000));
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 5.0);
    EXPECT_TRUE(model.fail(encode, 107000, 5, "failed"));
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 6.0);
    EXPECT_FALSE(model.tick(200000));
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 6.0);

    const auto retry = model.begin(OperationType::Encode,
        OperationPhase::Preparing, 200000, "Retrying");
    EXPECT_GT(retry, encode);
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 0.0);
    EXPECT_TRUE(model.cancel(retry, 203000));
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 3.0);
    EXPECT_FALSE(model.tick(300000));
    EXPECT_DOUBLE_EQ(model.view().elapsed_seconds, 3.0);
}

TEST(VideoSetWorkflow, OperationDomainsSeparateCreateAndRecoverWork) {
    using namespace video_set_workflow;
    EXPECT_EQ(operation_domain(OperationType::Plan), OperationDomain::Create);
    EXPECT_EQ(operation_domain(OperationType::Encode), OperationDomain::Create);
    EXPECT_EQ(operation_domain(OperationType::Download),
              OperationDomain::Recover);
    EXPECT_EQ(operation_domain(OperationType::Scan), OperationDomain::Recover);
    EXPECT_EQ(operation_domain(OperationType::Recover),
              OperationDomain::Recover);
    EXPECT_EQ(operation_domain(OperationType::FinalHash),
              OperationDomain::Recover);
    EXPECT_EQ(operation_domain(OperationType::OAuth), OperationDomain::None);
    EXPECT_EQ(operation_domain(OperationType::Upload), OperationDomain::None);
}

TEST(VideoSetWorkflow, ActivityPresentationIsOwnedByItsExactWorkflowStep) {
    using namespace video_set_workflow;
    const auto visible = [](const PresentationPage page,
                            const OperationType type,
                            const bool planMatches = false,
                            const OperationState state =
                                OperationState::Running) {
        OperationProgress operation;
        operation.operation_id = 1;
        operation.operation_type = type;
        operation.state = state;
        return should_present_operation(page, operation, planMatches);
    };

    EXPECT_FALSE(visible(PresentationPage::None, OperationType::Plan, true));
    EXPECT_FALSE(visible(
        PresentationPage::CreateSource, OperationType::Plan, true));
    EXPECT_FALSE(visible(
        PresentationPage::CreateMode, OperationType::Plan, true));
    EXPECT_TRUE(visible(
        PresentationPage::CreatePlan, OperationType::Plan, true));
    EXPECT_TRUE(visible(
        PresentationPage::CreatePlan, OperationType::Plan, false));
    EXPECT_FALSE(visible(PresentationPage::CreatePlan, OperationType::Plan,
                         false, OperationState::Completed));
    EXPECT_TRUE(visible(PresentationPage::CreatePlan, OperationType::Plan,
                        true, OperationState::Completed));

    EXPECT_TRUE(visible(
        PresentationPage::CreateProgress, OperationType::Encode));
    EXPECT_FALSE(visible(
        PresentationPage::CreatePlan, OperationType::Encode));
    EXPECT_TRUE(visible(PresentationPage::RecoverSetup, OperationType::Scan));
    EXPECT_FALSE(visible(
        PresentationPage::RecoverDownload, OperationType::Scan));
    EXPECT_TRUE(visible(
        PresentationPage::RecoverProgress, OperationType::Recover));
    EXPECT_TRUE(visible(
        PresentationPage::RecoverProgress, OperationType::FinalHash));
    EXPECT_FALSE(visible(
        PresentationPage::RecoverSetup, OperationType::Recover));
}

TEST(VideoSetWorkflow, SourceAndProfileChangesInvalidateAnExistingPlan) {
    using namespace video_set_workflow;
    Controller controller;
    controller.choose_create();
    controller.select_source("archive.bin", 4096);
    controller.apply_plan(sample_plan());
    ASSERT_EQ(controller.view().state, State::Planned);

    controller.select_source("replacement.bin", 8192);
    EXPECT_EQ(controller.view().state, State::ReadyToPlan);
    EXPECT_EQ(controller.view().source_filename, "replacement.bin");

    controller.apply_plan(sample_plan());
    ASSERT_EQ(controller.view().state, State::Planned);
    controller.select_profile("resilient", "A4807C0503E1");
    EXPECT_EQ(controller.view().state, State::ReadyToPlan);
    EXPECT_EQ(controller.view().selected_profile, "resilient");
}

TEST(VideoSetWorkflow, StructuredProgressParsingIsSafeAndForwardCompatible) {
    using namespace video_set_workflow;
    const auto parsed = parse_progress_jsonl(
        R"({"type":"progress","operation_id":7,"operation":"scan","phase":"reading_metadata","message":"Dosyalar taranıyor","current_item":"parça ü.mkv","current":2,"total":4,"completed":1,"progress_current":2,"progress_total":4,"determinate":true,"candidates":4,"checked":2,"verified":1,"corrupt":1,"unknown_future_field":"ok"})");
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->operation_id, 7u);
    EXPECT_EQ(parsed->operation_type, OperationType::Scan);
    EXPECT_EQ(parsed->phase, OperationPhase::ReadingMetadata);
    EXPECT_EQ(parsed->current_item_name, "parça ü.mkv");
    EXPECT_EQ(parsed->progress_total, 4u);
    EXPECT_TRUE(parsed->has_scan_summary);
    EXPECT_EQ(parsed->scan.exact_parts, 1u);
    EXPECT_EQ(parsed->scan.corrupt_parts.size(), 1u);
    EXPECT_FALSE(parse_progress_jsonl("not json").has_value());
    EXPECT_FALSE(parse_progress_jsonl(
        R"({"type":"progress","operation_id":0,"operation":"scan"})").has_value());
}

TEST(VideoSetWorkflow, StructuredResultCarriesRecoveryProof) {
    using namespace video_set_workflow;
    const auto parsed = parse_progress_jsonl(
        R"({"type":"result","operation_id":9,"operation":"recover","status":"recovered_exact","sha256":"2FAD","output_path":"C:/out/archive.bin","file_name":"archive.bin","file_size":1048576,"profile_name":"high-capacity","part_count":4})");
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->state, OperationState::Completed);
    EXPECT_EQ(parsed->phase, OperationPhase::Completed);
    EXPECT_EQ(parsed->status, "recovered_exact");
    EXPECT_EQ(parsed->sha256, "2FAD");
    EXPECT_EQ(parsed->output_path, "C:/out/archive.bin");
    EXPECT_EQ(parsed->file_name, "archive.bin");
    EXPECT_EQ(parsed->file_size, 1048576u);
    EXPECT_EQ(parsed->profile_name, "high-capacity");
    EXPECT_EQ(parsed->part_count, 4u);
}

TEST(VideoSetWorkflow, CompletedScanDoesNotTreatPhaseValueAsAField) {
    using namespace video_set_workflow;
    const auto parsed = parse_progress_jsonl(
        R"({"type":"progress","operation_id":12,"operation":"scan","phase":"completed","future":{"missing":99},"message":"Scan finished","expected_parts":4,"returned_parts":3,"verified":4,"duplicates":1,"missing":1,"corrupt":0,"status":"scan_needs_attention","missing_part_numbers":[4]})");
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->phase, OperationPhase::Completed);
    EXPECT_FALSE(parsed->completed_items.has_value());
    EXPECT_TRUE(parsed->has_scan_summary);
    EXPECT_EQ(parsed->scan.exact_parts, 3u);
    EXPECT_EQ(parsed->scan.missing_parts.size(), 1u);
}

TEST(VideoSetWorkflow, StructuredErrorCarriesRetryGuidanceAndExitCode) {
    using namespace video_set_workflow;
    const auto parsed = parse_progress_jsonl(
        R"({"type":"error","operation_id":11,"operation":"encode","phase":"failed","message":"disk full","suggested_action":"Free disk space and retry.","can_retry":true,"exit_code":5})");
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->state, OperationState::Failed);
    EXPECT_EQ(parsed->phase, OperationPhase::Failed);
    EXPECT_TRUE(parsed->can_retry);
    EXPECT_EQ(parsed->backend_exit_code, 5);
    EXPECT_EQ(parsed->suggested_action, "Free disk space and retry.");
}

TEST(VideoSetWorkflow, RecentSetsDeduplicateAndRemainBounded) {
    std::vector<video_set_workflow::RecentSet> recent;
    for (int index = 0; index < 7; ++index) {
        recent = video_set_workflow::add_recent_set(
            std::move(recent),
            {"manifest-" + std::to_string(index),
             "set-" + std::to_string(index), "Planned", 4, index});
    }
    ASSERT_EQ(recent.size(), 5u);
    EXPECT_EQ(recent.front().manifest_path, "manifest-6");
    recent = video_set_workflow::add_recent_set(
        std::move(recent),
        {"manifest-4", "updated", "Recovered exact", 4, 99});
    ASSERT_EQ(recent.size(), 5u);
    EXPECT_EQ(recent.front().display_name, "updated");
}

TEST(VideoSetWorkflow, EncodeSummaryFollowsLiveStagesAndDerivesHonestRates) {
    using namespace video_set_workflow;
    ViewState workflow;
    workflow.source_size = 4u * 1024u * 1024u;
    workflow.part_count = 4;
    OperationProgressModel model;
    const auto id = model.begin(OperationType::Encode,
                                OperationPhase::Preparing, 1000,
                                "Creating and verifying videos");
    auto summary = summarize_encode_progress(model.view(), workflow);
    EXPECT_EQ(summary.prepare, StageStatus::Active);
    EXPECT_EQ(summary.build, StageStatus::Pending);
    EXPECT_EQ(summary.finalize, StageStatus::Pending);
    EXPECT_EQ(summary.total_parts, 4u);
    EXPECT_TRUE(summary.running);
    EXPECT_FALSE(summary.bytes_per_second.has_value());

    const auto part = [id](const OperationPhase phase, const uint64_t current,
                           const uint64_t completed) {
        OperationEvent event;
        event.operation_id = id;
        event.operation_type = OperationType::Encode;
        event.phase = phase;
        event.current_index = current;
        event.total_items = 4;
        event.completed_items = completed;
        event.progress_current = completed;
        event.progress_total = 4;
        event.progress_is_determinate = true;
        return event;
    };
    ASSERT_TRUE(model.apply(part(OperationPhase::EncodingPart, 1, 0), 2000));
    summary = summarize_encode_progress(model.view(), workflow);
    EXPECT_EQ(summary.prepare, StageStatus::Done);
    EXPECT_EQ(summary.build, StageStatus::Active);
    EXPECT_EQ(summary.current_part, 1u);
    EXPECT_FALSE(summary.verifying_current);
    // No verified part yet: no speed or per-video figure is invented.
    EXPECT_FALSE(summary.bytes_per_second.has_value());
    EXPECT_FALSE(summary.seconds_per_part.has_value());

    ASSERT_TRUE(model.apply(part(OperationPhase::VerifyingPart, 2, 1), 41000));
    summary = summarize_encode_progress(model.view(), workflow);
    EXPECT_TRUE(summary.verifying_current);
    EXPECT_EQ(summary.verified_parts, 1u);
    ASSERT_TRUE(summary.seconds_per_part.has_value());
    EXPECT_DOUBLE_EQ(*summary.seconds_per_part, 40.0);
    ASSERT_TRUE(summary.bytes_per_second.has_value());
    // One of four parts of 4 MiB in 40 s.
    EXPECT_DOUBLE_EQ(*summary.bytes_per_second, 1024.0 * 1024.0 / 40.0);
    ASSERT_TRUE(summary.remaining_seconds.has_value());
    EXPECT_DOUBLE_EQ(*summary.remaining_seconds, 120.0);

    OperationEvent finalizing;
    finalizing.operation_id = id;
    finalizing.operation_type = OperationType::Encode;
    finalizing.phase = OperationPhase::Finalizing;
    finalizing.completed_items = 4;
    ASSERT_TRUE(model.apply(finalizing, 161000));
    summary = summarize_encode_progress(model.view(), workflow);
    EXPECT_EQ(summary.build, StageStatus::Done);
    EXPECT_EQ(summary.finalize, StageStatus::Active);

    ASSERT_TRUE(model.complete(id, 162000));
    summary = summarize_encode_progress(model.view(), workflow);
    EXPECT_EQ(summary.prepare, StageStatus::Done);
    EXPECT_EQ(summary.build, StageStatus::Done);
    EXPECT_EQ(summary.finalize, StageStatus::Done);
    EXPECT_EQ(summary.verified_parts, 4u);
    EXPECT_FALSE(summary.running);
    EXPECT_FALSE(summary.remaining_seconds.has_value());
    EXPECT_DOUBLE_EQ(summary.elapsed_seconds, 161.0);
}

TEST(VideoSetWorkflow, EncodeSummaryMarksTheInterruptedStage) {
    using namespace video_set_workflow;
    ViewState workflow;
    workflow.part_count = 3;
    {
        OperationProgressModel model;
        const auto id = model.begin(OperationType::Encode,
                                    OperationPhase::Preparing, 0, "Encode");
        ASSERT_TRUE(model.cancel(id, 500));
        const auto summary = summarize_encode_progress(model.view(), workflow);
        EXPECT_EQ(summary.prepare, StageStatus::Stopped);
        EXPECT_EQ(summary.build, StageStatus::Pending);
    }
    {
        OperationProgressModel model;
        const auto id = model.begin(OperationType::Encode,
                                    OperationPhase::Preparing, 0, "Encode");
        OperationEvent event;
        event.operation_id = id;
        event.operation_type = OperationType::Encode;
        event.phase = OperationPhase::EncodingPart;
        event.current_index = 2;
        event.total_items = 3;
        event.completed_items = 1;
        ASSERT_TRUE(model.apply(event, 1000));
        ASSERT_TRUE(model.fail(id, 2000, 1, "failed"));
        const auto summary = summarize_encode_progress(model.view(), workflow);
        EXPECT_EQ(summary.prepare, StageStatus::Done);
        EXPECT_EQ(summary.build, StageStatus::Stopped);
        EXPECT_EQ(summary.finalize, StageStatus::Pending);
        EXPECT_EQ(summary.verified_parts, 1u);
        EXPECT_EQ(summary.current_part, 0u);
    }

    // Without a live encode, the persisted workflow state decides.
    const OperationProgress idle;
    workflow.state = State::EncodingPaused;
    workflow.local_verified_count = 2;
    auto summary = summarize_encode_progress(idle, workflow);
    EXPECT_EQ(summary.build, StageStatus::Stopped);
    EXPECT_EQ(summary.verified_parts, 2u);
    workflow.state = State::LocallyVerified;
    workflow.local_verified_count = 3;
    summary = summarize_encode_progress(idle, workflow);
    EXPECT_EQ(summary.finalize, StageStatus::Done);
    workflow.state = State::Planned;
    workflow.local_verified_count = 0;
    summary = summarize_encode_progress(idle, workflow);
    EXPECT_EQ(summary.prepare, StageStatus::Pending);
}

TEST(VideoSetWorkflow, HighCapacityMetadataRemainsOptInAndDistinct) {
    video_set_workflow::Controller controller;
    controller.choose_create();
    EXPECT_EQ(controller.view().selected_profile, "resilient");
    controller.select_profile("high-capacity", "538F2B009FAB");
    EXPECT_EQ(controller.view().selected_profile, "high-capacity");
    EXPECT_EQ(controller.view().config_id, "538F2B009FAB");
    EXPECT_EQ(video_set::kRealYoutubeValidation.validation_parts, 4u);
    EXPECT_EQ(reliability_profile_definition(
                  ReliabilityProfile::HighCapacity).validation_cases, 6);
}

} // namespace
