// This file is part of yt-media-storage, a tool for encoding media.
// Copyright (C) 2026 Brandon Li <https://brandonli.me/>
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include "drive_manager_ui.h"
#include "platform_strings.h"
#include "app_branding.h"
#include "brand_intro.h"
#include "instant_recovery.h"
#include "youtube_auth.h"
#include "youtube_sync_controller.h"
#include "youtube_upload_manager.h"
#include "encoding_reliability.h"
#include "media_storage.h"
#include "video_encoder.h"
#include "video_set.h"
#include "youtube_test_lab.h"
#include "interface_language.h"
#include "ui_theme.h"
#include "visual_components.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QApplication>
#include <QClipboard>
#include <QMainWindow>
#include <QMenuBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QStandardPaths>
#include <QSettings>
#include <QHeaderView>
#include <QFileInfo>
#include <QFontMetrics>
#include <QDateTime>
#include <QDesktopServices>
#include <QFormLayout>
#include <QStyle>
#include <QShowEvent>
#include <QLocale>
#include <QSignalBlocker>
#include <QSet>
#include <QUrl>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTextCursor>
#include <QTextDocument>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QTabBar>
#include <QMenu>
#include <QKeyEvent>

#include <array>
#include <chrono>
#include <cmath>
#include <numeric>
#include <vector>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <dwmapi.h>
#endif

namespace {

void applyNativeTitleBar(QWidget *window) {
#ifdef Q_OS_WIN
    const auto handle = reinterpret_cast<HWND>(window->internalWinId());
    if (!handle) return;
    const auto theme = vidstorex_ui::themeTokens(window->palette());
    const BOOL dark = theme.dark;
    const COLORREF background = RGB(theme.surfaceRaised.red(),
        theme.surfaceRaised.green(), theme.surfaceRaised.blue());
    const COLORREF foreground = RGB(theme.textPrimary.red(),
        theme.textPrimary.green(), theme.textPrimary.blue());
    // Keep the native frame and controls. Older Windows versions simply
    // retain their system colors when custom caption colors are unsupported.
    DwmSetWindowAttribute(handle, DWMWA_USE_IMMERSIVE_DARK_MODE,
                          &dark, sizeof(dark));
    DwmSetWindowAttribute(handle, DWMWA_CAPTION_COLOR,
                          &background, sizeof(background));
    DwmSetWindowAttribute(handle, DWMWA_TEXT_COLOR,
                          &foreground, sizeof(foreground));
#else
    Q_UNUSED(window);
#endif
}

constexpr int kHomePage = 0;
constexpr int kCreateSourcePage = 1;
constexpr int kCreateModePage = 2;
constexpr int kCreatePlanPage = 3;
constexpr int kCreateProgressPage = 4;
constexpr int kCreateUploadPage = 5;
constexpr int kRecoverDownloadPage = 6;
constexpr int kRecoverSetupPage = 7;
constexpr int kRecoverProgressPage = 8;
constexpr int kRecoverDonePage = 9;
constexpr int kRecentPage = 10;

[[maybe_unused]] constexpr const char *kVisualIdentityTranslationSources[]{
    QT_TRANSLATE_NOOP("DriveManagerUI", "General"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Language"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Storage"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Advanced"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Changes apply immediately and are saved for the next launch."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Advanced / YouTube Test Lab"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Advanced / Capacity Lab"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Advanced / Classic Video Set Tools"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Advanced Tools"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Classic Video Set Tools"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "YouTube Sync"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Experimental"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Advanced / Experimental / YouTube Sync"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Experimental feature\n\nYouTube Sync requires a Google Cloud project and OAuth configuration. It is not required for normal Reliquary use. Most users should upload Video Set videos manually and use the playlist link for recovery."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Open"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Technical tools and experiments are kept separate from the normal Create and Recover workflow."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Manual encoding, planning and recovery controls for expert workflows."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Generate, analyze and report controlled YouTube roundtrip experiments."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Explore geometry, modulation, repair and returned-video evidence."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Optional OAuth-assisted upload and verification workflow."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Low-level tools for creating, inspecting and recovering Video Sets."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Technical tools, experiments and low-level controls."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Reliquary is reading the source and calculating real part capacity."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Reading and hashing the source file"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Video Set plan is ready"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Plan completed"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Details"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Hide details"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Drop one file here, or use Choose file below."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "File:"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Output folder:"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Encrypt the videos with a password"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Password"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Repeat password"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Without encryption, anyone who has the video links can recover the file. "
        "Reliquary never stores the password: if it is lost, the file cannot be recovered."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Password:"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Only for encrypted Video Sets"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Enter a password for the encrypted Video Set."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "The two passwords do not match."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Use a password of at least 8 characters."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Check the password settings."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Choose folder..."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Paste a YouTube playlist link"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Recover from Playlist"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Paste a playlist link to download, scan, and recover one complete set."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Set or videos:"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Choose Set or Videos..."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Recovered file folder:"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Output folder..."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Choose manifest or video..."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Playlist URL:"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Select yt-dlp executable"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Choose returned videos manually"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Open Returned Folder"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Open Videos Folder"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Continue to upload guide"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Show part details"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Hide part details"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Show technical log"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Hide technical log"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Your file is ready to recover."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Next, upload every video as Unlisted."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "The full-file SHA-256 matches the original."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Video Set folder, set_manifest.json, video, or returned folder"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Downloading playlist item %1 of %2..."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Downloading returned videos..."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "When download finishes, choose Check Videos."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Review the estimate, then create the videos."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "FILE"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "PARTS"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "VIDEOS"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "CHECKED PARTS"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "VERIFIED PARTS"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "ORIGINAL FILE"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Open the videos folder."),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Upload every video as Unlisted."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Wait for 1080p processing to finish."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Put all videos in one playlist and copy its link."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Reliquary never signs in and never uploads automatically."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "VERIFIED BLOCKS → FULL-FILE SHA-256 → EXACT OUTPUT"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Turn your file into videos"),
    QT_TRANSLATE_NOOP("DriveManagerUI", "Store the videos"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Paste the playlist. Get your file back."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Choose a file and let Reliquary turn it into a resilient Video Set."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Upload the videos created by Reliquary and place them in a single YouTube playlist."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Reliquary downloads the videos, identifies the correct parts and rebuilds the original file."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Large files can be split across multiple videos automatically."),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Upload the videos\nUse Unlisted when possible\nWait for 1080p processing\nPlace all parts in one playlist"),
    QT_TRANSLATE_NOOP("DriveManagerUI",
        "Recovery is marked successful only after the reconstructed file is verified.")};

// Show paths the way Explorer does (C:\...). QDir, QFileInfo and
// std::filesystem accept either separator, so reading the text back is safe.
void setPathText(QLineEdit *edit, const QString &path) {
    if (edit) edit->setText(QDir::toNativeSeparators(path));
}

QString formatClockDuration(const double seconds) {
    const auto rounded = static_cast<qint64>((std::max)(0.0, seconds));
    return QString("%1:%2").arg(rounded / 60)
        .arg(rounded % 60, 2, 10, QLatin1Char('0'));
}

void rememberUiText(QWidget *widget) {
    if (!widget->property("i18nSource").isValid()) {
        QString text;
        if (auto *button = qobject_cast<QAbstractButton *>(widget))
            text = button->text();
        else if (auto *label = qobject_cast<QLabel *>(widget))
            text = label->text();
        else if (auto *group = qobject_cast<QGroupBox *>(widget))
            text = group->title();
        if (!text.isEmpty()) widget->setProperty("i18nSource", text);
    }
    if (auto *edit = qobject_cast<QLineEdit *>(widget);
        edit && !edit->placeholderText().isEmpty())
        edit->setProperty("i18nPlaceholder", edit->placeholderText());
}

void rememberItemTexts(QWidget *widget) {
    QStringList texts;
    if (auto *combo = qobject_cast<QComboBox *>(widget)) {
        for (int i = 0; i < combo->count(); ++i)
            texts << combo->itemText(i);
    } else if (auto *table = qobject_cast<QTableWidget *>(widget)) {
        for (int i = 0; i < table->columnCount(); ++i)
            texts << table->horizontalHeaderItem(i)->text();
    }
    widget->setProperty("i18nItems", texts);
}

template<typename TextWidget>
void setUiText(TextWidget *widget, const char *source) {
    widget->setProperty("i18nSource", source);
    widget->setText(QCoreApplication::translate("DriveManagerUI", source));
}

QScrollArea *scrollPage(QWidget *content, const QString &name,
                        const bool technical = false) {
    content->setProperty("responsivePage", true);
    content->setProperty("technicalPage", technical);
    auto *scroll = new QScrollArea();
    scroll->setObjectName(name);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setWidget(content);
    return scroll;
}

void configureAdvancedControl(QWidget *widget) {
    if (!qobject_cast<QAbstractButton *>(widget) &&
        !qobject_cast<QComboBox *>(widget) &&
        !qobject_cast<QLineEdit *>(widget) &&
        !qobject_cast<QAbstractSpinBox *>(widget)) return;
    widget->setProperty("advancedControl", true);
    widget->setMinimumHeight((std::max)(34,
        widget->fontMetrics().height() + 14));
}

void configureWideTable(QTableWidget *table, const int minimumHeight) {
    if (!table) return;
    table->setProperty("responsiveTable", true);
    table->setMinimumHeight(minimumHeight);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->horizontalHeader()->setSectionsMovable(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setMinimumSectionSize(64);
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->setVisible(false);
}

} // namespace

WorkerThread::WorkerThread(const Operation op, const QString &input, const QString &output,
                           const bool encrypt, const QString &password,
                           const QString &streamUrl, const int bitrate,
                           const int streamWidth, const int streamHeight,
                           const int streamFps, const double repairRatio,
                           std::optional<ms_encoding_estimate_t> estimate,
                           const bool lowDiskOverride,
                           QObject *parent)
    : QThread(parent), operation(op), inputPath(input), outputPath(output),
      encrypt(encrypt), password(password), streamUrl(streamUrl), bitrate(bitrate),
      streamWidth(streamWidth), streamHeight(streamHeight), streamFps(streamFps),
      repairRatio(repairRatio), preflightEstimate(std::move(estimate)),
      allowLowDisk(lowDiskOverride) {
}

static int gui_encode_progress(const uint64_t current, const uint64_t total, void *user) {
    auto *thread = static_cast<WorkerThread *>(user);
    if (total > 0) {
        const int pct = 5 + static_cast<int>(90 * (current + 1) / total);
        emit thread->progressUpdated(pct);
    }
    return thread->isInterruptionRequested() ? 1 : 0;
}

static int gui_decode_progress(const uint64_t current, const uint64_t total, void *user) {
    auto *thread = static_cast<WorkerThread *>(user);
    if (total > 0) {
        const int pct = 10 + static_cast<int>(70 * current / total);
        emit thread->progressUpdated(pct);
    }
    return thread->isInterruptionRequested() ? 1 : 0;
}

static int gui_stream_encode_progress(const uint64_t current, const uint64_t total, void *user) {
    auto *thread = static_cast<WorkerThread *>(user);
    if (total > 0) {
        const int pct = 5 + static_cast<int>(90 * (current + 1) / total);
        emit thread->progressUpdated(pct);
    }
    return thread->isInterruptionRequested() ? 1 : 0;
}

static int gui_stream_decode_progress(const uint64_t current, const uint64_t total, void *user) {
    auto *thread = static_cast<WorkerThread *>(user);
    if (total > 0) {
        const int pct = 10 + static_cast<int>(70 * current / total);
        emit thread->progressUpdated(pct);
    } else if (current > 0) {
        emit thread->progressUpdated(std::min(static_cast<int>(current % 90) + 10, 95));
    }
    return thread->isInterruptionRequested() ? 1 : 0;
}

static void emit_performance_report(WorkerThread *thread,
                                    const ms_result_t &result) {
    const size_t required = ms_format_performance_report(
        &result, nullptr, 0);
    std::vector<char> report(required);
    ms_format_performance_report(
        &result, report.data(), report.size());
    emit thread->logMessage(
        QString::fromUtf8(report.data()).trimmed());
}

// The C API names the path it could not open; the text is UTF-8.
static void emit_error_detail(WorkerThread *thread) {
    if (const char *detail = ms_last_error_detail(); detail && *detail) {
        emit thread->logMessage(
            QString("Details: %1").arg(QString::fromUtf8(detail)));
    }
}

static QString format_bytes(const uint64_t bytes) {
    static constexpr const char *units[] = {
        "B", "KiB", "MiB", "GiB", "TiB"};
    double value = static_cast<double>(bytes);
    std::size_t unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    const int decimals = unit == 0 ? 0 : 2;
    return QString("%1 %2")
        .arg(QLocale().toString(value, 'f', decimals),
             QString::fromLatin1(units[unit]));
}

static QString format_count(const uint64_t value) {
    return QLocale().toString(static_cast<qulonglong>(value));
}

static QString recent_opened_setting_key(const QString &manifestPath) {
    const auto digest = QCryptographicHash::hash(
        QDir::cleanPath(manifestPath).toUtf8(),
        QCryptographicHash::Sha256).toHex();
    return "videoSet/recentOpened/" + QString::fromLatin1(digest);
}

static youtube_sync::EndpointSet youtube_endpoint_set() {
    youtube_sync::EndpointSet endpoints;
#ifdef VIDSTOREX_ENABLE_TEST_HOOKS
    const QByteArray apiBase = qgetenv("VIDSTOREX_YOUTUBE_API_BASE");
    const QByteArray uploadBase = qgetenv("VIDSTOREX_YOUTUBE_UPLOAD_BASE");
    if (!apiBase.isEmpty()) endpoints.api_base = apiBase.toStdString();
    if (!uploadBase.isEmpty()) endpoints.upload_base = uploadBase.toStdString();
#endif
    return endpoints;
}

void WorkerThread::run() {
    const std::string input = inputPath.toStdString();
    const std::string output = outputPath.toStdString();
    const std::string pw = password.toStdString();

    if (operation == Encode) {
        emit statusUpdated("Starting encoding process...");
        emit logMessage("Encoding: " + inputPath + " -> " + outputPath);
        if (encrypt) {
            emit logMessage("Encrypting chunks with password");
        }
        emit progressUpdated(5);

        ms_encode_options_t opts{};
        opts.input_path = input.c_str();
        opts.output_path = output.c_str();
        opts.encrypt = encrypt ? 1 : 0;
        opts.password = pw.c_str();
        opts.password_len = pw.size();
        opts.hash_algorithm = MS_HASH_CRC32;
        opts.progress = gui_encode_progress;
        opts.progress_user = this;
        opts.repair_ratio = repairRatio;
        opts.repair_ratio_is_set = 1;
        opts.preflight_estimate = preflightEstimate
                                      ? &*preflightEstimate
                                      : nullptr;
        opts.preflight_duration_seconds =
            preflightEstimate
                ? preflightEstimate->preflight_duration_seconds
                : 0.0;
        opts.allow_low_disk = allowLowDisk ? 1 : 0;
        opts.encoding_mode = preflightEstimate
            ? preflightEstimate->encoding_mode
            : MS_ENCODING_MODE_RESILIENT;

        ms_result_t result{};

        if (const ms_status_t status = ms_encode(&opts, &result); status == MS_OK) {
            emit logMessage(QString("Input size: %1 bytes").arg(result.input_size));
            emit logMessage(QString("Chunks: %1").arg(result.total_chunks));
            emit logMessage(QString("Generated %1 packets in %2 frames")
                .arg(result.total_packets).arg(result.total_frames));
            emit_performance_report(this, result);
            emit progressUpdated(100);
            emit operationCompleted(
                true, "Encoding completed successfully", MS_OK);
        } else {
            emit_error_detail(this);
            emit operationCompleted(
                false, QString("Error: %1").arg(ms_status_string(status)),
                status);
        }
    } else if (operation == Decode) {
        emit statusUpdated("Starting decoding process...");
        emit logMessage("Decoding: " + inputPath + " -> " + outputPath);
        emit progressUpdated(10);

        ms_decode_options_t opts{};
        opts.input_path = input.c_str();
        opts.output_path = output.c_str();
        opts.password = pw.c_str();
        opts.password_len = pw.size();
        opts.progress = gui_decode_progress;
        opts.progress_user = this;

        ms_result_t result{};

        if (const ms_status_t status = ms_decode(&opts, &result); status == MS_OK) {
            emit logMessage(QString("Video size: %1 bytes").arg(result.input_size));
            emit logMessage(QString("Packets extracted: %1").arg(result.total_packets));
            emit logMessage(QString("Chunks decoded: %1").arg(result.total_chunks));
            emit logMessage(QString("Frames: %1").arg(result.total_frames));
            emit_performance_report(this, result);
            emit progressUpdated(100);
            emit operationCompleted(
                true, "Decoding completed successfully", MS_OK);
        } else {
            emit_error_detail(this);
            emit operationCompleted(
                false, QString("Error: %1").arg(ms_status_string(status)),
                status);
        }
    } else if (operation == StreamEncode) {
        const std::string url = streamUrl.toStdString();
        emit statusUpdated("Starting stream encode...");
        emit logMessage("Stream encode: " + inputPath + " -> " + streamUrl);
        emit logMessage(QString("Resolution: %1x%2 (%3 fps)").arg(streamWidth).arg(streamHeight).arg(streamFps));
        emit logMessage(QString("Bitrate: %1 kbps").arg(bitrate));
        if (encrypt) {
            emit logMessage("Encrypting chunks with password");
        }
        emit progressUpdated(5);

        ms_stream_encode_options_t opts{};
        opts.input_path = input.c_str();
        opts.stream_url = url.c_str();
        opts.encrypt = encrypt ? 1 : 0;
        opts.password = pw.c_str();
        opts.password_len = pw.size();
        opts.hash_algorithm = MS_HASH_CRC32;
        opts.bitrate_kbps = bitrate;
        opts.width = streamWidth;
        opts.height = streamHeight;
        opts.fps = streamFps;
        opts.progress = gui_stream_encode_progress;
        opts.progress_user = this;
        opts.repair_ratio = repairRatio;
        opts.repair_ratio_is_set = 1;

        ms_result_t result{};

        if (const ms_status_t status = ms_stream_encode(&opts, &result); status == MS_OK) {
            emit logMessage(QString("Input size: %1 bytes").arg(result.input_size));
            emit logMessage(QString("Chunks: %1").arg(result.total_chunks));
            emit logMessage(QString("Streamed %1 packets in %2 frames")
                .arg(result.total_packets).arg(result.total_frames));
            emit_performance_report(this, result);
            emit progressUpdated(100);
            emit operationCompleted(
                true, "Stream encode completed successfully", MS_OK);
        } else {
            emit operationCompleted(
                false,
                QString("Stream encode error: %1")
                    .arg(ms_status_string(status)),
                status);
        }
    } else if (operation == StreamDecode) {
        const std::string url = streamUrl.toStdString();
        emit statusUpdated("Waiting for stream...");
        emit logMessage("Stream decode: " + streamUrl + " -> " + outputPath);
        emit progressUpdated(5);

        ms_stream_decode_options_t opts{};
        opts.stream_url = url.c_str();
        opts.output_path = output.c_str();
        opts.password = pw.c_str();
        opts.password_len = pw.size();
        opts.timeout_sec = 30;
        opts.progress = gui_stream_decode_progress;
        opts.progress_user = this;

        ms_result_t result{};

        if (const ms_status_t status = ms_stream_decode(&opts, &result); status == MS_OK) {
            emit logMessage(QString("Packets extracted: %1").arg(result.total_packets));
            emit logMessage(QString("Chunks decoded: %1").arg(result.total_chunks));
            emit logMessage(QString("Frames: %1").arg(result.total_frames));
            emit logMessage(QString("Output size: %1 bytes").arg(result.output_size));
            emit_performance_report(this, result);
            emit progressUpdated(100);
            emit operationCompleted(
                true, "Stream decode completed successfully", MS_OK);
        } else {
            emit operationCompleted(
                false,
                QString("Stream decode error: %1")
                    .arg(ms_status_string(status)),
                status);
        }
    }
}

PreflightEstimateThread::PreflightEstimateThread(
    GuiPreflightJob job, QObject *parent)
    : QThread(parent), job_(std::move(job)) {
}

void PreflightEstimateThread::run() {
    emit phaseChanged(job_.generation, "Preparing estimate");
    if (isInterruptionRequested()) return;

    const std::string input = job_.inputPath.toStdString();
    const std::string output = job_.outputPath.toStdString();
    const std::string password = job_.password.toStdString();
    ms_encode_options_t options{};
    options.input_path = input.c_str();
    options.output_path = output.c_str();
    options.encrypt = job_.encrypted ? 1 : 0;
    options.password = password.c_str();
    options.password_len = password.size();
    options.hash_algorithm = MS_HASH_CRC32;
    options.repair_ratio = job_.repairRatio;
    options.repair_ratio_is_set = 1;
    options.encoding_mode = job_.encodingMode;

    emit phaseChanged(
        job_.generation, "Calculating packets and frames");
    emit phaseChanged(job_.generation, "Encoding probe");
    result_status_ = ms_estimate_encode(&options, 1, &estimate_);
    if (isInterruptionRequested()) return;
    emit phaseChanged(job_.generation, "Checking disk space");
    emit phaseChanged(job_.generation, "Finalizing estimate");
}

DriveManagerUI::DriveManagerUI(QWidget *parent)
    : QMainWindow(parent), isOperationRunning(false) {
    loadSettings();
    uiTranslator = new QTranslator(this);
    setUiLanguage(uiLanguage, false);
    setWindowTitle(QString::fromLatin1(vidstorex::branding::kProductName));
    setMinimumSize(1024, 640);

    setupUI();
    setupMenuBar();
    setupStatusBar();
    connectSignals();
    retranslateUserInterface();
    if (QSettings().value("ui/brandIntroVersion", 0).toInt() <
        vidstorex::branding::kBrandIntroVersion)
        showBrandIntro();
    else if (QSettings().value("ui/onboardingVersion", 0).toInt() <
             vidstorex::branding::kOnboardingVersion)
        showOnboarding();

    preflightDebounceTimer = new QTimer(this);
    preflightDebounceTimer->setSingleShot(true);
    preflightDebounceTimer->setInterval(400);
    connect(preflightDebounceTimer, &QTimer::timeout,
            this, &DriveManagerUI::runDebouncedPreflight);

    resetProgress();
    clearPreflightValues();
    updatePreflightPanel();
    logMessage("Drive Manager initialized");
}

DriveManagerUI::~DriveManagerUI() {
    shuttingDown = true;
    pendingPreflightJob.reset();
    preflightModel.beginShutdown();
    if (preflightThread && preflightThread->isRunning()) {
        preflightThread->requestInterruption();
        preflightThread->wait();
    }
    if (workerThread && workerThread->isRunning()) {
        workerThread->requestInterruption();
        workerThread->wait();
    }
    if (testLabProcess &&
        testLabProcess->state() != QProcess::NotRunning) {
        QFile cancel(testLabCancelFile);
        if (cancel.open(QIODevice::WriteOnly)) cancel.close();
        if (!testLabProcess->waitForFinished(10000))
            testLabProcess->kill();
    }
    if (videoSetProcess &&
        videoSetProcess->state() != QProcess::NotRunning) {
        videoSetProcess->terminate();
        if (!videoSetProcess->waitForFinished(3000))
            videoSetProcess->kill();
    }
    if (videoSetDownloadProcess &&
        videoSetDownloadProcess->state() != QProcess::NotRunning) {
        videoSetDownloadProcess->terminate();
        if (!videoSetDownloadProcess->waitForFinished(3000))
            videoSetDownloadProcess->kill();
    }
    saveSettings();
}

void DriveManagerUI::setupUI() {
    centralWidget = new VidStoreXAmbientCanvas(this);
    setCentralWidget(centralWidget);

    mainSplitter = new QSplitter(Qt::Horizontal, centralWidget);

    // Left panel
    auto *leftPanel = new QWidget();
    auto *leftLayout = new QVBoxLayout(leftPanel);

    // File operations group
    fileOperationsGroup = new QGroupBox("File Operations");
    auto *fileOpsLayout = new QGridLayout(fileOperationsGroup);

    fileOpsLayout->addWidget(new QLabel("Input File:"), 0, 0);
    inputFileEdit = new QLineEdit();
    inputFileEdit->setObjectName("inputFileEdit");
    inputFileEdit->setReadOnly(true);
    fileOpsLayout->addWidget(inputFileEdit, 0, 1);

    selectInputButton = new QPushButton("Browse...");
    fileOpsLayout->addWidget(selectInputButton, 0, 2);

    fileOpsLayout->addWidget(new QLabel("Output File:"), 1, 0);
    outputFileEdit = new QLineEdit();
    outputFileEdit->setObjectName("outputFileEdit");
    outputFileEdit->setReadOnly(true);
    fileOpsLayout->addWidget(outputFileEdit, 1, 1);

    selectOutputButton = new QPushButton("Browse...");
    fileOpsLayout->addWidget(selectOutputButton, 1, 2);

    encryptCheckBox = new QCheckBox("Encrypt with password");
    fileOpsLayout->addWidget(encryptCheckBox, 2, 0, 1, 3);

    fileOpsLayout->addWidget(new QLabel("Password:"), 3, 0);
    passwordEdit = new QLineEdit();
    passwordEdit->setPlaceholderText("For encrypt or decrypt");
    passwordEdit->setEchoMode(QLineEdit::Password);
    fileOpsLayout->addWidget(passwordEdit, 3, 1);
    passwordVisibilityButton = new QPushButton("Show");
    passwordVisibilityButton->setFixedWidth(selectInputButton->sizeHint().width());
    fileOpsLayout->addWidget(passwordVisibilityButton, 3, 2);

    fileOpsLayout->addWidget(new QLabel("Encoding mode:"), 4, 0);
    encodingModeCombo = new QComboBox();
    encodingModeCombo->setObjectName("encodingModeCombo");
    encodingModeCombo->addItem(
        "Resilient / Platform", MS_ENCODING_MODE_RESILIENT);
    encodingModeCombo->addItem(
        "Fast Local", MS_ENCODING_MODE_FAST_LOCAL);
    fileOpsLayout->addWidget(encodingModeCombo, 4, 1, 1, 2);

    encodingModeHelpLabel = new QLabel(
        "Resilient / Platform tolerates re-encoding and supports FEC. "
        "Fast Local is much smaller and faster, but is only for lossless "
        "local storage; lossy uploads or re-encoding may destroy the data.");
    encodingModeHelpLabel->setWordWrap(true);
    encodingModeHelpLabel->setStyleSheet(
        "color: palette(mid); font-size: 9pt;");
    fileOpsLayout->addWidget(encodingModeHelpLabel, 5, 0, 1, 3);

    fileOpsLayout->addWidget(new QLabel("Reliability:"), 6, 0);
    reliabilityProfileCombo = new QComboBox();
    reliabilityProfileCombo->setObjectName("reliabilityProfileCombo");
    reliabilityProfileCombo->addItem(
        "High Capacity (5%)",
        static_cast<int>(ReliabilityProfile::HighCapacity));
    reliabilityProfileCombo->addItem(
        "Balanced (20%)",
        static_cast<int>(ReliabilityProfile::Balanced));
    reliabilityProfileCombo->addItem(
        "Resilient (5%)",
        static_cast<int>(ReliabilityProfile::Local));
    reliabilityProfileCombo->addItem(
        "Durable (50%)",
        static_cast<int>(ReliabilityProfile::Durable));
    reliabilityProfileCombo->addItem("Custom", -1);
    reliabilityProfileCombo->setCurrentIndex(2);
    fileOpsLayout->addWidget(reliabilityProfileCombo, 6, 1);

    repairPercentSpinBox = new QDoubleSpinBox();
    repairPercentSpinBox->setObjectName("repairPercentSpinBox");
    repairPercentSpinBox->setRange(0.0, MAX_REPAIR_PERCENTAGE);
    repairPercentSpinBox->setDecimals(2);
    repairPercentSpinBox->setSingleStep(0.5);
    repairPercentSpinBox->setValue(DEFAULT_REPAIR_PERCENTAGE);
    repairPercentSpinBox->setSuffix("%");
    repairPercentSpinBox->setEnabled(false);
    fileOpsLayout->addWidget(repairPercentSpinBox, 6, 2);

    {
        const QSettings settings;
        const int saved_id = settings.value(
            "encoding/reliabilityProfileId",
            static_cast<int>(ReliabilityProfile::Local)).toInt();
        const auto saved_profile =
            reliability_profile_from_id(saved_id);
        const int saved_index = reliabilityProfileCombo->findData(
            static_cast<int>(saved_profile));
        reliabilityProfileCombo->setCurrentIndex(
            saved_index >= 0 ? saved_index : 2);
        repairPercentSpinBox->setValue(
            reliability_profile_definition(saved_profile)
                .repair_percentage);
    }

    reliabilityHelpLabel = new QLabel(
        "Higher repair improves damage tolerance, but increases frames, time, and output size.");
    reliabilityHelpLabel->setObjectName("reliabilityHelpLabel");
    reliabilityHelpLabel->setWordWrap(true);
    reliabilityHelpLabel->setStyleSheet("color: palette(mid); font-size: 9pt;");
    fileOpsLayout->addWidget(reliabilityHelpLabel, 7, 0, 1, 3);

    videoSetCheckBox = new QCheckBox(
        "Split as Video Set (file encode only; opens Video Set tab)");
    videoSetCheckBox->setObjectName("videoSetCheckBox");
    fileOpsLayout->addWidget(videoSetCheckBox, 8, 0, 1, 3);

    encodeButton = new QPushButton("Encode to Video");
    encodeButton->setObjectName("encodeButton");
    encodeButton->setIcon(QIcon::fromTheme("media-record"));
    fileOpsLayout->addWidget(encodeButton, 9, 0, 1, 3);

    decodeButton = new QPushButton("Decode from Video");
    decodeButton->setIcon(QIcon::fromTheme("media-playback-start"));
    fileOpsLayout->addWidget(decodeButton, 10, 0, 1, 3);

    leftLayout->addWidget(fileOperationsGroup);

    // Batch operations group
    batchGroup = new QGroupBox("Batch Operations");
    auto *batchLayout = new QVBoxLayout(batchGroup);

    fileListWidget = new QListWidget();
    fileListWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    batchLayout->addWidget(fileListWidget);

    auto *batchButtonsLayout = new QHBoxLayout();
    addFilesButton = new QPushButton("Add Files");
    removeFilesButton = new QPushButton("Remove Selected");
    clearFilesButton = new QPushButton("Clear All");
    batchButtonsLayout->addWidget(addFilesButton);
    batchButtonsLayout->addWidget(removeFilesButton);
    batchButtonsLayout->addWidget(clearFilesButton);
    batchLayout->addLayout(batchButtonsLayout);

    auto *batchOutputLayout = new QHBoxLayout();
    batchOutputLayout->addWidget(new QLabel("Output Directory:"));
    batchOutputDirEdit = new QLineEdit();
    batchOutputDirEdit->setReadOnly(true);
    batchOutputButton = new QPushButton("Browse...");
    batchOutputLayout->addWidget(batchOutputDirEdit);
    batchOutputLayout->addWidget(batchOutputButton);
    batchLayout->addLayout(batchOutputLayout);

    batchEncodeButton = new QPushButton("Batch Encode All");
    batchEncodeButton->setIcon(QIcon::fromTheme("document-save-all"));
    batchLayout->addWidget(batchEncodeButton);

    leftLayout->addWidget(batchGroup);

    // Streaming group
    streamGroup = new QGroupBox("Streaming (Twitch / YouTube)");
    auto *streamLayout = new QGridLayout(streamGroup);

    streamLayout->addWidget(new QLabel("Platform:"), 0, 0);
    platformCombo = new QComboBox();
    platformCombo->addItem("Twitch", "rtmp://live.twitch.tv/app/");
    platformCombo->addItem("YouTube", "rtmp://a.rtmp.youtube.com/live2/");
    platformCombo->addItem("Custom", "");
    streamLayout->addWidget(platformCombo, 0, 1, 1, 2);

    streamLayout->addWidget(new QLabel("RTMP URL:"), 1, 0);
    streamUrlEdit = new QLineEdit();
    streamUrlEdit->setPlaceholderText("rtmp://live.twitch.tv/app/");
    streamUrlEdit->setText("rtmp://live.twitch.tv/app/");
    streamLayout->addWidget(streamUrlEdit, 1, 1, 1, 2);

    streamLayout->addWidget(new QLabel("Stream Key:"), 2, 0);
    streamKeyEdit = new QLineEdit();
    streamKeyEdit->setPlaceholderText("Your stream key");
    streamKeyEdit->setEchoMode(QLineEdit::Password);
    streamLayout->addWidget(streamKeyEdit, 2, 1, 1, 2);

    streamLayout->addWidget(new QLabel("Resolution:"), 3, 0);
    resolutionCombo = new QComboBox();
    resolutionCombo->addItem("1080p (1920x1080)", QSize(1920, 1080));
    resolutionCombo->addItem("1440p (2560x1440)", QSize(2560, 1440));
    resolutionCombo->addItem("4K (3840x2160)", QSize(3840, 2160));
    resolutionCombo->setCurrentIndex(0);
    streamLayout->addWidget(resolutionCombo, 3, 1, 1, 2);

    streamLayout->addWidget(new QLabel("Bitrate (kbps):"), 4, 0);
    bitrateSpinBox = new QSpinBox();
    bitrateSpinBox->setRange(1000, 50000);
    bitrateSpinBox->setValue(8000);
    bitrateSpinBox->setSingleStep(1000);
    bitrateSpinBox->setSuffix(" kbps");
    streamLayout->addWidget(bitrateSpinBox, 4, 1, 1, 2);

    streamLayout->addWidget(new QLabel("FPS:"), 5, 0);
    fpsSpinBox = new QSpinBox();
    fpsSpinBox->setRange(1, 240);
    fpsSpinBox->setValue(FRAME_FPS);
    fpsSpinBox->setSingleStep(1);
    fpsSpinBox->setSuffix(" fps");
    streamLayout->addWidget(fpsSpinBox, 5, 1, 1, 2);

    streamEncodeButton = new QPushButton("Stream Encode");
    streamEncodeButton->setIcon(QIcon::fromTheme("network-transmit"));
    streamLayout->addWidget(streamEncodeButton, 6, 0, 1, 3);

    streamDecodeButton = new QPushButton("Stream Decode");
    streamDecodeButton->setIcon(QIcon::fromTheme("network-receive"));
    streamLayout->addWidget(streamDecodeButton, 7, 0, 1, 3);

    leftLayout->addWidget(streamGroup);

    // Right panel
    auto *rightPanel = new QWidget();
    auto *rightLayout = new QVBoxLayout(rightPanel);

    // Status group
    statusGroup = new QGroupBox("Status");
    auto *statusLayout = new QVBoxLayout(statusGroup);

    progressBar = new QProgressBar();
    progressBar->setRange(0, 100);
    statusLayout->addWidget(progressBar);

    progressLabel = new QLabel("Ready");
    statusLayout->addWidget(progressLabel);

    statusLabel = new QLabel("Status: Idle");
    statusLayout->addWidget(statusLabel);

    rightLayout->addWidget(statusGroup);

    // Preflight estimate group
    preflightGroup = new QGroupBox("Preflight Estimate");
    preflightGroup->setObjectName("preflightEstimateGroup");
    auto *preflightLayout = new QVBoxLayout(preflightGroup);
    auto *preflightStatusLayout = new QHBoxLayout();
    preflightStatusIcon = new QLabel();
    preflightStatusIcon->setFixedSize(20, 20);
    preflightStatusValue = new QLabel("Waiting for input");
    preflightStatusValue->setObjectName("preflightStatusValue");
    QFont statusFont = preflightStatusValue->font();
    statusFont.setBold(true);
    preflightStatusValue->setFont(statusFont);
    preflightStatusLayout->addWidget(preflightStatusIcon);
    preflightStatusLayout->addWidget(preflightStatusValue, 1);
    preflightLayout->addLayout(preflightStatusLayout);

    preflightProgress = new QProgressBar();
    preflightProgress->setTextVisible(false);
    preflightProgress->setMaximumHeight(
        preflightProgress->sizeHint().height());
    preflightProgress->hide();
    preflightLayout->addWidget(preflightProgress);

    auto *summaryForm = new QFormLayout();
    summaryForm->setFieldGrowthPolicy(
        QFormLayout::AllNonFixedFieldsGrow);
    preflightInputSizeValue = new QLabel("-");
    preflightReliabilityValue = new QLabel("-");
    preflightRepairValue = new QLabel("-");
    preflightLikelyOutputValue = new QLabel("-");
    preflightRangeValue = new QLabel("-");
    preflightAvailableDiskValue = new QLabel("-");
    preflightRequiredDiskValue = new QLabel("-");
    preflightMissingDiskValue = new QLabel("-");
    summaryForm->addRow("Input size:", preflightInputSizeValue);
    summaryForm->addRow("Reliability profile:",
                        preflightReliabilityValue);
    summaryForm->addRow("Repair percentage:",
                        preflightRepairValue);
    summaryForm->addRow("Estimated likely output:",
                        preflightLikelyOutputValue);
    summaryForm->addRow("Expected output range:",
                        preflightRangeValue);
    summaryForm->addRow("Available disk space:",
                        preflightAvailableDiskValue);
    summaryForm->addRow("Required disk space:",
                        preflightRequiredDiskValue);
    summaryForm->addRow("Missing space:",
                        preflightMissingDiskValue);
    preflightLayout->addLayout(summaryForm);

    preflightDetailsButton = new QToolButton();
    preflightDetailsButton->setText("Show details");
    preflightDetailsButton->setCheckable(true);
    preflightDetailsButton->setArrowType(Qt::RightArrow);
    preflightDetailsButton->setToolButtonStyle(
        Qt::ToolButtonTextBesideIcon);
    preflightLayout->addWidget(preflightDetailsButton);

    preflightDetailsWidget = new QWidget();
    auto *detailsForm = new QFormLayout(preflightDetailsWidget);
    detailsForm->setContentsMargins(0, 0, 0, 0);
    preflightSourcePacketsValue = new QLabel("-");
    preflightRepairPacketsValue = new QLabel("-");
    preflightTotalPacketsValue = new QLabel("-");
    preflightFramesValue = new QLabel("-");
    preflightVideoDurationValue = new QLabel("-");
    preflightSafetyMarginValue = new QLabel("-");
    preflightProbeFramesValue = new QLabel("-");
    preflightProbeDurationValue = new QLabel("-");
    preflightMethodValue = new QLabel("-");
    preflightHeaderValue = new QLabel("-");
    preflightFrameCapacityValue = new QLabel("-");
    preflightMethodValue->setWordWrap(true);
    detailsForm->addRow("Source packets:",
                        preflightSourcePacketsValue);
    detailsForm->addRow("Repair packets:",
                        preflightRepairPacketsValue);
    detailsForm->addRow("Total packets:",
                        preflightTotalPacketsValue);
    detailsForm->addRow("Estimated frames:",
                        preflightFramesValue);
    detailsForm->addRow("Estimated video duration:",
                        preflightVideoDurationValue);
    detailsForm->addRow("Safety margin:",
                        preflightSafetyMarginValue);
    detailsForm->addRow("Probe frame count:",
                        preflightProbeFramesValue);
    detailsForm->addRow("Probe duration:",
                        preflightProbeDurationValue);
    detailsForm->addRow("Estimation method:",
                        preflightMethodValue);
    detailsForm->addRow("Header bytes:",
                        preflightHeaderValue);
    detailsForm->addRow("Frame payload capacity:",
                        preflightFrameCapacityValue);
    preflightDetailsWidget->hide();
    preflightLayout->addWidget(preflightDetailsWidget);

    lowDiskOverrideCheckBox =
        new QCheckBox("Proceed despite insufficient disk space");
    lowDiskOverrideCheckBox->setObjectName(
        "lowDiskOverrideCheckBox");
    lowDiskOverrideCheckBox->hide();
    preflightLayout->addWidget(lowDiskOverrideCheckBox);
    rightLayout->addWidget(preflightGroup);

    // Logs group
    logsGroup = new QGroupBox("Logs");
    auto *logsLayout = new QVBoxLayout(logsGroup);

    logTextEdit = new QTextEdit();
    logTextEdit->setReadOnly(true);
    // logTextEdit->setMaximumBlockCount(1000); // Commented out - not available in Qt6
    logsLayout->addWidget(logTextEdit);

    clearLogsButton = new QPushButton("Clear Logs");
    logsLayout->addWidget(clearLogsButton);

    rightLayout->addWidget(logsGroup);

    // Add panels to splitter
    auto *leftScrollArea = new QScrollArea();
    leftScrollArea->setWidgetResizable(true);
    leftScrollArea->setFrameShape(QFrame::NoFrame);
    leftScrollArea->setWidget(leftPanel);
    mainSplitter->addWidget(leftScrollArea);
    mainSplitter->addWidget(rightPanel);
    mainSplitter->setSizes({600, 600});

    // Main application tabs
    mainTabs = new QTabWidget(centralWidget);
    mainTabs->addTab(mainSplitter, "Storage");

    videoSetPage = new QWidget();
    videoSetPage->setObjectName("videoSetPage");
    auto *videoSetLayout = new QVBoxLayout(videoSetPage);
    videoSetIntroLabel = new QLabel(
        "<b>Video Set / Large Files</b><br>Splits one file into independently "
        "verified videos using the existing encoder. Resilient remains the "
        "default; High Capacity is explicit opt-in. Filenames and playlist "
        "order are never used as identities. Upload/download stays manual.");
    videoSetIntroLabel->setObjectName("videoSetIntroLabel");
    videoSetIntroLabel->setWordWrap(true);
    videoSetLayout->addWidget(videoSetIntroLabel);

    const auto &videoSetValidation = video_set::kRealYoutubeValidation;
    videoSetValidationLabel = new QLabel(
        QString::fromUtf8(videoSetValidation.gui_statement.data(),
                          static_cast<int>(videoSetValidation.gui_statement.size())) +
        "<br>" +
        QString::fromUtf8(videoSetValidation.recovery_requirement.data(),
                          static_cast<int>(videoSetValidation.recovery_requirement.size())));
    videoSetValidationLabel->setObjectName("videoSetValidationLabel");
    videoSetValidationLabel->setWordWrap(true);
    videoSetLayout->addWidget(videoSetValidationLabel);

    auto *videoSetEncodeGroup = new QGroupBox(QT_TR_NOOP("Encode a Video Set"));
    auto *videoSetEncodeLayout = new QGridLayout(videoSetEncodeGroup);
    videoSetInputEdit = new QLineEdit();
    videoSetInputEdit->setPlaceholderText(QT_TR_NOOP("Source file"));
    auto *videoSetInputBrowse = new QPushButton(QT_TR_NOOP("File..."));
    videoSetOutputEdit = new QLineEdit();
    videoSetOutputEdit->setPlaceholderText(QT_TR_NOOP("Output root"));
    auto *videoSetOutputBrowse = new QPushButton(QT_TR_NOOP("Folder..."));
    videoSetProfileCombo = new QComboBox();
    videoSetProfileCombo->addItem(QT_TR_NOOP("Resilient (default)"), "resilient");
    videoSetProfileCombo->addItem(QT_TR_NOOP("High Capacity (opt-in, 6/6 exact)"), "high-capacity");
    videoSetProfileCombo->addItem(QT_TR_NOOP("Balanced"), "balanced");
    videoSetProfileCombo->addItem(QT_TR_NOOP("Durable"), "durable");
    videoSetTargetSpin = new QSpinBox();
    videoSetTargetSpin->setRange(1, 86400);
    videoSetTargetSpin->setValue(600);
    videoSetTargetSpin->setSuffix(" s");
    videoSetMaximumSizeSpin = new QSpinBox();
    videoSetMaximumSizeSpin->setRange(0, 1024 * 1024);
    videoSetMaximumSizeSpin->setValue(1500);
    videoSetMaximumSizeSpin->setSuffix(" MiB (0 disables)");
    videoSetReserveSpin = new QDoubleSpinBox();
    videoSetReserveSpin->setRange(0.0, 99.0);
    videoSetReserveSpin->setValue(10.0);
    videoSetReserveSpin->setSuffix("%");
    videoSetPlanButton = new QPushButton(QT_TR_NOOP("Plan"));
    videoSetEncodeButton = new QPushButton(QT_TR_NOOP("Encode Set"));
    videoSetResumeButton = new QPushButton(QT_TR_NOOP("Resume Encode"));
    videoSetCancelButton = new QPushButton(QT_TR_NOOP("Cancel"));
    videoSetCancelButton->setEnabled(false);
    videoSetEncodeLayout->addWidget(new QLabel(QT_TR_NOOP("Source:")), 0, 0);
    videoSetEncodeLayout->addWidget(videoSetInputEdit, 0, 1);
    videoSetEncodeLayout->addWidget(videoSetInputBrowse, 0, 2);
    videoSetEncodeLayout->addWidget(new QLabel(QT_TR_NOOP("Output root:")), 1, 0);
    videoSetEncodeLayout->addWidget(videoSetOutputEdit, 1, 1);
    videoSetEncodeLayout->addWidget(videoSetOutputBrowse, 1, 2);
    videoSetEncodeLayout->addWidget(new QLabel(QT_TR_NOOP("Profile:")), 2, 0);
    videoSetEncodeLayout->addWidget(videoSetProfileCombo, 2, 1, 1, 2);
    videoSetEncodeLayout->addWidget(new QLabel(QT_TR_NOOP("Target duration:")), 3, 0);
    videoSetEncodeLayout->addWidget(videoSetTargetSpin, 3, 1);
    videoSetEncodeLayout->addWidget(new QLabel(QT_TR_NOOP("Maximum actual size:")), 4, 0);
    videoSetEncodeLayout->addWidget(videoSetMaximumSizeSpin, 4, 1);
    videoSetEncodeLayout->addWidget(new QLabel(QT_TR_NOOP("Safety reserve:")), 5, 0);
    videoSetEncodeLayout->addWidget(videoSetReserveSpin, 5, 1);
    auto *videoSetButtons = new QHBoxLayout();
    videoSetButtons->addWidget(videoSetPlanButton);
    videoSetButtons->addWidget(videoSetEncodeButton);
    videoSetButtons->addWidget(videoSetResumeButton);
    videoSetButtons->addWidget(videoSetCancelButton);
    videoSetEncodeLayout->addLayout(videoSetButtons, 6, 0, 1, 3);
    videoSetLayout->addWidget(videoSetEncodeGroup);

    videoSetPlanTable = new QTableWidget(0, 6);
    videoSetPlanTable->setHorizontalHeaderLabels(
        {QT_TR_NOOP("Part"), QT_TR_NOOP("Offset"), QT_TR_NOOP("Chunk bytes"), QT_TR_NOOP("Frames"), QT_TR_NOOP("Duration"), QT_TR_NOOP("State")});
    videoSetPlanTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    videoSetLayout->addWidget(videoSetPlanTable);
    videoSetProgress = new QProgressBar();
    videoSetProgress->setRange(0, 100);
    videoSetProgress->setValue(0);
    videoSetProgress->setFormat("Video Set idle");
    // Retranslated only while the idle text is shown; see retranslateUserInterface.
    videoSetProgress->setProperty("idleFormat", true);
    videoSetLayout->addWidget(videoSetProgress);

    auto *videoSetRecoveryGroup = new QGroupBox(QT_TR_NOOP("Inspect / Recover returned videos"));
    auto *videoSetRecoveryLayout = new QGridLayout(videoSetRecoveryGroup);
    videoSetRecoveryInputEdit = new QLineEdit();
    videoSetRecoveryInputEdit->setPlaceholderText(QT_TR_NOOP("Manifest, video, or mixed returned folder"));
    auto *videoSetRecoveryBrowse = new QPushButton(QT_TR_NOOP("Choose..."));
    videoSetRecoveryOutputEdit = new QLineEdit();
    videoSetRecoveryOutputEdit->setPlaceholderText(QT_TR_NOOP("Recovered output folder"));
    auto *videoSetRecoveryOutputBrowse = new QPushButton(QT_TR_NOOP("Folder..."));
    videoSetScanButton = new QPushButton(QT_TR_NOOP("Detect Sets / Scan"));
    videoSetRecoverButton = new QPushButton(QT_TR_NOOP("Recover"));
    videoSetRecoverResumeButton = new QPushButton(QT_TR_NOOP("Resume Recovery"));
    videoSetRecoveryLayout->addWidget(new QLabel(QT_TR_NOOP("Input:")), 0, 0);
    videoSetRecoveryLayout->addWidget(videoSetRecoveryInputEdit, 0, 1);
    videoSetRecoveryLayout->addWidget(videoSetRecoveryBrowse, 0, 2);
    videoSetRecoveryLayout->addWidget(new QLabel(QT_TR_NOOP("Output:")), 1, 0);
    videoSetRecoveryLayout->addWidget(videoSetRecoveryOutputEdit, 1, 1);
    videoSetRecoveryLayout->addWidget(videoSetRecoveryOutputBrowse, 1, 2);
    videoSetRecoveryLayout->addWidget(videoSetScanButton, 2, 0);
    videoSetRecoveryLayout->addWidget(videoSetRecoverButton, 2, 1);
    videoSetRecoveryLayout->addWidget(videoSetRecoverResumeButton, 2, 2);
    videoSetLayout->addWidget(videoSetRecoveryGroup);
    videoSetLog = new QTextEdit();
    videoSetLog->setReadOnly(true);
    videoSetLayout->addWidget(videoSetLog);
    mainTabs->addTab(videoSetPage, "Video Set Assistant");

    videoSetProcess = new QProcess(this);
    videoSetProcess->setProcessChannelMode(QProcess::SeparateChannels);
    connect(videoSetProcess, &QProcess::readyReadStandardOutput, this, [this]() {
        const QString text = QString::fromUtf8(videoSetProcess->readAllStandardOutput());
        videoSetLog->moveCursor(QTextCursor::End);
        videoSetLog->insertPlainText(text);
        handleVideoSetOutput(text);
        const QRegularExpression expression(
            R"(P(\d+): offset=(\d+) bytes=(\d+) frames=(\d+) duration=([0-9.]+)s)");
        auto matches = expression.globalMatch(text);
        while (matches.hasNext()) {
            const auto match = matches.next();
            const int row = videoSetPlanTable->rowCount();
            videoSetPlanTable->insertRow(row);
            for (int column = 0; column < 5; ++column)
                videoSetPlanTable->setItem(
                    row, column, new QTableWidgetItem(match.captured(column + 1)));
            videoSetPlanTable->setItem(row, 5, new QTableWidgetItem("Planned"));
        }
    });
    connect(videoSetProcess, &QProcess::readyReadStandardError, this, [this]() {
        handleVideoSetProgressOutput(videoSetProcess->readAllStandardError());
    });
    connect(videoSetProcess,
            QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](const int code, QProcess::ExitStatus) {
                const QString remainingOutput = QString::fromUtf8(
                    videoSetProcess->readAllStandardOutput());
                if (!remainingOutput.isEmpty()) {
                    videoSetLog->moveCursor(QTextCursor::End);
                    videoSetLog->insertPlainText(remainingOutput);
                    handleVideoSetOutput(remainingOutput);
                }
                const auto remainingProgress = videoSetProcess->readAllStandardError();
                if (!remainingProgress.isEmpty())
                    handleVideoSetProgressOutput(remainingProgress);
                videoSetCancelButton->setEnabled(false);
                videoSetPlanButton->setEnabled(true);
                videoSetEncodeButton->setEnabled(true);
                videoSetResumeButton->setEnabled(true);
                videoSetScanButton->setEnabled(true);
                videoSetRecoverButton->setEnabled(true);
                videoSetRecoverResumeButton->setEnabled(true);
                videoSetProgress->setRange(0, 100);
                videoSetProgress->setValue(code == 0 ? 100 : 0);
                videoSetProgress->setProperty("idleFormat", false);
                videoSetProgress->setFormat(
                    code == 0 ? tr("Video Set operation complete") :
                                tr("Video Set operation stopped"));
                videoSetLog->append(code == 0 ? "Completed." :
                    QString("Stopped with exit code %1.").arg(code));
                handleVideoSetFinished(code, videoSetProcess->exitStatus());
            });
    connect(videoSetProcess, &QProcess::errorOccurred,
            this, [this](const QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return;
        videoSetCancelButton->setEnabled(false);
        videoSetPlanButton->setEnabled(true);
        videoSetEncodeButton->setEnabled(true);
        videoSetResumeButton->setEnabled(true);
        videoSetScanButton->setEnabled(true);
        videoSetRecoverButton->setEnabled(true);
        videoSetRecoverResumeButton->setEnabled(true);
        videoSetAssistantCancelButton->setEnabled(false);
        videoSetAssistantScanButton->setEnabled(true);
        videoSetLog->append(
            "The Reliquary backend could not be started: " +
            videoSetProcess->errorString());
        if (videoSetAssistantOperation) {
            const auto id = videoSetOperationProgress.view().operation_id;
            (void) videoSetOperationProgress.fail(
                id, QDateTime::currentMSecsSinceEpoch(), -1,
                "The Reliquary backend could not be started.",
                "Keep the media_storage executable beside the GUI, then retry.");
            videoSetWorkflow.fail(
                "The Reliquary backend could not be started.",
                "Keep the media_storage executable beside the GUI, then retry.");
            updateVideoSetAssistant();
            renderVideoSetActivity();
        }
    });
    const auto launchVideoSet = [this](QStringList arguments) {
        if (videoSetProcess->state() != QProcess::NotRunning) return;
        videoSetAssistantOperation = false;
        videoSetActiveCommand = arguments.value(0);
        videoSetProcessBuffer.clear();
        videoSetCancelRequested = false;
        videoSetLog->clear();
        videoSetPlanTable->setRowCount(0);
        videoSetProgress->setRange(0, 0);
        videoSetProgress->setProperty("idleFormat", false);
        videoSetProgress->setFormat(tr("Planning / hashing / encode-decode verification..."));
        videoSetCancelButton->setEnabled(true);
        videoSetPlanButton->setEnabled(false);
        videoSetEncodeButton->setEnabled(false);
        videoSetResumeButton->setEnabled(false);
        videoSetScanButton->setEnabled(false);
        videoSetRecoverButton->setEnabled(false);
        videoSetRecoverResumeButton->setEnabled(false);
#ifdef Q_OS_WIN
        const QString executable = QCoreApplication::applicationDirPath() + "/media_storage.exe";
#else
        const QString executable = QCoreApplication::applicationDirPath() + "/media_storage";
#endif
        videoSetProcess->start(executable, arguments);
    };
    const auto encodeArguments = [this](const QString &command) {
        return QStringList{command, videoSetInputEdit->text(), videoSetOutputEdit->text(),
            "--reliability-profile", videoSetProfileCombo->currentData().toString(),
            "--target-duration-seconds", QString::number(videoSetTargetSpin->value()),
            "--max-video-size-mib", QString::number(videoSetMaximumSizeSpin->value()),
            "--reserve-percent", QString::number(videoSetReserveSpin->value())};
    };
    connect(videoSetPlanButton, &QPushButton::clicked, this,
        [launchVideoSet, encodeArguments]() { launchVideoSet(encodeArguments("set-plan")); });
    connect(videoSetEncodeButton, &QPushButton::clicked, this,
        [launchVideoSet, encodeArguments]() { launchVideoSet(encodeArguments("set-encode")); });
    connect(videoSetResumeButton, &QPushButton::clicked, this,
        [launchVideoSet, encodeArguments]() {
            auto args = encodeArguments("set-encode"); args << "--resume"; launchVideoSet(args);
        });
    connect(videoSetScanButton, &QPushButton::clicked, this, [this, launchVideoSet]() {
        launchVideoSet({"set-inspect", videoSetRecoveryInputEdit->text()});
    });
    connect(videoSetRecoverButton, &QPushButton::clicked, this, [this, launchVideoSet]() {
        launchVideoSet({"set-recover", videoSetRecoveryInputEdit->text(),
                        videoSetRecoveryOutputEdit->text()});
    });
    connect(videoSetRecoverResumeButton, &QPushButton::clicked, this, [this, launchVideoSet]() {
        launchVideoSet({"set-recover", videoSetRecoveryInputEdit->text(),
                        videoSetRecoveryOutputEdit->text(), "--resume"});
    });
    connect(videoSetCancelButton, &QPushButton::clicked, this, [this]() {
        if (!videoSetProcess ||
            videoSetProcess->state() == QProcess::NotRunning) return;
        if (QMessageBox::question(
                this, "Pause Video Set operation",
                "Stop the current operation safely? Completed verified parts "
                "will be kept so you can continue later.",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No) != QMessageBox::Yes) return;
        videoSetCancelRequested = true;
        videoSetProcess->terminate();
        QTimer::singleShot(3000, videoSetProcess, [this]() {
            if (videoSetProcess &&
                videoSetProcess->state() != QProcess::NotRunning)
                videoSetProcess->kill();
        });
    });
    connect(videoSetInputBrowse, &QPushButton::clicked, this, [this]() {
        const auto file = QFileDialog::getOpenFileName(this, tr("Select Video Set source"));
        if (!file.isEmpty()) videoSetInputEdit->setText(file);
    });
    connect(videoSetOutputBrowse, &QPushButton::clicked, this, [this]() {
        const auto folder = QFileDialog::getExistingDirectory(this, tr("Select Video Set output root"));
        if (!folder.isEmpty()) videoSetOutputEdit->setText(folder);
    });
    connect(videoSetRecoveryBrowse, &QPushButton::clicked, this, [this]() {
        const auto folder = QFileDialog::getExistingDirectory(this, tr("Select returned video folder"));
        if (!folder.isEmpty()) videoSetRecoveryInputEdit->setText(folder);
    });
    connect(videoSetRecoveryOutputBrowse, &QPushButton::clicked, this, [this]() {
        const auto folder = QFileDialog::getExistingDirectory(this, tr("Select recovery output folder"));
        if (!folder.isEmpty()) videoSetRecoveryOutputEdit->setText(folder);
    });

    setupVideoSetAssistant(videoSetEncodeGroup, videoSetRecoveryGroup);

    if (auto *assistantRoot = qobject_cast<QVBoxLayout *>(
            videoSetPage->layout()))
        assistantRoot->removeWidget(videoSetClassicToolsGroup);
    auto *classicContent = new QWidget();
    classicContent->setObjectName("classicToolsContent");
    auto *classicPageLayout = new QVBoxLayout(classicContent);
    classicPageLayout->setContentsMargins(24, 20, 24, 24);
    classicPageLayout->setSpacing(14);
    auto *classicHeading = new QLabel("Advanced / Classic Video Set Tools");
    classicHeading->setObjectName("classicToolsPageHeading");
    classicHeading->setProperty("pageTitle", true);
    classicHeading->setProperty("i18nSource",
                                "Advanced / Classic Video Set Tools");
    auto *classicDescription = new QLabel(
        "Low-level tools for creating, inspecting and recovering Video Sets.");
    classicDescription->setObjectName("classicToolsPageDescription");
    classicDescription->setProperty("muted", true);
    classicDescription->setProperty("i18nSource",
        "Low-level tools for creating, inspecting and recovering Video Sets.");
    classicDescription->setWordWrap(true);
    classicPageLayout->addWidget(classicHeading);
    classicPageLayout->addWidget(classicDescription);
    videoSetClassicToolsGroup->setCheckable(false);
    videoSetClassicToolsGroup->setTitle(QStringLiteral("Classic Video Set Tools"));
    videoSetClassicToolsGroup->setProperty("vsxRole", "section");
    videoSetClassicToolsGroup->setVisible(true);
    videoSetPlanTable->setVisible(true);
    videoSetProgress->setVisible(true);
    videoSetEncodeGroup->setVisible(true);
    videoSetRecoveryGroup->setVisible(true);
    videoSetPlanTable->setObjectName("classicVideoSetPlanTable");
    configureWideTable(videoSetPlanTable, 190);
    videoSetPlanTable->horizontalHeader()->setSectionResizeMode(
        0, QHeaderView::ResizeToContents);
    videoSetPlanTable->horizontalHeader()->setSectionResizeMode(
        5, QHeaderView::Stretch);
    classicPageLayout->addWidget(videoSetClassicToolsGroup);
    classicPageLayout->addStretch();
    classicToolsPage = scrollPage(classicContent, "classicToolsPage", true);
    mainTabs->addTab(classicToolsPage, "Classic Video Set Tools");

    auto *testLabContent = new QWidget();
    testLabContent->setObjectName("testLabContent");
    auto *testLabLayout = new QVBoxLayout(testLabContent);
    testLabLayout->setContentsMargins(24, 20, 24, 24);
    testLabLayout->setSpacing(14);
    auto *testLabHeading = new QLabel("Advanced / YouTube Test Lab");
    testLabHeading->setObjectName("testLabPageHeading");
    testLabHeading->setProperty("pageTitle", true);
    testLabHeading->setProperty("i18nSource",
        "Advanced / YouTube Test Lab");
    auto *testLabDescription = new QLabel(
        "Technical tools, experiments and low-level controls.");
    testLabDescription->setObjectName("testLabPageDescription");
    testLabDescription->setProperty("muted", true);
    testLabDescription->setProperty("i18nSource",
        "Technical tools, experiments and low-level controls.");
    testLabLayout->addWidget(testLabHeading);
    testLabLayout->addWidget(testLabDescription);
    auto *testLabNotice = new QLabel(
        QT_TR_NOOP("<b>YouTube Test Lab</b><br>"
        "Creates Resilient test videos for a manual Private/Unlisted "
        "YouTube roundtrip. It never signs in, uploads, or downloads. "
        "Upload candidates contain at least 60 real data frames and "
        "2.0 seconds at 30 FPS; no blank or repeated filler frames are "
        "used. Small requested payloads are extended deterministically. "
        "Local simulation is fast feedback only and is <b>not</b> a "
        "guaranteed copy of YouTube processing."));
    testLabNotice->setWordWrap(true);
    testLabLayout->addWidget(testLabNotice);

    auto *testLabGenerateGroup =
        new QGroupBox(QT_TR_NOOP("A. Generate Test Suite"));
    testLabGenerateGroup->setObjectName("testLabGenerateSection");
    testLabGenerateGroup->setProperty("vsxRole", "section");
    auto *testLabGenerateLayout =
        new QGridLayout(testLabGenerateGroup);
    testLabPresetCombo = new QComboBox();
    testLabPresetCombo->addItems({QT_TR_NOOP("Quick Test"), QT_TR_NOOP("Full Matrix")});
    testLabOutputEdit = new QLineEdit();
    testLabOutputEdit->setPlaceholderText(
        QT_TR_NOOP("Suite parent output directory"));
    auto *testLabOutputBrowse = new QPushButton(QT_TR_NOOP("Browse..."));
    testLabEstimateLabel = new QLabel(
        QT_TR_NOOP("Quick: 6 cases (requested 64 KiB random, 5/20/50%, "
        "1080p + 4K). Effective payload and disk estimates include "
        "the 2-second / 60-frame minimum."));
    testLabEstimateLabel->setWordWrap(true);
    testLabGenerateButton = new QPushButton(QT_TR_NOOP("Generate"));
    testLabResumeButton = new QPushButton(QT_TR_NOOP("Resume Incomplete"));
    testLabGenerateLayout->addWidget(new QLabel(QT_TR_NOOP("Preset:")), 0, 0);
    testLabGenerateLayout->addWidget(testLabPresetCombo, 0, 1, 1, 2);
    testLabGenerateLayout->addWidget(new QLabel(QT_TR_NOOP("Output:")), 1, 0);
    testLabGenerateLayout->addWidget(testLabOutputEdit, 1, 1);
    testLabGenerateLayout->addWidget(testLabOutputBrowse, 1, 2);
    testLabGenerateLayout->addWidget(testLabEstimateLabel, 2, 0, 1, 3);
    testLabGenerateLayout->addWidget(testLabGenerateButton, 3, 1);
    testLabGenerateLayout->addWidget(testLabResumeButton, 3, 2);
    testLabLayout->addWidget(testLabGenerateGroup);

    auto *testLabRoundtripGroup =
        new QGroupBox(QT_TR_NOOP("B. Local Simulation / C. Real YouTube Analysis"));
    testLabRoundtripGroup->setObjectName("testLabAnalysisSection");
    testLabRoundtripGroup->setProperty("vsxRole", "section");
    auto *testLabRoundtripLayout =
        new QGridLayout(testLabRoundtripGroup);
    testLabManifestEdit = new QLineEdit();
    testLabManifestEdit->setPlaceholderText("manifest.json");
    auto *testLabManifestBrowse = new QPushButton(QT_TR_NOOP("Manifest..."));
    testLabSimulationCombo = new QComboBox();
    for (const auto &profile :
         youtube_test_lab::simulation_profiles())
        testLabSimulationCombo->addItem(
            QString::fromStdString(profile.name));
    testLabVideoEdit = new QLineEdit();
    testLabVideoEdit->setPlaceholderText(
        QT_TR_NOOP("Downloaded YouTube video"));
    auto *testLabVideoBrowse = new QPushButton(QT_TR_NOOP("Video..."));
    testLabCaseEdit = new QLineEdit();
    testLabCaseEdit->setPlaceholderText(
        QT_TR_NOOP("Optional case ID; filename auto-detection is attempted"));
    testLabFolderEdit = new QLineEdit();
    testLabFolderEdit->setPlaceholderText(
        QT_TR_NOOP("Folder containing downloaded YouTube videos"));
    auto *testLabFolderBrowse = new QPushButton(QT_TR_NOOP("Folder..."));
    testLabMappingsEdit = new QLineEdit();
    testLabMappingsEdit->setPlaceholderText(
        QT_TR_NOOP("Optional corrections: filename.webm=yt001;other.mp4=yt002"));
    testLabSessionLabelEdit = new QLineEdit();
    testLabSessionLabelEdit->setPlaceholderText(
        QT_TR_NOOP("Initial upload, 24-hour retest, 7-day retest..."));
    testLabActiveSessionLabel = new QLabel(QT_TR_NOOP("Active analysis session: -"));
    testLabNewSessionButton = new QPushButton(QT_TR_NOOP("New Session"));
    testLabRecordNewCheck =
        new QCheckBox(QT_TR_NOOP("Record as new timed observation"));
    testLabDuplicateWarning = new QLabel();
    testLabDuplicateWarning->setWordWrap(true);
    testLabDuplicateWarning->setStyleSheet(
        "color: #b06000; font-weight: bold;");
    testLabSimulateButton = new QPushButton(QT_TR_NOOP("Run Local Simulation"));
    testLabAnalyzeButton = new QPushButton(QT_TR_NOOP("Analyze Single Video"));
    testLabPreviewFolderButton = new QPushButton(QT_TR_NOOP("Preview Folder Mapping"));
    testLabAnalyzeFolderButton = new QPushButton(QT_TR_NOOP("Analyze Folder"));
    testLabDeduplicateButton = new QPushButton(QT_TR_NOOP("Deduplicate Results"));
    testLabReportButton = new QPushButton(QT_TR_NOOP("Refresh Reports"));
    testLabCancelButton = new QPushButton(QT_TR_NOOP("Cancel"));
    testLabCancelButton->setEnabled(false);
    testLabProgress = new QProgressBar();
    testLabProgress->setRange(0, 100);
    testLabRoundtripLayout->addWidget(new QLabel(QT_TR_NOOP("Manifest:")), 0, 0);
    testLabRoundtripLayout->addWidget(testLabManifestEdit, 0, 1);
    testLabRoundtripLayout->addWidget(testLabManifestBrowse, 0, 2);
    auto *simulationOnlyLabel = new QLabel(
        QT_TR_NOOP("Simulation profile (used only by Run Local Simulation):"));
    simulationOnlyLabel->setWordWrap(true);
    testLabRoundtripLayout->addWidget(simulationOnlyLabel, 1, 0);
    testLabRoundtripLayout->addWidget(testLabSimulationCombo, 1, 1, 1, 2);
    testLabRoundtripLayout->addWidget(testLabSimulateButton, 2, 1, 1, 2);
    testLabRoundtripLayout->addWidget(
        new QLabel(QT_TR_NOOP("<b>Real YouTube analysis</b>")), 3, 0, 1, 3);
    testLabRoundtripLayout->addWidget(new QLabel(QT_TR_NOOP("Returned video:")), 4, 0);
    testLabRoundtripLayout->addWidget(testLabVideoEdit, 4, 1);
    testLabRoundtripLayout->addWidget(testLabVideoBrowse, 4, 2);
    testLabRoundtripLayout->addWidget(new QLabel(QT_TR_NOOP("Case:")), 5, 0);
    testLabRoundtripLayout->addWidget(testLabCaseEdit, 5, 1, 1, 2);
    testLabRoundtripLayout->addWidget(new QLabel(QT_TR_NOOP("Folder:")), 6, 0);
    testLabRoundtripLayout->addWidget(testLabFolderEdit, 6, 1);
    testLabRoundtripLayout->addWidget(testLabFolderBrowse, 6, 2);
    testLabRoundtripLayout->addWidget(new QLabel(QT_TR_NOOP("Mapping:")), 7, 0);
    testLabRoundtripLayout->addWidget(testLabMappingsEdit, 7, 1, 1, 2);
    testLabRoundtripLayout->addWidget(new QLabel(QT_TR_NOOP("Session label:")), 8, 0);
    testLabRoundtripLayout->addWidget(testLabSessionLabelEdit, 8, 1);
    testLabRoundtripLayout->addWidget(testLabNewSessionButton, 8, 2);
    testLabRoundtripLayout->addWidget(testLabActiveSessionLabel, 9, 0, 1, 2);
    testLabRoundtripLayout->addWidget(testLabRecordNewCheck, 9, 2);
    testLabRoundtripLayout->addWidget(testLabAnalyzeButton, 10, 0);
    testLabRoundtripLayout->addWidget(testLabPreviewFolderButton, 10, 1);
    testLabRoundtripLayout->addWidget(testLabAnalyzeFolderButton, 10, 2);
    testLabRoundtripLayout->addWidget(testLabDuplicateWarning, 11, 0, 1, 3);
    testLabRoundtripLayout->addWidget(testLabDeduplicateButton, 12, 0);
    testLabRoundtripLayout->addWidget(testLabReportButton, 12, 1);
    testLabRoundtripLayout->addWidget(testLabCancelButton, 12, 2);
    testLabRoundtripLayout->addWidget(testLabProgress, 13, 0, 1, 3);
    testLabLayout->addWidget(testLabRoundtripGroup);

    testLabBatchPreview = new QTableWidget(0, 8);
    testLabBatchPreview->setHorizontalHeaderLabels({
        QT_TR_NOOP("Filename"), QT_TR_NOOP("Detected case"), QT_TR_NOOP("Resolution"), QT_TR_NOOP("Codec"),
        QT_TR_NOOP("Size"), QT_TR_NOOP("Status"), QT_TR_NOOP("Duplicate"), QT_TR_NOOP("User mapping")});
    testLabBatchPreview->horizontalHeader()->setSectionResizeMode(
        QHeaderView::ResizeToContents);
    configureWideTable(testLabBatchPreview, 190);
    testLabBatchPreview->horizontalHeader()->setSectionResizeMode(
        7, QHeaderView::Stretch);
    testLabLayout->addWidget(new QLabel(QT_TR_NOOP("<b>Batch mapping preview</b>")));
    testLabLayout->addWidget(testLabBatchPreview);

    auto *testLabInstructions = new QLabel(
        QT_TR_NOOP("<b>Manual YouTube steps:</b> upload only candidates marked "
        "<i>Ready for YouTube - 60+ frames, 2.0+ seconds, local "
        "SHA-256 passed</i>, choose Private or Unlisted, wait for processing, download "
        "your own video, then import it here. Fast Local is not designed "
        "for lossy YouTube processing."));
    testLabInstructions->setWordWrap(true);
    testLabLayout->addWidget(testLabInstructions);

    testLabResults = new QTableWidget(0, 15);
    testLabResults->setHorizontalHeaderLabels({
        QT_TR_NOOP("Case"), QT_TR_NOOP("Resolution"), QT_TR_NOOP("Reliability"), QT_TR_NOOP("Requested"),
        QT_TR_NOOP("Effective"), QT_TR_NOOP("Minimum"), QT_TR_NOOP("Expected"), QT_TR_NOOP("Candidate frames"),
        QT_TR_NOOP("Candidate duration"), QT_TR_NOOP("YouTube ready"), QT_TR_NOOP("Validation"),
        QT_TR_NOOP("Upload"), QT_TR_NOOP("Returned"), QT_TR_NOOP("Packets"), QT_TR_NOOP("SHA-256 / Status")});
    testLabResults->horizontalHeader()->setSectionResizeMode(
        QHeaderView::ResizeToContents);
    configureWideTable(testLabResults, 240);
    testLabResults->horizontalHeader()->setSectionResizeMode(
        14, QHeaderView::Stretch);
    testLabLayout->addWidget(testLabResults);
    const QList<QWidget *> testLabControls{
        testLabPresetCombo, testLabOutputEdit, testLabOutputBrowse,
        testLabGenerateButton, testLabResumeButton, testLabManifestEdit,
        testLabManifestBrowse, testLabSimulationCombo,
        testLabSimulateButton, testLabVideoEdit, testLabVideoBrowse,
        testLabCaseEdit, testLabFolderEdit, testLabFolderBrowse,
        testLabMappingsEdit, testLabSessionLabelEdit,
        testLabNewSessionButton, testLabRecordNewCheck,
        testLabAnalyzeButton, testLabPreviewFolderButton,
        testLabAnalyzeFolderButton, testLabDeduplicateButton,
        testLabReportButton, testLabCancelButton};
    for (auto *control : testLabControls) configureAdvancedControl(control);
    testLabPage = scrollPage(testLabContent, "testLabPage", true);
    mainTabs->addTab(testLabPage, "YouTube Test Lab");

    auto *capacityContent = new QWidget();
    capacityContent->setObjectName("capacityLabContent");
    auto *capacityLayout = new QVBoxLayout(capacityContent);
    capacityLayout->setContentsMargins(24, 20, 24, 24);
    auto *capacityHeading = new QLabel(QT_TR_NOOP("Advanced / Capacity Lab"));
    capacityHeading->setObjectName("capacityLabPageHeading");
    capacityHeading->setProperty("pageTitle", true);
    capacityHeading->setProperty("i18nSource", "Advanced / Capacity Lab");
    auto *capacityDescription = new QLabel(
        QT_TR_NOOP("Technical tools, experiments and low-level controls."));
    capacityDescription->setObjectName("capacityLabPageDescription");
    capacityDescription->setProperty("muted", true);
    capacityDescription->setProperty("i18nSource",
        "Technical tools, experiments and low-level controls.");
    capacityLayout->addWidget(capacityHeading);
    capacityLayout->addWidget(capacityDescription);
    auto *capacityNotice = new QLabel(
        QT_TR_NOOP("<b>YouTube Capacity Lab (experimental)</b><br>"
        "Searches 4x4/6x6/8x8 geometry, 1/2-bit modulation, signal "
        "strength and repair levels behind local lossless and H.264 "
        "gates. These controls never change the normal Create profile. "
        "Shortlisted videos still require a manual real "
        "YouTube roundtrip before they can be considered proven."));
    capacityNotice->setWordWrap(true);
    capacityLayout->addWidget(capacityNotice);
    auto *capacityControls =
        new QGroupBox(QT_TR_NOOP("Experiment controls"));
    capacityControls->setObjectName("capacityExperimentSection");
    capacityControls->setProperty("vsxRole", "section");
    auto *capacityControlsLayout = new QVBoxLayout(capacityControls);
    auto *capacityPaths = new QGridLayout();
    capacityPresetCombo = new QComboBox();
    capacityPresetCombo->addItems(
        {QT_TR_NOOP("Smoke"), QT_TR_NOOP("Staged Sweep"), QT_TR_NOOP("YouTube Boundary 1080p"),
         QT_TR_NOOP("YouTube 1-bit Verification"), QT_TR_NOOP("1-bit Stress Validation"),
         QT_TR_NOOP("Custom")});
    capacityOutputEdit = new QLineEdit();
    capacityOutputEdit->setPlaceholderText(
        QT_TR_NOOP("Experiment parent output directory"));
    auto *capacityOutputBrowse = new QPushButton(QT_TR_NOOP("Browse..."));
    capacityManifestEdit = new QLineEdit();
    capacityManifestEdit->setPlaceholderText(
        QT_TR_NOOP("Capacity manifest.json"));
    auto *capacityManifestBrowse = new QPushButton(QT_TR_NOOP("Manifest..."));
    capacitySourceManifestEdit = new QLineEdit();
    capacitySourceManifestEdit->setPlaceholderText(
        QT_TR_NOOP("Required source Boundary or verified 1-bit manifest.json"));
    auto *capacitySourceBrowse =
        new QPushButton(QT_TR_NOOP("Select Source Evidence Manifest"));
    capacityBlocksEdit = new QLineEdit("8,6,4");
    capacityBitsEdit = new QLineEdit("1,2");
    capacitySignalsEdit = new QLineEdit("0.75,1.0,1.25,1.5");
    capacityRepairsEdit = new QLineEdit("0,1,2,5");
    capacityResolutionCombo = new QComboBox();
    capacityResolutionCombo->addItems(
        {"1080p", "2160p", "1080p,2160p"});
    capacitySimulationCombo = new QComboBox();
    capacitySimulationCombo->addItems(
        {"h264-medium", "h264-light", "h264-heavy"});
    capacityMaximumCasesSpin = new QSpinBox();
    capacityMaximumCasesSpin->setRange(1, 192);
    capacityMaximumCasesSpin->setValue(64);
    capacityMaximumDiskSpin = new QDoubleSpinBox();
    capacityMaximumDiskSpin->setRange(0.5, 1024.0);
    capacityMaximumDiskSpin->setDecimals(1);
    capacityMaximumDiskSpin->setValue(20.0);
    capacityMaximumDiskSpin->setSuffix(" GiB");
    capacityShortlistSpin = new QSpinBox();
    capacityShortlistSpin->setRange(1, 12);
    capacityShortlistSpin->setValue(8);
    capacityEstimateOnlyCheck =
        new QCheckBox(QT_TR_NOOP("Estimate only (write no videos)"));
    capacityIncludeSimulationFailuresCheck =
        new QCheckBox(
            QT_TR_NOOP("Include simulation failures in boundary test"));
    capacityEstimateLabel = new QLabel(
        QT_TR_NOOP("Smoke: 12 local cases. Staged: 24 geometry/modulation cases, "
        "then at most 4 repair families and 3 resolution/profile "
        "finalists. The raw 192-case matrix is never the default."));
    capacityEstimateLabel->setWordWrap(true);
    capacityEstimateButton = new QPushButton(QT_TR_NOOP("Estimate"));
    capacityStartButton = new QPushButton(QT_TR_NOOP("Start"));
    capacityResumeButton = new QPushButton(QT_TR_NOOP("Resume"));
    capacityCancelButton = new QPushButton(QT_TR_NOOP("Cancel"));
    capacityCancelButton->setEnabled(false);
    capacityPaths->addWidget(new QLabel(QT_TR_NOOP("Output:")), 0, 0);
    capacityPaths->addWidget(capacityOutputEdit, 0, 1);
    capacityPaths->addWidget(capacityOutputBrowse, 0, 2);
    capacityPaths->addWidget(new QLabel(QT_TR_NOOP("Manifest:")), 1, 0);
    capacityPaths->addWidget(capacityManifestEdit, 1, 1);
    capacityPaths->addWidget(capacityManifestBrowse, 1, 2);
    capacityPaths->addWidget(new QLabel(QT_TR_NOOP("Source Boundary Manifest:")), 2, 0);
    capacityPaths->addWidget(capacitySourceManifestEdit, 2, 1);
    capacityPaths->addWidget(capacitySourceBrowse, 2, 2);
    capacityPaths->setColumnStretch(1, 1);
    capacityControlsLayout->addLayout(capacityPaths);

    auto *capacityColumns = new VidStoreXResponsiveColumns();
    capacityColumns->setObjectName("capacityResponsiveColumns");
    capacityColumns->setBreakpoint(1050);
    auto *searchSpace = new QGroupBox(QT_TR_NOOP("Search space"));
    searchSpace->setObjectName("capacitySearchSpaceSection");
    searchSpace->setProperty("vsxRole", "section");
    auto *searchGrid = new QGridLayout(searchSpace);
    searchGrid->addWidget(new QLabel(QT_TR_NOOP("Preset:")), 0, 0);
    searchGrid->addWidget(capacityPresetCombo, 0, 1);
    searchGrid->addWidget(new QLabel(QT_TR_NOOP("Block sizes:")), 1, 0);
    searchGrid->addWidget(capacityBlocksEdit, 1, 1);
    searchGrid->addWidget(new QLabel(QT_TR_NOOP("Signals:")), 2, 0);
    searchGrid->addWidget(capacitySignalsEdit, 2, 1);
    searchGrid->addWidget(new QLabel(QT_TR_NOOP("Resolution:")), 3, 0);
    searchGrid->addWidget(capacityResolutionCombo, 3, 1);
    searchGrid->addWidget(new QLabel(QT_TR_NOOP("Max cases:")), 4, 0);
    searchGrid->addWidget(capacityMaximumCasesSpin, 4, 1);
    searchGrid->addWidget(new QLabel(QT_TR_NOOP("Shortlist limit:")), 5, 0);
    searchGrid->addWidget(capacityShortlistSpin, 5, 1);
    searchGrid->setColumnStretch(1, 1);

    auto *simulation = new QGroupBox(QT_TR_NOOP("Encoding and simulation"));
    simulation->setObjectName("capacitySimulationSection");
    simulation->setProperty("vsxRole", "section");
    auto *simulationGrid = new QGridLayout(simulation);
    simulationGrid->addWidget(new QLabel(QT_TR_NOOP("Bits/block:")), 0, 0);
    simulationGrid->addWidget(capacityBitsEdit, 0, 1);
    simulationGrid->addWidget(new QLabel(QT_TR_NOOP("Repair %:")), 1, 0);
    simulationGrid->addWidget(capacityRepairsEdit, 1, 1);
    simulationGrid->addWidget(new QLabel(QT_TR_NOOP("Simulation:")), 2, 0);
    simulationGrid->addWidget(capacitySimulationCombo, 2, 1);
    simulationGrid->addWidget(new QLabel(QT_TR_NOOP("Max disk:")), 3, 0);
    simulationGrid->addWidget(capacityMaximumDiskSpin, 3, 1);
    simulationGrid->addWidget(capacityEstimateOnlyCheck, 4, 0, 1, 2);
    simulationGrid->addWidget(
        capacityIncludeSimulationFailuresCheck, 5, 0, 1, 2);
    simulationGrid->setColumnStretch(1, 1);
    capacityColumns->addWidget(searchSpace);
    capacityColumns->addWidget(simulation);
    capacityControlsLayout->addWidget(capacityColumns);
    capacityControlsLayout->addWidget(capacityEstimateLabel);
    auto *capacityButtons = new QHBoxLayout();
    capacityButtons->addWidget(capacityEstimateButton);
    capacityButtons->addWidget(capacityStartButton);
    capacityButtons->addWidget(capacityResumeButton);
    capacityButtons->addStretch();
    capacityButtons->addWidget(capacityCancelButton);
    capacityControlsLayout->addLayout(capacityButtons);
    for (auto *control : capacityControls->findChildren<QWidget *>())
        configureAdvancedControl(control);
    capacityLayout->addWidget(capacityControls);

    auto *capacityActions = new QGroupBox(
        QT_TR_NOOP("Shortlist and returned-video analysis"));
    auto *capacityActionsGrid = new QGridLayout(capacityActions);
    capacityReturnedFolderEdit = new QLineEdit();
    capacityReturnedFolderEdit->setPlaceholderText(
        QT_TR_NOOP("Folder containing downloaded MP4/WebM files"));
    auto *capacityReturnedBrowse = new QPushButton(QT_TR_NOOP("Folder..."));
    capacityShortlistButton =
        new QPushButton(QT_TR_NOOP("Generate YouTube Shortlist"));
    capacityAnalyzeFolderButton =
        new QPushButton(QT_TR_NOOP("Analyze Returned Folder"));
    auto *capacityCopyDownloadButton =
        new QPushButton(QT_TR_NOOP("Copy Batch Download Command"));
    capacityReportButton = new QPushButton(QT_TR_NOOP("Refresh Reports"));
    capacityOpenFolderButton =
        new QPushButton(QT_TR_NOOP("Open Experiment Folder"));
    capacityActionsGrid->addWidget(
        new QLabel(QT_TR_NOOP("Returned folder:")), 0, 0);
    capacityActionsGrid->addWidget(
        capacityReturnedFolderEdit, 0, 1, 1, 3);
    capacityActionsGrid->addWidget(capacityReturnedBrowse, 0, 4);
    capacityActionsGrid->setColumnStretch(1, 1);
    capacityActionsGrid->addWidget(capacityShortlistButton, 1, 0, 1, 2);
    capacityActionsGrid->addWidget(
        capacityAnalyzeFolderButton, 1, 2, 1, 2);
    capacityActionsGrid->addWidget(capacityReportButton, 1, 4);
    capacityActionsGrid->addWidget(capacityOpenFolderButton, 2, 0, 1, 2);
    capacityActionsGrid->addWidget(capacityCopyDownloadButton, 2, 2, 1, 3);
    capacityActions->setObjectName("capacityReturnedAnalysisSection");
    capacityActions->setProperty("vsxRole", "section");
    for (auto *control : capacityActions->findChildren<QWidget *>())
        configureAdvancedControl(control);
    capacityLayout->addWidget(capacityActions);
    capacityProgress = new QProgressBar();
    capacityProgress->setRange(0, 100);
    capacityLayout->addWidget(capacityProgress);
    capacityResults = new QTableWidget(0, 22);
    capacityResults->setHorizontalHeaderLabels({
        QT_TR_NOOP("Case"), QT_TR_NOOP("Config"), QT_TR_NOOP("Session"), QT_TR_NOOP("Payload instance"), QT_TR_NOOP("Source SHA prefix"),
        QT_TR_NOOP("Stage"), QT_TR_NOOP("Block"), QT_TR_NOOP("Bits"), QT_TR_NOOP("Signal"), QT_TR_NOOP("Repair"),
        QT_TR_NOOP("Resolution"), QT_TR_NOOP("Useful KiB/s"), QT_TR_NOOP("Gain"), QT_TR_NOOP("Candidate"),
        QT_TR_NOOP("Recovery"), QT_TR_NOOP("Margin"), "BER/SER", "SHA", "Pareto",
        QT_TR_NOOP("Local evidence"), QT_TR_NOOP("Real YouTube"), QT_TR_NOOP("Overall / Boundary")});
    capacityResults->setObjectName("capacityResultsTable");
    configureWideTable(capacityResults, 250);
    for (const int column : {0, 5, 6, 7, 8, 9, 10, 13, 14, 18})
        capacityResults->horizontalHeader()->setSectionResizeMode(
            column, QHeaderView::ResizeToContents);
    capacityResults->horizontalHeader()->setSectionResizeMode(
        21, QHeaderView::Stretch);
    capacityLayout->addWidget(capacityResults, 1);
    capacityLabPage = scrollPage(capacityContent, "capacityLabPage", true);
    mainTabs->addTab(capacityLabPage, "Capacity Lab");

    connect(capacityPresetCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](const int index) {
        const bool boundary = index == 2;
        const bool onebit = index == 3;
        const bool stress = index == 4;
        const bool fixedExperiment = boundary || onebit || stress;
        const bool custom = index == 5;
        for (auto *edit : {capacityBlocksEdit, capacityBitsEdit,
                           capacitySignalsEdit, capacityRepairsEdit})
            edit->setEnabled(custom);
        capacityResolutionCombo->setEnabled(custom);
        capacitySimulationCombo->setEnabled(!fixedExperiment);
        capacityMaximumCasesSpin->setEnabled(!fixedExperiment);
        capacityShortlistSpin->setEnabled(!fixedExperiment);
        capacitySourceManifestEdit->setEnabled(onebit || stress);
        capacityIncludeSimulationFailuresCheck->setEnabled(boundary || onebit);
        capacityShortlistButton->setEnabled(!fixedExperiment);
        setUiText(capacityEstimateButton,
            stress ? QT_TR_NOOP("Estimate Stress Validation") :
            onebit ? QT_TR_NOOP("Estimate 1-bit Verification") :
            boundary ? QT_TR_NOOP("Estimate Boundary Sweep") : QT_TR_NOOP("Estimate"));
        setUiText(capacityStartButton,
            stress ? QT_TR_NOOP("Generate 9 Stress Videos") :
            onebit ? QT_TR_NOOP("Generate 6 Upload Videos") :
            boundary ? QT_TR_NOOP("Generate Boundary Videos") : QT_TR_NOOP("Start"));
        setUiText(capacityReportButton,
            stress ? QT_TR_NOOP("Refresh Stress Report") :
            onebit ? QT_TR_NOOP("Refresh 1-bit Report") :
            boundary ? QT_TR_NOOP("Refresh Boundary Report") : QT_TR_NOOP("Refresh Reports"));
        setUiText(capacityOpenFolderButton,
            boundary ? QT_TR_NOOP("Open Boundary Folder") : QT_TR_NOOP("Open Experiment Folder"));
        setUiText(capacityEstimateLabel,
            stress
                ? QT_TR_NOOP("Nine cases: six independent 4x payload/session stress "
                  "videos plus a shared-payload 3x3 repair 20/35/50 sweep. "
                  "The verified 1-bit manifest is required as G05 control.")
                : onebit
                ? QT_TR_NOOP("Exactly 6 videos: R00, R01, G04, R02, R03, G05. "
                  "Locked to 1920x1080, 30 FPS, 1-bit, signal 1.00x, "
                  "repair 5%. Source Boundary manifest is required.")
                : boundary
                ? QT_TR_NOOP("B00-B06: exactly 7 videos, 1920x1080, 30 FPS, "
                  "signal 1.00x. Matrix: 8x8/1-bit r5; 6x6/1-bit "
                  "r2/r5; 8x8/2-bit r2/r5; 6x6/2-bit r5; "
                  "4x4/1-bit r5. Use Estimate Boundary Sweep for "
                  "disk sizing.")
                : QT_TR_NOOP("Smoke: 12 local cases. Staged: 24 geometry/"
                  "modulation cases, then bounded repair and final "
                  "profiles. Custom is explicit."));
    });
    capacityBlocksEdit->setEnabled(false);
    capacityBitsEdit->setEnabled(false);
    capacitySignalsEdit->setEnabled(false);
    capacityRepairsEdit->setEnabled(false);
    capacityResolutionCombo->setEnabled(false);
    capacityIncludeSimulationFailuresCheck->setEnabled(false);
    capacitySourceManifestEdit->setEnabled(false);
    connect(capacityOutputBrowse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getExistingDirectory(
            this, tr("Capacity Lab output directory"));
        if (!path.isEmpty()) capacityOutputEdit->setText(path);
    });
    connect(capacityManifestBrowse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Select Capacity Lab manifest"), {},
            tr("JSON manifest (manifest.json)"));
        if (!path.isEmpty()) capacityManifestEdit->setText(path);
    });
    connect(capacitySourceBrowse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Select Source Evidence Manifest"), {},
            tr("JSON manifest (manifest.json)"));
        if (!path.isEmpty()) capacitySourceManifestEdit->setText(path);
    });
    connect(capacityReturnedBrowse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getExistingDirectory(
            this, tr("Returned YouTube video folder"));
        if (!path.isEmpty())
            capacityReturnedFolderEdit->setText(path);
    });
    const auto capacityRunArguments =
        [this](const QString &command) {
            const QString preset =
                capacityPresetCombo->currentIndex() == 0 ? "smoke" :
                capacityPresetCombo->currentIndex() == 1 ? "staged" :
                capacityPresetCombo->currentIndex() == 2
                    ? "boundary-1080p" :
                capacityPresetCombo->currentIndex() == 3
                    ? "onebit-verification-1080p" :
                capacityPresetCombo->currentIndex() == 4
                    ? "onebit-stress-1080p" :
                "custom";
            QStringList args{
                "capacitylab", command, "--preset", preset,
                "--output", capacityOutputEdit->text(),
                "--max-cases",
                QString::number(capacityMaximumCasesSpin->value()),
                "--max-disk-gib",
                QString::number(capacityMaximumDiskSpin->value()),
                "--max-shortlist-videos",
                QString::number(capacityShortlistSpin->value()),
                "--simulation",
                capacitySimulationCombo->currentText()};
            if (preset == "custom")
                args << "--block-size" << capacityBlocksEdit->text()
                     << "--bits-per-block" << capacityBitsEdit->text()
                     << "--signal" << capacitySignalsEdit->text()
                     << "--repair-percent" << capacityRepairsEdit->text()
                     << "--resolution"
                     << capacityResolutionCombo->currentText();
            if (preset == "onebit-verification-1080p" ||
                preset == "onebit-stress-1080p")
                args << "--source-manifest"
                     << capacitySourceManifestEdit->text();
            if (capacityEstimateOnlyCheck->isChecked())
                args << "--estimate-only";
            if ((preset == "boundary-1080p" ||
                 preset == "onebit-verification-1080p") &&
                capacityIncludeSimulationFailuresCheck->isChecked())
                args << "--include-simulation-failures";
            return args;
        };
    connect(capacityEstimateButton, &QPushButton::clicked,
            this, [this, capacityRunArguments] {
        if (capacityOutputEdit->text().isEmpty()) return;
        startTestLabProcess(capacityRunArguments("estimate"));
    });
    connect(capacityStartButton, &QPushButton::clicked,
            this, [this, capacityRunArguments] {
        if (capacityOutputEdit->text().isEmpty()) return;
        startTestLabProcess(capacityRunArguments("run"));
    });
    connect(capacityResumeButton, &QPushButton::clicked, this, [this] {
        if (capacityManifestEdit->text().isEmpty()) return;
        startTestLabProcess({
            "capacitylab", "resume", "--manifest",
            capacityManifestEdit->text()});
    });
    connect(capacityShortlistButton, &QPushButton::clicked, this, [this] {
        if (capacityManifestEdit->text().isEmpty()) return;
        startTestLabProcess({
            "capacitylab", "shortlist", "--manifest",
            capacityManifestEdit->text(), "--max-videos",
            QString::number(capacityShortlistSpin->value())});
    });
    connect(capacityAnalyzeFolderButton, &QPushButton::clicked,
            this, [this] {
        if (capacityManifestEdit->text().isEmpty() ||
            capacityReturnedFolderEdit->text().isEmpty())
            return;
        startTestLabProcess({
            "capacitylab", "analyze-folder", "--manifest",
            capacityManifestEdit->text(), "--folder",
            capacityReturnedFolderEdit->text(),
            "--session-label",
            capacityPresetCombo->currentIndex() == 2
                ? "Boundary initial YouTube test"
                : capacityPresetCombo->currentIndex() == 3
                    ? "1-bit verification retest"
                : capacityPresetCombo->currentIndex() == 4
                    ? "1-bit stress validation"
                : "Initial YouTube test"});
    });
    connect(capacityReportButton, &QPushButton::clicked, this, [this] {
        if (capacityManifestEdit->text().isEmpty()) return;
        startTestLabProcess({
            "capacitylab",
            capacityPresetCombo->currentIndex() == 2
                ? "boundary-report"
                : capacityPresetCombo->currentIndex() == 3
                    ? "onebit-report"
                : capacityPresetCombo->currentIndex() == 4
                    ? "stress-report" : "report",
            "--manifest",
            capacityManifestEdit->text(), "--format", "markdown"});
    });
    connect(capacityCopyDownloadButton, &QPushButton::clicked, this, [this] {
        if (capacityManifestEdit->text().isEmpty()) return;
        const QString root = QFileInfo(capacityManifestEdit->text()).absolutePath();
        QApplication::clipboard()->setText(
            "& '" + root + "/tools/download_returned_playlist.ps1' "
            "-PlaylistUrl \"<youtube-playlist-url>\"");
    });
    connect(capacityOpenFolderButton, &QPushButton::clicked, this, [this] {
        if (capacityManifestEdit->text().isEmpty()) return;
        QDesktopServices::openUrl(QUrl::fromLocalFile(
            QFileInfo(capacityManifestEdit->text())
                .absolutePath()));
    });
    connect(capacityCancelButton, &QPushButton::clicked, this, [this] {
        if (testLabProcess &&
            testLabProcess->state() != QProcess::NotRunning) {
            QFile cancel(testLabCancelFile);
            if (cancel.open(QIODevice::WriteOnly)) cancel.close();
            capacityCancelButton->setEnabled(false);
        }
    });

    connect(testLabPresetCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](const int index) {
                setUiText(testLabEstimateLabel,
                    index == 0
                        ? QT_TR_NOOP("Quick: 6 cases (requested 64 KiB random, "
                          "5/20/50%, 1080p + 4K). Effective payload "
                          "is sized for at least 60 real frames.")
                        : QT_TR_NOOP("Full: 36 cases after de-duplicating the "
                          "current production resolution. Review disk "
                          "preflight before generation."));
            });
    connect(testLabOutputBrowse, &QPushButton::clicked, this, [this] {
        const QString directory = QFileDialog::getExistingDirectory(
            this, tr("Test Lab output directory"));
        if (!directory.isEmpty()) testLabOutputEdit->setText(directory);
    });
    connect(testLabManifestBrowse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Select Test Lab manifest"), {},
            tr("JSON manifest (manifest.json)"));
        if (!path.isEmpty()) {
            testLabManifestEdit->setText(path);
            refreshTestLabDashboard();
        }
    });
    connect(testLabVideoBrowse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Select downloaded YouTube video"), {},
            tr("Video files (*.mp4 *.mkv *.webm);;All files (*)"));
        if (!path.isEmpty()) testLabVideoEdit->setText(path);
    });
    connect(testLabFolderBrowse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getExistingDirectory(
            this, tr("Select downloaded YouTube video folder"));
        if (!path.isEmpty()) testLabFolderEdit->setText(path);
    });
    connect(testLabGenerateButton, &QPushButton::clicked, this, [this] {
        if (testLabOutputEdit->text().isEmpty()) {
            QMessageBox::warning(
                this, "YouTube Test Lab", "Select an output directory.");
            return;
        }
        startTestLabProcess({
            "testlab", "generate", "--preset",
            testLabPresetCombo->currentIndex() == 0 ? "quick" : "full",
            "--output", testLabOutputEdit->text()});
    });
    connect(testLabResumeButton, &QPushButton::clicked, this, [this] {
        if (testLabManifestEdit->text().isEmpty()) return;
        startTestLabProcess({
            "testlab", "resume", "--suite",
            testLabManifestEdit->text()});
    });
    connect(testLabSimulateButton, &QPushButton::clicked, this, [this] {
        if (testLabManifestEdit->text().isEmpty()) return;
        startTestLabProcess({
            "testlab", "simulate", "--suite",
            testLabManifestEdit->text(), "--profile",
            testLabSimulationCombo->currentText()});
    });
    connect(testLabAnalyzeButton, &QPushButton::clicked, this, [this] {
        if (testLabManifestEdit->text().isEmpty() ||
            testLabVideoEdit->text().isEmpty()) return;
        QStringList args{
            "testlab", "analyze", "--suite",
            testLabManifestEdit->text(), "--video",
            testLabVideoEdit->text()};
        if (!testLabCaseEdit->text().isEmpty())
            args << "--case" << testLabCaseEdit->text();
        if (!testLabSessionLabelEdit->text().isEmpty())
            args << "--session-label"
                 << testLabSessionLabelEdit->text();
        if (testLabRecordNewCheck->isChecked())
            args << "--record-new-observation";
        testLabDuplicateWarning->clear();
        startTestLabProcess(args);
    });
    const auto appendFolderMappings =
        [this](QStringList &args) {
            const auto mappings = testLabMappingsEdit->text().split(
                ';', Qt::SkipEmptyParts);
            for (const auto &mapping : mappings)
                args << "--map" << mapping.trimmed();
        };
    connect(testLabPreviewFolderButton, &QPushButton::clicked,
            this, [this, appendFolderMappings] {
        if (testLabManifestEdit->text().isEmpty() ||
            testLabFolderEdit->text().isEmpty())
            return;
        QStringList args{
            "testlab", "analyze-folder", "--suite",
            testLabManifestEdit->text(), "--folder",
            testLabFolderEdit->text(), "--dry-run"};
        appendFolderMappings(args);
        testLabBatchPreview->setRowCount(0);
        logMessage(
            "[Test Lab] Mapping preview includes filename, detected case, "
            "resolution, codec, size, status and duplicate state.");
        startTestLabProcess(args);
    });
    connect(testLabAnalyzeFolderButton, &QPushButton::clicked,
            this, [this, appendFolderMappings] {
        if (testLabManifestEdit->text().isEmpty() ||
            testLabFolderEdit->text().isEmpty())
            return;
        QStringList args{
            "testlab", "analyze-folder", "--suite",
            testLabManifestEdit->text(), "--folder",
            testLabFolderEdit->text()};
        appendFolderMappings(args);
        if (!testLabSessionLabelEdit->text().isEmpty())
            args << "--session-label"
                 << testLabSessionLabelEdit->text();
        if (testLabRecordNewCheck->isChecked())
            args << "--record-new-observation";
        startTestLabProcess(args);
    });
    connect(testLabNewSessionButton, &QPushButton::clicked,
            this, [this] {
        testLabSessionLabelEdit->clear();
        testLabSessionLabelEdit->setFocus();
        testLabRecordNewCheck->setChecked(true);
        testLabActiveSessionLabel->setText(
            "New session: enter a label; it will be created "
            "when analysis starts.");
    });
    connect(testLabDeduplicateButton, &QPushButton::clicked,
            this, [this] {
        if (testLabManifestEdit->text().isEmpty()) return;
        const auto choice = QMessageBox::question(
            this, "Deduplicate Results",
            "Choose Yes to apply deduplication with a timestamped "
            "manifest backup. Choose No for a safe dry-run only.",
            QMessageBox::Yes | QMessageBox::No |
                QMessageBox::Cancel,
            QMessageBox::No);
        if (choice == QMessageBox::Cancel) return;
        startTestLabProcess({
            "testlab", "deduplicate", "--suite",
            testLabManifestEdit->text(),
            choice == QMessageBox::Yes ? "--apply" : "--dry-run"});
    });
    connect(testLabReportButton, &QPushButton::clicked, this, [this] {
        if (testLabManifestEdit->text().isEmpty()) return;
        startTestLabProcess({
            "testlab", "report", "--suite",
            testLabManifestEdit->text(), "--format", "markdown"});
    });
    connect(testLabCancelButton, &QPushButton::clicked, this, [this] {
        if (testLabProcess &&
            testLabProcess->state() != QProcess::NotRunning) {
            QFile cancel(testLabCancelFile);
            if (cancel.open(QIODevice::WriteOnly)) cancel.close();
            testLabCancelButton->setEnabled(false);
            logMessage(
                "[Test Lab] Cancellation requested; finishing the "
                "current safe boundary.");
        }
    });

    setupSettingsPage();
    setupOnboardingPage();
    setupApplicationNavigation();
    for (auto *page : {classicToolsPage, testLabPage, capacityLabPage})
        for (auto *widget : page->findChildren<QWidget *>())
            rememberUiText(widget);
    for (auto *widget : QList<QWidget *>{
             videoSetProfileCombo, testLabPresetCombo, capacityPresetCombo,
             videoSetPlanTable, testLabBatchPreview, testLabResults, capacityResults})
        rememberItemTexts(widget);

    // Main layout
    auto *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(applicationHeader);
    mainLayout->addWidget(mainTabs, 1);
    QWidget::setTabOrder(languageCombo, onboardingSkipButton);
    mainTabs->setObjectName("applicationPages");
    mainTabs->tabBar()->hide();
    mainTabs->setCurrentWidget(videoSetPage);
    updateResponsiveLayout(size());
}

void DriveManagerUI::setupSettingsPage() {
    settingsPage = new QWidget();
    settingsPage->setObjectName("settingsPage");
    settingsPage->setProperty("responsivePage", true);
    auto *layout = new QVBoxLayout(settingsPage);
    layout->setContentsMargins(24, 18, 24, 18);
    layout->setSpacing(14);

    settingsHeadingLabel = new QLabel();
    settingsHeadingLabel->setObjectName("settingsHeading");
    settingsHeadingLabel->setProperty("pageTitle", true);
    layout->addWidget(settingsHeadingLabel);
    settingsDescriptionLabel = new QLabel();
    settingsDescriptionLabel->setWordWrap(true);
    layout->addWidget(settingsDescriptionLabel);

    auto *card = new VidStoreXGlassFrame();
    card->setObjectName("settingsCard");
    card->setProperty("vsxSurface", "raised");
    auto *form = new QGridLayout(card);
    form->setContentsMargins(20, 18, 20, 20);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);
    form->setColumnStretch(1, 1);
    const auto section = [](const QString &source, const QString &name) {
        auto *label = new QLabel(source);
        label->setObjectName(name);
        label->setProperty("sectionTitle", true);
        label->setProperty("i18nSource", source);
        return label;
    };
    auto *generalSection = section("General", "settingsGeneralSection");
    auto *languageSection = section("Language", "settingsLanguageSection");
    auto *storageSection = section("Storage", "settingsStorageSection");
    auto *gettingStartedSection = section(
        "Getting Started", "settingsGettingStartedSection");
    auto *advancedSection = section("Advanced", "settingsAdvancedSection");
    settingsLanguageLabel = new QLabel();
    settingsLanguageCombo = new QComboBox();
    settingsLanguageCombo->setMinimumWidth(160);
    settingsLanguageCombo->setObjectName("settingsLanguageCombo");
    settingsLanguageCombo->setAccessibleName("User interface language");
    settingsLanguageCombo->addItem(QStringLiteral("English"),
                           QStringLiteral("en"));
    settingsLanguageCombo->addItem(QString::fromUtf8("Türkçe"),
                           QStringLiteral("tr"));
    settingsOutputLabel = new QLabel();
    settingsOutputEdit = new QLineEdit();
    settingsOutputEdit->setObjectName("defaultVideoSetOutputFolder");
    settingsOutputEdit->setAccessibleName(
        "Default Video Set output folder");
    settingsOutputBrowseButton = new QPushButton();
    settingsOutputBrowseButton->setObjectName(
        "defaultVideoSetOutputBrowse");
    settingsOutputBrowseButton->setIcon(vidstorex_ui::navigationIcon(
        vidstorex_ui::NavigationSymbol::Folder, palette()));
    rememberRecentCheckBox = new QCheckBox();
    rememberRecentCheckBox->setObjectName("rememberRecentVideoSets");
    showAdvancedToolsCheckBox = new QCheckBox();
    showAdvancedToolsCheckBox->setObjectName("showAdvancedTools");
    settingsOnboardingDescription = new QLabel();
    settingsOnboardingDescription->setObjectName(
        "settingsGettingStartedDescription");
    settingsOnboardingDescription->setWordWrap(true);
    settingsOnboardingDescription->setProperty("muted", true);
    settingsShowOnboardingButton = new QPushButton();
    settingsShowOnboardingButton->setObjectName(
        "settingsShowGettingStartedButton");
    auto *generalDescription = new QLabel(
        "Changes apply immediately and are saved for the next launch.");
    generalDescription->setObjectName("settingsGeneralDescription");
    generalDescription->setProperty("muted", true);
    generalDescription->setProperty("i18nSource",
        "Changes apply immediately and are saved for the next launch.");
    form->addWidget(generalSection, 0, 0, 1, 3);
    form->addWidget(generalDescription, 1, 0, 1, 3);
    form->addWidget(languageSection, 2, 0, 1, 3);
    form->addWidget(settingsLanguageLabel, 3, 0);
    form->addWidget(settingsLanguageCombo, 3, 1, 1, 2, Qt::AlignLeft);
    form->addWidget(storageSection, 4, 0, 1, 3);
    form->addWidget(settingsOutputLabel, 5, 0);
    form->addWidget(settingsOutputEdit, 5, 1);
    form->addWidget(settingsOutputBrowseButton, 5, 2);
    form->addWidget(rememberRecentCheckBox, 6, 0, 1, 3);
    form->addWidget(gettingStartedSection, 7, 0, 1, 3);
    form->addWidget(settingsOnboardingDescription, 8, 0, 1, 2);
    form->addWidget(settingsShowOnboardingButton, 8, 2);
    form->addWidget(advancedSection, 9, 0, 1, 3);
    form->addWidget(showAdvancedToolsCheckBox, 10, 0, 1, 3);
    layout->addWidget(card);

    auto *aboutCard = new VidStoreXGlassFrame();
    aboutCard->setObjectName("settingsAboutCard");
    aboutCard->setProperty("vsxSurface", "raised");
    auto *aboutLayout = new QGridLayout(aboutCard);
    aboutLayout->setContentsMargins(20, 18, 20, 20);
    aboutLayout->setColumnStretch(1, 1);
    settingsAboutHeading = new QLabel();
    settingsAboutHeading->setObjectName("settingsAboutHeading");
    settingsAboutHeading->setProperty("sectionTitle", true);
    settingsAboutVersion = new QLabel();
    settingsAboutVersion->setObjectName("settingsAboutVersion");
    settingsAboutDefinition = new QLabel();
    settingsAboutDefinition->setObjectName("settingsAboutDefinition");
    settingsAboutDefinition->setWordWrap(true);
    settingsAboutDefinition->setProperty("muted", true);
    settingsAboutAuthor = new QLabel();
    settingsAboutAuthor->setObjectName("settingsAboutAuthor");
    settingsLinkedInButton = new QPushButton();
    settingsLinkedInButton->setObjectName("settingsLinkedInButton");
    settingsLinkedInButton->setProperty(
        "externalUrl", vidstorex::branding::linkedInUrl().toString());
    settingsLinkedInButton->setProperty("vsxRole", "secondary");
    settingsLinkedInUrl = new QLabel(QStringLiteral("linkedin.com/in/burhanbty"));
    settingsLinkedInUrl->setObjectName("settingsLinkedInUrl");
    settingsLinkedInUrl->setProperty("muted", true);
    aboutLayout->addWidget(settingsAboutHeading, 0, 0, 1, 2);
    aboutLayout->addWidget(settingsAboutVersion, 1, 0, 1, 2);
    aboutLayout->addWidget(settingsAboutDefinition, 2, 0, 1, 2);
    aboutLayout->addWidget(settingsAboutAuthor, 3, 0, 1, 2);
    aboutLayout->addWidget(settingsLinkedInButton, 4, 0);
    aboutLayout->addWidget(settingsLinkedInUrl, 4, 1, Qt::AlignRight);
    layout->addWidget(aboutCard);
    layout->addStretch();

    auto *youtubeContent = new QWidget();
    youtubeContent->setObjectName("experimentalYouTubeSyncContent");
    youtubeSyncPage = scrollPage(youtubeContent, "experimentalYouTubeSyncPage");
    auto *youtubeLayout = new QVBoxLayout(youtubeContent);
    youtubeLayout->setContentsMargins(24, 18, 24, 24);
    youtubeLayout->setSpacing(14);
    auto *youtubeHeading = new QLabel("Advanced / Experimental / YouTube Sync");
    youtubeHeading->setObjectName("experimentalYouTubeSyncHeading");
    youtubeHeading->setProperty("pageTitle", true);
    youtubeHeading->setProperty("i18nSource",
        "Advanced / Experimental / YouTube Sync");
    youtubeLayout->addWidget(youtubeHeading);
    auto *experimentalBadge = new QLabel("Experimental");
    experimentalBadge->setObjectName("experimentalYouTubeSyncBadge");
    experimentalBadge->setProperty("vsxRole", "badge");
    experimentalBadge->setProperty("i18nSource", "Experimental");
    youtubeLayout->addWidget(experimentalBadge, 0, Qt::AlignLeft);
    auto *youtubeWarning = new QLabel(
        "<b>Experimental feature</b><br>"
        "YouTube Sync requires a Google Cloud project and OAuth configuration. "
        "It is not required for normal Reliquary use. Most users should upload "
        "Video Set videos manually and use the playlist link for recovery.");
    youtubeWarning->setObjectName("experimentalYouTubeSyncWarning");
    youtubeWarning->setWordWrap(true);
    youtubeWarning->setProperty("vsxSurface", "raised");
    youtubeWarning->setProperty("i18nSource",
        "Experimental feature\n\nYouTube Sync requires a Google Cloud project and OAuth configuration. It is not required for normal Reliquary use. Most users should upload Video Set videos manually and use the playlist link for recovery.");
    youtubeLayout->addWidget(youtubeWarning);

    auto *youtubeCard = new VidStoreXGlassFrame();
    youtubeCard->setObjectName("experimentalYouTubeSyncSettingsCard");
    youtubeCard->setProperty("vsxSurface", "raised");
    auto *youtubeForm = new QGridLayout(youtubeCard);
    youtubeForm->setContentsMargins(20, 18, 20, 20);
    youtubeForm->setHorizontalSpacing(14);
    youtubeForm->setVerticalSpacing(10);
    youtubeForm->setColumnStretch(1, 1);
    auto *youtubeSection = section("YouTube Sync (Experimental)",
                                   "experimentalYouTubeSyncSection");
    youtubeSyncConnectionLabel = new QLabel();
    youtubeSyncConnectionLabel->setObjectName("youtubeSyncConnection");
    youtubeSyncApiStatusLabel = new QLabel();
    youtubeSyncApiStatusLabel->setObjectName("youtubeSyncApiStatus");
    youtubeSyncChannelLabel = new QLabel();
    youtubeSyncChannelLabel->setObjectName("youtubeSyncChannel");
    youtubeOAuthConfigEdit = new QLineEdit();
    youtubeOAuthConfigEdit->setObjectName("youtubeOAuthConfigPath");
    youtubeOAuthConfigEdit->setPlaceholderText(
        tr("Local Desktop OAuth client JSON (not stored in Git)"));
    youtubeOAuthConfigEdit->setProperty("i18nPlaceholder",
        "Local Desktop OAuth client JSON (not stored in Git)");
    youtubeOAuthConfigBrowseButton = new QPushButton(tr("Choose..."));
    youtubeOAuthConfigBrowseButton->setObjectName("youtubeOAuthConfigBrowse");
    youtubeConnectButton = new QPushButton(tr("Connect YouTube"));
    youtubeConnectButton->setObjectName("youtubeConnectButton");
    youtubeDisconnectButton = new QPushButton(tr("Disconnect"));
    youtubeDisconnectButton->setObjectName("youtubeDisconnectButton");
    youtubeSetupInstructionsButton = new QPushButton(tr("Open setup instructions"));
    youtubeSetupInstructionsButton->setObjectName("youtubeSetupInstructions");
    youtubeDefaultPrivacyCombo = new QComboBox();
    youtubeDefaultPrivacyCombo->setObjectName("youtubeDefaultPrivacy");
    youtubeDefaultPrivacyCombo->addItem(tr("Unlisted"), "unlisted");
    youtubeDefaultPrivacyCombo->addItem(tr("Private"), "private");
    youtubeDefaultPrivacyCombo->addItem(tr("Public"), "public");
    youtubePrivacyTitlesCheckBox = new QCheckBox(tr("Privacy-friendly titles"));
    youtubePrivacyTitlesCheckBox->setObjectName("youtubePrivacyFriendlyTitles");
    youtubeAutoDownloadCheckBox = new QCheckBox(tr(
        "Download and verify after YouTube finishes processing"));
    youtubeAutoDownloadCheckBox->setObjectName("youtubeAutoDownload");
    youtubeForm->addWidget(youtubeSection, 0, 0, 1, 3);
    auto *connectionLabel = new QLabel(tr("Connection:"));
    connectionLabel->setObjectName("experimentalYouTubeConnectionLabel");
    auto *channelLabel = new QLabel(tr("Channel:"));
    channelLabel->setObjectName("experimentalYouTubeChannelLabel");
    auto *apiLabel = new QLabel(tr("API configuration:"));
    apiLabel->setObjectName("experimentalYouTubeApiLabel");
    auto *oauthLabel = new QLabel(tr("OAuth client configuration:"));
    oauthLabel->setObjectName("experimentalYouTubeOAuthLabel");
    auto *uploadDefaultLabel = new QLabel(tr("Upload default:"));
    uploadDefaultLabel->setObjectName("experimentalYouTubePrivacyLabel");
    youtubeForm->addWidget(connectionLabel, 1, 0);
    youtubeForm->addWidget(youtubeSyncConnectionLabel, 1, 1, 1, 2);
    youtubeForm->addWidget(channelLabel, 2, 0);
    youtubeForm->addWidget(youtubeSyncChannelLabel, 2, 1, 1, 2);
    youtubeForm->addWidget(apiLabel, 3, 0);
    youtubeForm->addWidget(youtubeSyncApiStatusLabel, 3, 1, 1, 2);
    youtubeForm->addWidget(oauthLabel, 4, 0);
    youtubeForm->addWidget(youtubeOAuthConfigEdit, 4, 1);
    youtubeForm->addWidget(youtubeOAuthConfigBrowseButton, 4, 2);
    youtubeForm->addWidget(uploadDefaultLabel, 5, 0);
    youtubeForm->addWidget(youtubeDefaultPrivacyCombo, 5, 1, 1, 2);
    youtubeForm->addWidget(youtubePrivacyTitlesCheckBox, 6, 0, 1, 3);
    youtubeForm->addWidget(youtubeAutoDownloadCheckBox, 7, 0, 1, 3);
    auto *youtubeActions = new QHBoxLayout();
    youtubeActions->addWidget(youtubeConnectButton);
    youtubeActions->addWidget(youtubeDisconnectButton);
    youtubeActions->addWidget(youtubeSetupInstructionsButton);
    youtubeActions->addStretch();
    youtubeForm->addLayout(youtubeActions, 8, 0, 1, 3);
    youtubeLayout->addWidget(youtubeCard);
    youtubeLayout->addWidget(youtubeSyncOperationCard);
    youtubeLayout->addStretch();

    QSettings settings;
    setPathText(settingsOutputEdit, settings.value(
        "ui/defaultVideoSetOutputFolder",
        videoSetAssistantOutputEdit->text()).toString());
    rememberRecentCheckBox->setChecked(settings.value(
        "ui/rememberRecentSets", true).toBool());
    showAdvancedToolsCheckBox->setChecked(settings.value(
        "ui/showAdvancedTools", true).toBool());
    youtubeOAuthConfigEdit->setText(settings.value(
        "youtube/oauthClientConfigPath").toString());
    youtubePrivacyTitlesCheckBox->setChecked(settings.value(
        "youtube/privacyFriendlyTitles", true).toBool());
    youtubeAutoDownloadCheckBox->setChecked(settings.value(
        "youtube/autoDownload", true).toBool());
    const int privacyIndex = youtubeDefaultPrivacyCombo->findData(
        settings.value("youtube/defaultPrivacy", "unlisted"));
    youtubeDefaultPrivacyCombo->setCurrentIndex((std::max)(0, privacyIndex));
    const auto refreshYouTubeSettings = [this]() {
        const QSettings current;
        const bool configured = !youtubeOAuthConfigEdit->text().isEmpty() &&
            QFileInfo::exists(youtubeOAuthConfigEdit->text());
        const bool connected = current.value(
            "youtube/connected", false).toBool();
        youtubeSyncApiStatusLabel->setText(configured
            ? tr("Ready") : tr("Missing — YouTube Sync is not configured for this build."));
        youtubeSyncConnectionLabel->setText(connected
            ? tr("Connected") : tr("Not connected"));
        youtubeSyncChannelLabel->setText(connected
            ? current.value("youtube/channelTitle",
                tr("Connected account")).toString()
            : tr("—"));
        youtubeConnectButton->setEnabled(configured && !connected);
        youtubeDisconnectButton->setEnabled(connected);
    };
    refreshYouTubeSettings();

    settingsPage = scrollPage(settingsPage, "settingsScroll");
    mainTabs->addTab(settingsPage, QStringLiteral("Settings"));
    mainTabs->addTab(youtubeSyncPage,
                     QStringLiteral("YouTube Sync (Experimental)"));

    auto *advancedContent = new QWidget();
    advancedContent->setObjectName("advancedLandingContent");
    auto *advancedLayout = new QVBoxLayout(advancedContent);
    advancedLayout->setContentsMargins(24, 20, 24, 24);
    advancedLayout->setSpacing(14);
    auto *advancedHeading = new QLabel("Advanced Tools");
    advancedHeading->setObjectName("advancedLandingHeading");
    advancedHeading->setProperty("pageTitle", true);
    advancedHeading->setProperty("i18nSource", "Advanced Tools");
    auto *advancedDescription = new QLabel(
        "Technical tools, experiments and low-level controls.");
    advancedDescription->setObjectName("advancedLandingDescription");
    advancedDescription->setWordWrap(true);
    advancedDescription->setProperty("muted", true);
    advancedDescription->setProperty("i18nSource",
        "Technical tools, experiments and low-level controls.");
    advancedLayout->addWidget(advancedHeading);
    advancedLayout->addWidget(advancedDescription);
    auto *toolGrid = new QGridLayout();
    toolGrid->setSpacing(14);
    const auto addToolCard = [this, toolGrid](
        const QString &objectPrefix, const QString &title,
        const QString &description, QWidget *target, const int row,
        const int column, const bool experimental = false) {
        auto *frame = new VidStoreXGlassFrame();
        frame->setObjectName(objectPrefix + "Card");
        frame->setProperty("vsxSurface", "raised");
        auto *cardLayout = new QVBoxLayout(frame);
        cardLayout->setContentsMargins(18, 18, 18, 18);
        auto *heading = new QLabel(title);
        heading->setProperty("sectionTitle", true);
        heading->setProperty("i18nSource", title);
        auto *copy = new QLabel(description);
        copy->setWordWrap(true);
        copy->setProperty("muted", true);
        copy->setProperty("i18nSource", description);
        cardLayout->addWidget(heading);
        if (experimental) {
            auto *badge = new QLabel("Experimental");
            badge->setProperty("vsxRole", "badge");
            badge->setProperty("i18nSource", "Experimental");
            cardLayout->addWidget(badge, 0, Qt::AlignLeft);
        }
        cardLayout->addWidget(copy);
        cardLayout->addStretch();
        auto *open = new QPushButton("Open");
        open->setObjectName(objectPrefix + "Button");
        open->setProperty("vsxRole", "primary");
        open->setProperty("i18nSource", "Open");
        cardLayout->addWidget(open, 0, Qt::AlignRight);
        connect(open, &QPushButton::clicked, this, [this, target]() {
            mainTabs->setCurrentWidget(target);
            if (auto *scroll = qobject_cast<QScrollArea *>(target))
                scroll->verticalScrollBar()->setValue(0);
        });
        toolGrid->addWidget(frame, row, column);
    };
    addToolCard("advancedClassic", "Classic Video Set Tools",
        "Manual encoding, planning and recovery controls for expert workflows.",
        classicToolsPage, 0, 0);
    addToolCard("advancedTestLab", "YouTube Test Lab",
        "Generate, analyze and report controlled YouTube roundtrip experiments.",
        testLabPage, 0, 1);
    addToolCard("advancedCapacityLab", "Capacity Lab",
        "Explore geometry, modulation, repair and returned-video evidence.",
        capacityLabPage, 1, 0);
    addToolCard("advancedYouTubeSync", "YouTube Sync",
        "Optional OAuth-assisted upload and verification workflow.",
        youtubeSyncPage, 1, 1, true);
    toolGrid->setColumnStretch(0, 1);
    toolGrid->setColumnStretch(1, 1);
    advancedLayout->addLayout(toolGrid);
    advancedLayout->addStretch();
    advancedLandingPage = scrollPage(advancedContent, "advancedLandingPage");
    mainTabs->addTab(advancedLandingPage, QStringLiteral("Advanced"));

    connect(settingsLanguageCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](const int index) {
        setUiLanguage(settingsLanguageCombo->itemData(index).toString());
    });
    connect(settingsOutputBrowseButton, &QPushButton::clicked,
            this, [this]() {
        const QString folder = QFileDialog::getExistingDirectory(
            this, tr("Choose the default Video Set output folder"),
            settingsOutputEdit->text());
        if (!folder.isEmpty()) setPathText(settingsOutputEdit, folder);
    });
    connect(settingsShowOnboardingButton, &QPushButton::clicked,
            this, &DriveManagerUI::showOnboarding);
    connect(settingsLinkedInButton, &QPushButton::clicked, this, [this]() {
        if (!vidstorex::branding::openLinkedInProfile())
            QMessageBox::warning(this, tr("Open link"),
                tr("The LinkedIn profile could not be opened safely."));
    });
    connect(settingsOutputEdit, &QLineEdit::textChanged,
            this, [this](const QString &folder) {
        QSettings().setValue("ui/defaultVideoSetOutputFolder", folder);
        if (videoSetAssistantOutputEdit &&
            videoSetAssistantInputEdit->text().isEmpty())
            videoSetAssistantOutputEdit->setText(folder);
    });
    connect(rememberRecentCheckBox, &QCheckBox::toggled,
            this, [this](const bool checked) {
        QSettings().setValue("ui/rememberRecentSets", checked);
        refreshRecentVideoSets();
    });
    connect(showAdvancedToolsCheckBox, &QCheckBox::toggled,
            this, [this](const bool checked) {
        QSettings().setValue("ui/showAdvancedTools", checked);
        if (advancedNavigationButton)
            advancedNavigationButton->setVisible(checked);
    });
    connect(youtubeOAuthConfigBrowseButton, &QPushButton::clicked,
            this, [this, refreshYouTubeSettings]() {
        const QString file = QFileDialog::getOpenFileName(
            this, tr("Choose Desktop OAuth client configuration"),
            QFileInfo(youtubeOAuthConfigEdit->text()).absolutePath(),
            tr("JSON files (*.json);;All files (*)"));
        if (file.isEmpty()) return;
        youtubeOAuthConfigEdit->setText(file);
        QSettings().setValue("youtube/oauthClientConfigPath", file);
        refreshYouTubeSettings();
    });
    connect(youtubeOAuthConfigEdit, &QLineEdit::editingFinished,
            this, [this, refreshYouTubeSettings]() {
        QSettings().setValue("youtube/oauthClientConfigPath",
                             youtubeOAuthConfigEdit->text());
        refreshYouTubeSettings();
    });
    connect(youtubePrivacyTitlesCheckBox, &QCheckBox::toggled,
            this, [](const bool checked) {
        QSettings().setValue("youtube/privacyFriendlyTitles", checked);
    });
    connect(youtubeAutoDownloadCheckBox, &QCheckBox::toggled,
            this, [](const bool checked) {
        QSettings().setValue("youtube/autoDownload", checked);
    });
    connect(youtubeDefaultPrivacyCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](const int index) {
        QSettings().setValue("youtube/defaultPrivacy",
            youtubeDefaultPrivacyCombo->itemData(index));
    });
    youtubeNetworkService = new youtube_sync::YouTubeNetworkService(this);
    connect(youtubeConnectButton, &QPushButton::clicked,
            this, [this]() {
        try {
            const auto config = youtube_sync::read_oauth_client_config(
                std::filesystem::path(youtubeOAuthConfigEdit->text().toStdWString()));
            if (!config.configured()) {
                youtubeSyncApiStatusLabel->setText(tr(
                    "The selected OAuth client configuration is invalid."));
                return;
            }
            youtubeSyncConnectionLabel->setText(tr(
                "Reliquary needs permission to upload Video Set videos and manage the playlist created for this set."));
            if (!youtubeNetworkService->beginAuthorization(config))
                youtubeSyncConnectionLabel->setText(tr(
                    "The system browser or local callback listener could not be opened."));
        } catch (const std::exception &error) {
            youtubeSyncConnectionLabel->setText(
                QString::fromUtf8(error.what()));
        }
    });
    connect(youtubeNetworkService,
            &youtube_sync::YouTubeNetworkService::tokenResponseReady,
            this, [this, refreshYouTubeSettings](const QByteArray json) {
        try {
            auto token = youtube_sync::parse_token_record(json.toStdString());
            auto store = youtube_sync::make_platform_credential_store();
            if (token.refresh_token.empty()) {
                if (const auto existing = store->load("youtube-oauth")) {
                    try {
                        token.refresh_token = youtube_sync::parse_token_record(
                            *existing).refresh_token;
                    } catch (...) {}
                }
            }
            store->save("youtube-oauth", youtube_sync::serialize_token_record(token));
            QSettings settings;
            settings.setValue("youtube/connected", true);
            // Tokens and authorization codes are intentionally never written
            // to QSettings or logs.
            youtubeAwaitingChannel = true;
            youtube_sync::HttpRequest request{
                "GET",
                "https://www.googleapis.com/youtube/v3/channels?part=snippet&mine=true",
                {{"Authorization", "Bearer " + token.access_token}}, {}};
            youtubeChannelRequestId = youtubeNetworkService->execute(request);
            refreshYouTubeSettings();
            if (youtubePendingSyncAfterRefresh) {
                youtubePendingSyncAfterRefresh = false;
                QTimer::singleShot(0, this,
                    &DriveManagerUI::startYouTubeSync);
            }
        } catch (const std::exception &error) {
            youtubeSyncConnectionLabel->setText(tr(
                "The OAuth token response was invalid: %1")
                .arg(QString::fromUtf8(error.what())));
        }
    });
    connect(youtubeNetworkService,
            &youtube_sync::YouTubeNetworkService::responseReady,
            this, [this, refreshYouTubeSettings](const int status,
                const QByteArray body,
                const QList<QPair<QByteArray, QByteArray>> &) {
        // Every handler sees every response; act only on the one awaited.
        if (!youtubeAwaitingChannel ||
            youtubeNetworkService->currentResponseId() != youtubeChannelRequestId)
            return;
        youtubeAwaitingChannel = false;
        if (status >= 200 && status < 300) {
            const auto document = QJsonDocument::fromJson(body);
            const auto items = document.object().value("items").toArray();
            if (!items.isEmpty()) {
                const auto item = items.at(0).toObject();
                QSettings settings;
                settings.setValue("youtube/channelId", item.value("id").toString());
                settings.setValue("youtube/channelTitle",
                    item.value("snippet").toObject().value("title").toString());
            }
        }
        refreshYouTubeSettings();
    });
    connect(youtubeNetworkService,
            &youtube_sync::YouTubeNetworkService::responseReady,
            this, [this](const int status, const QByteArray body,
                const QList<QPair<QByteArray, QByteArray>> headers) {
        if (!youtubeSyncOperation.isEmpty() &&
            youtubeNetworkService->currentResponseId() == youtubeSyncRequestId)
            handleYouTubeSyncResponse(status, body, headers);
    });
    connect(youtubeNetworkService,
            &youtube_sync::YouTubeNetworkService::networkFailed,
            this, [this, refreshYouTubeSettings](const QString &, const QString &detail) {
        const quint64 failed = youtubeNetworkService->currentResponseId();
        if (failed != 0 && failed == youtubeChannelRequestId) {
            youtubeAwaitingChannel = false;
            refreshYouTubeSettings();
            return;
        }
        // A failure of a request the sync no longer waits for (0 means a
        // token request, which the sync does depend on).
        if (failed != 0 && failed != youtubeSyncRequestId) return;
        if (youtubeSyncOperation.isEmpty() && !youtubePendingSyncAfterRefresh)
            return;
        youtubeSyncOperation.clear();
        youtubePendingSyncAfterRefresh = false;
        videoSetYouTubeSyncStatus->setText(tr(
            "YouTube Sync needs attention: %1 Manual upload remains available.")
            .arg(detail));
        videoSetYouTubeSyncButton->setText(tr("Resume Upload"));
        videoSetYouTubeSyncButton->setEnabled(true);
        videoSetYouTubeSyncPauseButton->setEnabled(false);
    });
    connect(youtubeDisconnectButton, &QPushButton::clicked,
            this, [this, refreshYouTubeSettings]() {
        try {
            auto store = youtube_sync::make_platform_credential_store();
            store->remove("youtube-oauth");
        } catch (...) {}
        QSettings settings;
        settings.remove("youtube/connected");
        settings.remove("youtube/channelId");
        settings.remove("youtube/channelTitle");
        refreshYouTubeSettings();
    });
    connect(youtubeSetupInstructionsButton, &QPushButton::clicked,
            this, []() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(
            QDir(QCoreApplication::applicationDirPath())
                .filePath("../docs/YOUTUBE_SYNC_SETUP.md")));
    });
}

void DriveManagerUI::setupOnboardingPage() {
    onboardingPage = new QWidget();
    onboardingPage->setObjectName("onboardingPage");
    onboardingPage->setProperty("responsivePage", true);
    auto *outer = new QVBoxLayout(onboardingPage);
    outer->setContentsMargins(24, 14, 24, 18);
    outer->addStretch(1);

    auto *centerRow = new QHBoxLayout();
    centerRow->addStretch(1);
    auto *card = new VidStoreXGlassFrame();
    card->setObjectName("onboardingCard");
    card->setProperty("vsxSurface", "raised");
    card->setMaximumWidth(920);
    card->setMinimumWidth(520);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(36, 24, 36, 26);
    cardLayout->setSpacing(12);

    auto *topRow = new QHBoxLayout();
    onboardingProgress = new VidStoreXOnboardingProgress();
    topRow->addWidget(onboardingProgress, 0, Qt::AlignVCenter);
    topRow->addStretch();
    onboardingSkipButton = new QPushButton();
    onboardingSkipButton->setObjectName("onboardingSkipButton");
    onboardingSkipButton->setProperty("vsxRole", "ghost");
    topRow->addWidget(onboardingSkipButton);
    cardLayout->addLayout(topRow);

    onboardingStack = new QStackedWidget();
    onboardingStack->setObjectName("onboardingStack");
    const QStringList titles{
        "Turn your file into videos",
        "Store the videos",
        "Paste the playlist. Get your file back."};
    const QStringList descriptions{
        "Choose a file and let Reliquary turn it into a resilient Video Set.",
        "Upload the videos created by Reliquary and place them in a single YouTube playlist.",
        "Reliquary downloads the videos, identifies the correct parts and rebuilds the original file."};
    const QStringList supporting{
        "Large files can be split across multiple videos automatically.",
        "Upload the videos\nUse Unlisted when possible\nWait for 1080p processing\nPlace all parts in one playlist",
        "Recovery is marked successful only after the reconstructed file is verified."};
    const auto modes = {
        VidStoreXFlowIllustration::Mode::Create,
        VidStoreXFlowIllustration::Mode::Store,
        VidStoreXFlowIllustration::Mode::Recover};
    int index = 0;
    for (const auto mode : modes) {
        auto *page = new QWidget();
        page->setObjectName(QStringLiteral("onboardingPage%1").arg(index + 1));
        auto *pageLayout = new QVBoxLayout(page);
        pageLayout->setContentsMargins(0, 2, 0, 2);
        pageLayout->setSpacing(10);
        auto *title = new QLabel(titles.at(index));
        title->setObjectName(QStringLiteral("onboardingTitle%1").arg(index + 1));
        title->setProperty("pageTitle", true);
        title->setProperty("i18nSource", titles.at(index));
        title->setWordWrap(true);
        auto *description = new QLabel(descriptions.at(index));
        description->setObjectName(
            QStringLiteral("onboardingDescription%1").arg(index + 1));
        description->setProperty("i18nSource", descriptions.at(index));
        description->setWordWrap(true);
        auto *illustration = new VidStoreXFlowIllustration(mode);
        illustration->setObjectName(
            QStringLiteral("onboardingIllustration%1").arg(index + 1));
        illustration->setMinimumHeight(140);
        illustration->setMaximumHeight(210);
        auto *support = new QLabel(supporting.at(index));
        support->setObjectName(
            QStringLiteral("onboardingSupporting%1").arg(index + 1));
        support->setProperty("i18nSource", supporting.at(index));
        support->setProperty(index == 1 ? "onboardingSteps" : "muted", true);
        support->setWordWrap(true);
        pageLayout->addWidget(title);
        pageLayout->addWidget(description);
        pageLayout->addWidget(illustration, 1);
        pageLayout->addWidget(support);
        onboardingTitles.push_back(title);
        onboardingDescriptions.push_back(description);
        onboardingSupportingLabels.push_back(support);
        onboardingIllustrations.push_back(illustration);
        onboardingStack->addWidget(page);
        ++index;
    }
    cardLayout->addWidget(onboardingStack, 1);

    auto *navigation = new QHBoxLayout();
    onboardingBackButton = new QPushButton();
    onboardingBackButton->setObjectName("onboardingBackButton");
    onboardingBackButton->setProperty("vsxRole", "ghost");
    onboardingNextButton = new QPushButton();
    onboardingNextButton->setObjectName("onboardingNextButton");
    onboardingNextButton->setProperty("vsxRole", "primary");
    onboardingNextButton->setDefault(true);
    navigation->addWidget(onboardingBackButton);
    navigation->addStretch();
    navigation->addWidget(onboardingNextButton);
    cardLayout->addLayout(navigation);
    auto *authorRow = new QHBoxLayout();
    onboardingAuthorLabel = new QLabel();
    onboardingAuthorLabel->setObjectName("onboardingAuthorLabel");
    onboardingAuthorLabel->setProperty("muted", true);
    onboardingLinkedInButton = new QPushButton();
    onboardingLinkedInButton->setObjectName("onboardingLinkedInButton");
    onboardingLinkedInButton->setProperty("vsxRole", "ghost");
    onboardingLinkedInButton->setProperty(
        "externalUrl", vidstorex::branding::linkedInUrl().toString());
    authorRow->addWidget(onboardingAuthorLabel);
    authorRow->addStretch();
    authorRow->addWidget(onboardingLinkedInButton);
    cardLayout->addLayout(authorRow);

    centerRow->addWidget(card, 1);
    centerRow->addStretch(1);
    outer->addLayout(centerRow);
    outer->addStretch(1);
    mainTabs->addTab(onboardingPage, QStringLiteral("Getting Started"));

    connect(onboardingSkipButton, &QPushButton::clicked,
            this, &DriveManagerUI::completeOnboarding);
    connect(onboardingBackButton, &QPushButton::clicked, this, [this]() {
        setOnboardingPage(onboardingStack->currentIndex() - 1);
    });
    connect(onboardingNextButton, &QPushButton::clicked, this, [this]() {
        if (onboardingStack->currentIndex() >= 2)
            completeOnboarding();
        else
            setOnboardingPage(onboardingStack->currentIndex() + 1);
    });
    connect(onboardingLinkedInButton, &QPushButton::clicked, this, [this]() {
        if (!vidstorex::branding::openLinkedInProfile())
            QMessageBox::warning(this, tr("Open link"),
                tr("The LinkedIn profile could not be opened safely."));
    });
    setOnboardingPage(0);
}

bool DriveManagerUI::canOpenOnboarding() const {
    const bool childProcessRunning =
        (videoSetProcess && videoSetProcess->state() != QProcess::NotRunning) ||
        (videoSetDownloadProcess &&
         videoSetDownloadProcess->state() != QProcess::NotRunning) ||
        (testLabProcess && testLabProcess->state() != QProcess::NotRunning) ||
        (youtubeReadinessProcess &&
         youtubeReadinessProcess->state() != QProcess::NotRunning);
    return !isOperationRunning && !videoSetOperationProgress.view().is_busy &&
           !childProcessRunning;
}

void DriveManagerUI::updateOnboardingAvailability() {
    if (!settingsShowOnboardingButton) return;
    const bool available = canOpenOnboarding();
    settingsShowOnboardingButton->setEnabled(available);
    settingsShowOnboardingButton->setToolTip(available ? QString() : tr(
        "Getting Started cannot be opened while an operation is running."));
    if (gettingStartedAction) gettingStartedAction->setEnabled(available);
}

void DriveManagerUI::showOnboarding() {
    if (!onboardingPage || !canOpenOnboarding()) return;
    setOnboardingPage(0);
    mainTabs->setCurrentWidget(onboardingPage);
    updateNavigationVisuals();
    onboardingSkipButton->setFocus(Qt::OtherFocusReason);
}

void DriveManagerUI::showBrandIntro() {
    if (brandIntroOverlay) return;
    const QString definition = uiLanguage ==
            QLatin1String(vidstorex_ui::kTurkishLanguage)
        ? QString::fromUtf8(vidstorex::branding::kDefinitionTurkish)
        : QString::fromLatin1(vidstorex::branding::kDefinitionEnglish);
    try {
        brandIntroOverlay = new BrandIntroOverlay(definition, this);
        brandIntroOverlay->setGeometry(rect());
        brandIntroOverlay->setFinishedCallback(
            [this]() { completeBrandIntro(); });
        brandIntroOverlay->show();
        brandIntroOverlay->raise();
        QTimer::singleShot(0, brandIntroOverlay, [this]() {
            if (brandIntroOverlay) brandIntroOverlay->start();
        });
    } catch (...) {
        qWarning() << "Reliquary brand intro could not be initialized; "
                      "continuing without it";
        if (brandIntroOverlay) brandIntroOverlay->deleteLater();
        brandIntroOverlay = nullptr;
        completeBrandIntro();
    }
}

void DriveManagerUI::completeBrandIntro() {
    brandIntroOverlay = nullptr;
    QSettings settings;
    settings.setValue("ui/brandIntroVersion",
                      vidstorex::branding::kBrandIntroVersion);
    settings.sync();
    if (settings.value("ui/onboardingVersion", 0).toInt() <
        vidstorex::branding::kOnboardingVersion)
        showOnboarding();
    else
        showVideoSetHome();
}

void DriveManagerUI::setOnboardingPage(const int page) {
    if (!onboardingStack) return;
    const int resolved = qBound(0, page, onboardingStack->count() - 1);
    onboardingStack->setCurrentIndex(resolved);
    onboardingProgress->setCurrentPage(resolved);
    onboardingProgress->setAccessibleName(tr("Getting started progress"));
    onboardingProgress->setAccessibleDescription(tr("Page %1 of 3")
        .arg(resolved + 1));
    onboardingBackButton->setVisible(resolved > 0);
    onboardingNextButton->setText(
        resolved == 2 ? tr("Start Using Reliquary") : tr("Continue"));
    onboardingNextButton->setAccessibleName(onboardingNextButton->text());
    onboardingNextButton->setAccessibleDescription(resolved == 2
        ? tr("Complete Getting Started and open Home.")
        : tr("Open the next Getting Started page."));
    onboardingNextButton->setFocus(Qt::OtherFocusReason);
}

void DriveManagerUI::completeOnboarding() {
    QSettings settings;
    settings.setValue("ui/onboardingVersion",
                      vidstorex::branding::kOnboardingVersion);
    settings.sync();
    showVideoSetHome();
}

void DriveManagerUI::setupApplicationNavigation() {
    applicationHeader = new VidStoreXGlassFrame();
    static_cast<VidStoreXGlassFrame *>(applicationHeader)->setSurface(
        VidStoreXGlassFrame::Surface::Chrome);
    applicationHeader->setObjectName("applicationHeader");
    applicationHeader->setProperty("surface", true);
    applicationHeader->setSizePolicy(QSizePolicy::Expanding,
                                     QSizePolicy::Fixed);
    auto *layout = new QHBoxLayout(applicationHeader);
    layout->setContentsMargins(
        vidstorex_ui::Spacing::Lg, 6,
        vidstorex_ui::Spacing::Lg, vidstorex_ui::Spacing::Xs);
    layout->setSpacing(vidstorex_ui::Spacing::Xs);

    brandLabel = new QLabel(
        QString::fromLatin1(vidstorex::branding::kProductName));
    brandLabel->setObjectName("brandLabel");
    brandLabel->setProperty("brand", true);
    brandSubtitleLabel = new QLabel();
    brandSubtitleLabel->setObjectName("brandSubtitle");
    brandSubtitleLabel->setWordWrap(false);
    brandSubtitleLabel->setProperty("muted", true);
    layout->addWidget(brandLabel);
    auto *brandRail = new VidStoreXSignalRail();
    brandRail->setObjectName("brandSignalRail");
    brandRail->setFixedWidth(84);
    layout->addWidget(brandRail);
    layout->addWidget(brandSubtitleLabel);
    layout->addSpacing(vidstorex_ui::Spacing::Sm);
    homeNavigationButton = new QPushButton();
    homeNavigationButton->setObjectName("homeNavigationButton");
    createNavigationButton = new QPushButton();
    createNavigationButton->setObjectName("createNavigationButton");
    recoverNavigationButton = new QPushButton();
    recoverNavigationButton->setObjectName("recoverNavigationButton");
    recentNavigationButton = new QPushButton();
    recentNavigationButton->setObjectName("recentNavigationButton");
    advancedNavigationButton = new QToolButton();
    advancedNavigationButton->setObjectName("advancedNavigationButton");
    advancedNavigationButton->setPopupMode(QToolButton::InstantPopup);
    advancedNavigationButton->setArrowType(Qt::DownArrow);
    advancedNavigationButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    settingsNavigationButton = new QPushButton();
    settingsNavigationButton->setObjectName("settingsNavigationButton");
    languageCombo = new QComboBox();
    languageCombo->setObjectName("uiLanguageCombo");
    languageCombo->addItem(QStringLiteral("English"), QStringLiteral("en"));
    languageCombo->addItem(QString::fromUtf8("Türkçe"), QStringLiteral("tr"));

    const auto navIcon = [this](const vidstorex_ui::NavigationSymbol symbol) {
        return vidstorex_ui::navigationIcon(symbol, palette());
    };
    homeNavigationButton->setIcon(navIcon(vidstorex_ui::NavigationSymbol::Home));
    createNavigationButton->setIcon(navIcon(vidstorex_ui::NavigationSymbol::Create));
    recoverNavigationButton->setIcon(navIcon(vidstorex_ui::NavigationSymbol::Recover));
    recentNavigationButton->setIcon(navIcon(vidstorex_ui::NavigationSymbol::Recent));
    settingsNavigationButton->setIcon(navIcon(vidstorex_ui::NavigationSymbol::Settings));

    auto *advancedMenu = new QMenu(advancedNavigationButton);
    auto *advancedLandingAction = advancedMenu->addAction(
        QStringLiteral("Advanced Tools"));
    advancedLandingAction->setObjectName("advancedLandingAction");
    advancedMenu->addSeparator();
    auto *testLabAction = advancedMenu->addAction(
        QStringLiteral("YouTube Test Lab"));
    testLabAction->setObjectName("advancedTestLabAction");
    auto *capacityAction = advancedMenu->addAction(
        QStringLiteral("Capacity Lab"));
    capacityAction->setObjectName("advancedCapacityLabAction");
    auto *classicAction = advancedMenu->addAction(
        QStringLiteral("Classic Video Set Tools"));
    classicAction->setObjectName("advancedClassicVideoSetAction");
    advancedMenu->addSeparator();
    auto *experimentalHeading = advancedMenu->addAction(
        QStringLiteral("Experimental"));
    experimentalHeading->setObjectName("advancedExperimentalHeading");
    experimentalHeading->setEnabled(false);
    auto *youtubeSyncAction = advancedMenu->addAction(
        QStringLiteral("YouTube Sync (Experimental)"));
    youtubeSyncAction->setObjectName("advancedYouTubeSyncAction");
    advancedNavigationButton->setMenu(advancedMenu);

    layout->addWidget(homeNavigationButton);
    layout->addWidget(createNavigationButton);
    layout->addWidget(recoverNavigationButton);
    layout->addWidget(recentNavigationButton);
    layout->addStretch();
    layout->addWidget(advancedNavigationButton);
    layout->addWidget(settingsNavigationButton);
    auto *languageLabel = new QLabel();
    languageLabel->setObjectName("headerLanguageLabel");
    languageLabel->setVisible(false);
    layout->addWidget(languageLabel);
    layout->addWidget(languageCombo);

    connect(homeNavigationButton, &QPushButton::clicked,
            this, &DriveManagerUI::showVideoSetHome);
    connect(createNavigationButton, &QPushButton::clicked,
            this, &DriveManagerUI::showVideoSetCreate);
    connect(recoverNavigationButton, &QPushButton::clicked,
            this, &DriveManagerUI::showVideoSetRecover);
    connect(recentNavigationButton, &QPushButton::clicked,
            this, &DriveManagerUI::showVideoSetRecent);
    connect(settingsNavigationButton, &QPushButton::clicked,
            this, [this]() { mainTabs->setCurrentWidget(settingsPage); });
    connect(mainTabs, &QTabWidget::currentChanged,
            this, [this]() {
        updateNavigationVisuals();
        updateOnboardingAvailability();
    });
    connect(videoSetAssistantStack, &QStackedWidget::currentChanged,
            this, [this](const int page) {
        if (page >= kCreateSourcePage && page <= kCreateUploadPage)
            videoSetLastCreatePage = page;
        else if (page >= kRecoverDownloadPage &&
                 page <= kRecoverDonePage)
            videoSetLastRecoverPage = page;
        if (videoSetWizardActionStack &&
            page >= 0 && page < videoSetWizardActionStack->count())
            videoSetWizardActionStack->setCurrentIndex(page);
        updateWizardActionBarVisibility();
        renderVideoSetActivity();
        updateNavigationVisuals();
    });
    connect(languageCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](const int index) {
        setUiLanguage(languageCombo->itemData(index).toString());
    });
    const auto showAdvancedPage = [this](QWidget *page) {
        mainTabs->setCurrentWidget(page);
        if (auto *scroll = qobject_cast<QScrollArea *>(page))
            scroll->verticalScrollBar()->setValue(0);
        updateNavigationVisuals();
    };
    connect(advancedNavigationButton, &QToolButton::clicked,
            this, [this, showAdvancedPage]() {
        showAdvancedPage(advancedLandingPage);
    });
    connect(advancedLandingAction, &QAction::triggered,
            this, [this, showAdvancedPage]() {
        showAdvancedPage(advancedLandingPage);
    });
    connect(testLabAction, &QAction::triggered,
            this, [this, showAdvancedPage]() {
        showAdvancedPage(testLabPage);
    });
    connect(capacityAction, &QAction::triggered,
            this, [this, showAdvancedPage]() {
        showAdvancedPage(capacityLabPage);
    });
    connect(youtubeSyncAction, &QAction::triggered,
            this, [this, showAdvancedPage]() {
        showAdvancedPage(youtubeSyncPage);
    });
    connect(classicAction, &QAction::triggered,
            this, [this, showAdvancedPage]() {
        showAdvancedPage(classicToolsPage);
        videoSetClassicToolsGroup->setFocus();
    });

    advancedNavigationButton->setVisible(
        showAdvancedToolsCheckBox->isChecked());

    for (auto *button : {homeNavigationButton, createNavigationButton,
                         recoverNavigationButton, recentNavigationButton,
                         settingsNavigationButton})
        button->setProperty("nav", true);
    advancedNavigationButton->setProperty("nav", true);
    applySemanticVisualRoles();
    vidstorex_ui::applyTheme(centralWidget);
    // Item heights are cached by QListWidget. Measure only after the theme
    // supplies the final label fonts and badge padding, including on first run.
    refreshRecentVideoSets();
    updateNavigationVisuals();

    const int languageIndex = languageCombo->findData(uiLanguage);
    {
        const QSignalBlocker blocker(languageCombo);
        languageCombo->setCurrentIndex(languageIndex >= 0 ? languageIndex : 0);
    }
    {
        const QSignalBlocker blocker(settingsLanguageCombo);
        settingsLanguageCombo->setCurrentIndex(
            languageIndex >= 0 ? languageIndex : 0);
    }
    QWidget::setTabOrder(onboardingSkipButton, onboardingBackButton);
    QWidget::setTabOrder(onboardingBackButton, onboardingNextButton);
    updateOnboardingAvailability();
}

void DriveManagerUI::applySemanticVisualRoles() {
    const auto role = [](QWidget *widget, const char *value) {
        if (widget) widget->setProperty("vsxRole", value);
    };
    for (auto *button : {videoSetWelcomeCreateButton,
                         videoSetWelcomeRecoverButton,
                         videoSetSourceContinueButton,
                         videoSetModeContinueButton,
                         videoSetCreateVideosButton,
                         videoSetProgressContinueButton,
                         videoSetProgressResumeButton,
                         videoSetUploadedButton,
                         videoSetDownloadButton,
                         videoSetAssistantRecoverButton,
                         videoSetOpenRecoveredButton,
                         videoSetRecentContinueButton,
                         videoSetRecentFullContinueButton})
        role(button, "primary");
    for (auto *button : {videoSetAssistantInputBrowseButton,
                         videoSetAssistantOutputBrowseButton,
                         videoSetProgressOpenFolderButton,
                         videoSetCreateResultCardButton,
                         videoSetRecoveryResultCardButton,
                         videoSetOpenVideosButton,
                         videoSetOpenYouTubeButton,
                         videoSetOpenChecklistButton,
                         videoSetSelectYtDlpButton,
                         videoSetManualReturnedButton,
                         videoSetAssistantScanButton,
                         videoSetOpenReturnedButton,
                         videoSetRecentOpenFolderButton,
                         videoSetRecentFullOpenFolderButton,
                         videoSetOpenSetFolderButton,
                         settingsShowOnboardingButton})
        role(button, "secondary");
    role(videoSetOpenVideosButton, "primary");
    role(videoSetProgressOpenFolderButton, "primary");
    role(videoSetProgressContinueButton, "ghost");
    for (auto *button : {videoSetCopyShaButton,
                         videoSetReturnHomeButton,
                         videoSetRecentRemoveButton,
                         videoSetRecentFullRemoveButton})
        role(button, "ghost");
    role(videoSetAssistantCancelButton, "danger");
    role(videoSetActivityRetryButton, "secondary");
    role(videoSetWelcomeRecoverButton, "ghost");
    role(videoSetCreateCard, "actionCard");
    role(videoSetRecoverCard, "actionCard");
    role(videoSetResilientCard, "profileCard");
    role(videoSetHighCapacityCard, "profileCard");
    role(videoSetRecentGroup, "section");
    if (videoSetTechnicalLogButton)
        videoSetTechnicalLogButton->setProperty("vsxRole", "ghost");
    if (videoSetAdvancedSettingsButton)
        videoSetAdvancedSettingsButton->setProperty("vsxRole", "ghost");
}

void DriveManagerUI::updateNavigationVisuals() {
    if (!mainTabs || !videoSetAssistantStack) return;
    const bool onboarding = mainTabs->currentWidget() == onboardingPage;
    const bool assistant = mainTabs->currentWidget() == videoSetPage;
    const int page = videoSetAssistantStack->currentIndex();
    const auto selected = [](QWidget *widget, const bool value) {
        if (!widget) return;
        widget->setProperty("selected", value);
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
    };
    selected(homeNavigationButton, assistant && page == kHomePage);
    selected(createNavigationButton, assistant &&
        page >= kCreateSourcePage && page <= kRecoverDownloadPage);
    selected(recoverNavigationButton, assistant &&
        page >= kRecoverSetupPage && page <= kRecoverDonePage);
    selected(recentNavigationButton, assistant && page == kRecentPage);
    selected(settingsNavigationButton,
             mainTabs->currentWidget() == settingsPage);
    selected(advancedNavigationButton,
             mainTabs->currentWidget() == advancedLandingPage ||
             mainTabs->currentWidget() == classicToolsPage ||
             mainTabs->currentWidget() == testLabPage ||
             mainTabs->currentWidget() == capacityLabPage ||
             mainTabs->currentWidget() == youtubeSyncPage);
    for (auto *button : {homeNavigationButton, createNavigationButton,
                         recoverNavigationButton, recentNavigationButton,
                         settingsNavigationButton})
        button->setEnabled(!onboarding);
    advancedNavigationButton->setEnabled(!onboarding);
}

void DriveManagerUI::showVideoSetHome() {
    mainTabs->setCurrentWidget(videoSetPage);
    videoSetAssistantStack->setCurrentIndex(kHomePage);
    refreshRecentVideoSets();
    videoSetStepIndicator->setVisible(false);
    videoSetPrimaryMessage->setVisible(false);
    videoSetActivityPanel->setVisible(false);
    updateNavigationVisuals();
}

void DriveManagerUI::showVideoSetRecent() {
    mainTabs->setCurrentWidget(videoSetPage);
    videoSetAssistantStack->setCurrentIndex(kRecentPage);
    refreshRecentVideoSets();
    videoSetStepIndicator->setVisible(false);
    videoSetPrimaryMessage->setVisible(false);
    renderVideoSetActivity();
    updateNavigationVisuals();
    if (videoSetRecentFullList) {
        videoSetRecentFullList->setFocus();
        if (videoSetRecentFullList->count() > 0)
            videoSetRecentFullList->setCurrentRow(0);
    }
}

void DriveManagerUI::showVideoSetCreate() {
    const auto &operation = videoSetOperationProgress.view();
    if (operation.is_busy) {
        mainTabs->setCurrentWidget(videoSetPage);
        const bool owned = video_set_workflow::operation_domain(
            operation.operation_type) ==
            video_set_workflow::OperationDomain::Create;
        videoSetAssistantStack->setCurrentIndex(owned
            ? operation.operation_type ==
                    video_set_workflow::OperationType::Plan
                ? kCreatePlanPage : kCreateProgressPage
            : kCreateSourcePage);
        updateVideoSetAssistant();
        return;
    }
    if (videoSetWorkflow.view().path == video_set_workflow::Path::Create) {
        mainTabs->setCurrentWidget(videoSetPage);
        int page = videoSetLastCreatePage;
        const auto state = videoSetWorkflow.view().state;
        if (state == video_set_workflow::State::Planning)
            page = kCreatePlanPage;
        else if (state == video_set_workflow::State::Encoding ||
                 state == video_set_workflow::State::EncodingPaused ||
                 state == video_set_workflow::State::LocallyVerified)
            page = kCreateProgressPage;
        else if (state == video_set_workflow::State::AwaitingUpload)
            page = kCreateUploadPage;
        videoSetAssistantStack->setCurrentIndex(page);
        updateVideoSetAssistant();
        return;
    }
    videoSetWorkflow.reset();
    videoSetWorkflow.choose_create();
    videoSetCreateCompletedAt = {};
    videoSetHighCapacityRadio->setChecked(true);
    videoSetWorkflow.select_profile("high-capacity", "538F2B009FAB");
    const QFileInfo selectedSource(videoSetAssistantInputEdit->text());
    if (selectedSource.exists() && selectedSource.isFile() &&
        selectedSource.isReadable()) {
        videoSetWorkflow.select_source(
            selectedSource.fileName().toStdString(),
            static_cast<uint64_t>(selectedSource.size()));
    }
    videoSetPlanningInputKey.clear();
    videoSetPlannedInputKey.clear();
    videoSetAssistantStack->setCurrentIndex(kCreateSourcePage);
    mainTabs->setCurrentWidget(videoSetPage);
    updateVideoSetAssistant();
    updateNavigationVisuals();
}

void DriveManagerUI::showVideoSetRecover() {
    const auto &operation = videoSetOperationProgress.view();
    if (operation.is_busy) {
        mainTabs->setCurrentWidget(videoSetPage);
        const bool owned = video_set_workflow::operation_domain(
            operation.operation_type) ==
            video_set_workflow::OperationDomain::Recover;
        int page = kRecoverSetupPage;
        if (owned && (operation.operation_type ==
                          video_set_workflow::OperationType::Recover ||
                      operation.operation_type ==
                          video_set_workflow::OperationType::FinalHash ||
                      operation.operation_type ==
                          video_set_workflow::OperationType::Finalize))
            page = kRecoverProgressPage;
        videoSetAssistantStack->setCurrentIndex(page);
        updateVideoSetAssistant();
        return;
    }
    if (videoSetWorkflow.view().path == video_set_workflow::Path::Recover) {
        mainTabs->setCurrentWidget(videoSetPage);
        videoSetAssistantStack->setCurrentIndex(videoSetLastRecoverPage);
        updateVideoSetAssistant();
        return;
    }
    if (videoSetWorkflow.view().path == video_set_workflow::Path::Create) {
        mainTabs->setCurrentWidget(videoSetPage);
        videoSetAssistantStack->setCurrentIndex(kRecoverSetupPage);
        updateVideoSetAssistant();
        updateNavigationVisuals();
        return;
    }
    videoSetWorkflow.reset();
    videoSetWorkflow.choose_recover();
    videoSetRecoveryCompletedAt = {};
    videoSetRecoveredProfileName.clear();
    videoSetRecoveredSetId.clear();
    videoSetRecoveryFromYouTube = false;
    videoSetAssistantStack->setCurrentIndex(kRecoverSetupPage);
    mainTabs->setCurrentWidget(videoSetPage);
    updateVideoSetAssistant();
    updateNavigationVisuals();
}

QString DriveManagerUI::translatedWorkflowText(
    const std::string &english) const {
    if (english.empty()) return {};
    return QCoreApplication::translate("DriveManagerUI", english.c_str());
}

QString DriveManagerUI::currentVideoSetPlanInputKey() const {
    if (!videoSetAssistantInputEdit || !videoSetAssistantOutputEdit ||
        !videoSetHighCapacityRadio || !videoSetAssistantTargetSpin ||
        !videoSetAssistantMaximumSizeSpin || !videoSetAssistantReserveSpin)
        return {};
    const QFileInfo source(videoSetAssistantInputEdit->text());
    if (!source.exists() || !source.isFile()) return {};
    QString sourcePath = source.canonicalFilePath();
    if (sourcePath.isEmpty()) sourcePath = source.absoluteFilePath();
    const QString output = QDir::cleanPath(QFileInfo(
        videoSetAssistantOutputEdit->text().trimmed()).absoluteFilePath());
    const QByteArray identity = QString(
        "%1\n%2\n%3\n%4\n%5\n%6\n%7\n%8")
        .arg(sourcePath)
        .arg(source.size())
        .arg(source.lastModified().toMSecsSinceEpoch())
        .arg(output)
        .arg(videoSetHighCapacityRadio->isChecked()
                 ? QStringLiteral("high-capacity")
                 : QStringLiteral("resilient"))
        .arg(videoSetAssistantTargetSpin->value())
        .arg(videoSetAssistantMaximumSizeSpin->value())
        .arg(videoSetAssistantReserveSpin->value(), 0, 'f', 4)
        .toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(
        identity, QCryptographicHash::Sha256).toHex());
}

bool DriveManagerUI::currentVideoSetPlanMatches() const {
    return videoSetWorkflow.view().state ==
               video_set_workflow::State::Planned &&
           !videoSetPlannedInputKey.isEmpty() &&
           videoSetPlannedInputKey == currentVideoSetPlanInputKey();
}

video_set_workflow::PresentationPage
DriveManagerUI::currentOperationPresentationPage() const noexcept {
    if (!mainTabs || mainTabs->currentWidget() != videoSetPage ||
        !videoSetAssistantStack)
        return video_set_workflow::PresentationPage::None;
    switch (videoSetAssistantStack->currentIndex()) {
        case kCreateSourcePage:
            return video_set_workflow::PresentationPage::CreateSource;
        case kCreateModePage:
            return video_set_workflow::PresentationPage::CreateMode;
        case kCreatePlanPage:
            return video_set_workflow::PresentationPage::CreatePlan;
        case kCreateProgressPage:
            return video_set_workflow::PresentationPage::CreateProgress;
        case kRecoverDownloadPage:
            return video_set_workflow::PresentationPage::RecoverDownload;
        case kRecoverSetupPage:
            return video_set_workflow::PresentationPage::RecoverSetup;
        case kRecoverProgressPage:
            return video_set_workflow::PresentationPage::RecoverProgress;
        default:
            return video_set_workflow::PresentationPage::None;
    }
}

void DriveManagerUI::updateWizardActionBarVisibility() {
    if (!videoSetWizardActionBar || !videoSetWizardActionStack) return;
    updateWorkflowScroll();
    auto *page = videoSetWizardActionStack->currentWidget();
    bool hasVisibleAction = page && page->property("hasActions").toBool();
    if (hasVisibleAction) {
        hasVisibleAction = false;
        for (auto *button : page->findChildren<QAbstractButton *>()) {
            if (!button->isHidden()) {
                hasVisibleAction = true;
                break;
            }
        }
    }
    const auto &operation = videoSetOperationProgress.view();
    if (operation.is_busy && !video_set_workflow::should_present_operation(
            currentOperationPresentationPage(), operation,
            currentVideoSetPlanInputKey() == videoSetPlanningInputKey))
        hasVisibleAction = false;
    videoSetWizardActionBar->setVisible(hasVisibleAction);
}

void DriveManagerUI::updateWorkflowScroll() {
    if (!videoSetAssistantScrollArea || !videoSetAssistantStack) return;
    auto *page = videoSetAssistantStack->currentWidget();
    if (!page || !page->layout()) return;
    const int width = videoSetAssistantScrollArea->viewport()->width();
    if (width <= 0) return;
    // A vertical scrollbar reduces the viewport after a DPI/size change.
    // Keep the stacked pages inside that viewport rather than the old task width.
    videoSetAssistantStack->setFixedWidth(width);
    if (videoSetAssistantStack->layout()) videoSetAssistantStack->layout()->activate();
    auto *layout = page->layout();
    layout->activate();
    const int requiredHeight = qMax(layout->totalMinimumSize().height(),
                                   layout->minimumHeightForWidth(width));
    videoSetAssistantStack->setMinimumHeight(requiredHeight);
}

void DriveManagerUI::setUiLanguage(const QString &language,
                                   const bool persist) {
    const QString resolved = vidstorex_ui::resolve_language(
        language, QLocale::system().name());
    const int assistantPage = videoSetAssistantStack
        ? videoSetAssistantStack->currentIndex() : -1;
    QWidget *topPage = mainTabs ? mainTabs->currentWidget() : nullptr;

    if (uiTranslator) qApp->removeTranslator(uiTranslator);
    uiTranslationLoaded = false;
    uiLanguage = resolved;
    if (uiLanguage == QLatin1String(vidstorex_ui::kTurkishLanguage) &&
        uiTranslator) {
        uiTranslationLoaded = uiTranslator->load(
            QStringLiteral(":/i18n/vidstorex_tr.qm"));
        if (uiTranslationLoaded) qApp->installTranslator(uiTranslator);
    }
    setProperty("uiLanguage", uiLanguage);
    setProperty("uiTranslationLoaded", uiTranslationLoaded);
    if (persist) QSettings().setValue("ui/language", uiLanguage);

    if (languageCombo) {
        const QSignalBlocker blocker(languageCombo);
        const int index = languageCombo->findData(uiLanguage);
        languageCombo->setCurrentIndex(index >= 0 ? index : 0);
    }
    if (settingsLanguageCombo) {
        const QSignalBlocker blocker(settingsLanguageCombo);
        const int index = settingsLanguageCombo->findData(uiLanguage);
        settingsLanguageCombo->setCurrentIndex(index >= 0 ? index : 0);
    }
    if (centralWidget) {
        retranslateUserInterface();
        refreshRecentVideoSets();
        updateVideoSetAssistant();
        if (videoSetAssistantStack && assistantPage >= 0) {
            videoSetAssistantStack->setCurrentIndex(assistantPage);
            if (assistantPage == 0) {
                videoSetStepIndicator->setVisible(false);
                videoSetPrimaryMessage->setVisible(false);
                videoSetActivityPanel->setVisible(false);
            }
        }
        if (mainTabs && topPage) mainTabs->setCurrentWidget(topPage);
    }
}

void DriveManagerUI::retranslateUserInterface() {
    setWindowTitle(QString::fromLatin1(vidstorex::branding::kProductName));
    if (!centralWidget) return;

    const auto translateStored = [this](QObject *root) {
        if (!root) return;
        const auto widgets = root->findChildren<QWidget *>();
        for (auto *widget : widgets) {
            const QString source = widget->property("i18nSource").toString();
            if (!source.isEmpty()) {
                const QString translated = QCoreApplication::translate(
                    "DriveManagerUI", source.toUtf8().constData());
                if (auto *button = qobject_cast<QAbstractButton *>(widget))
                    button->setText(translated);
                else if (auto *label = qobject_cast<QLabel *>(widget))
                    label->setText(translated);
                else if (auto *group = qobject_cast<QGroupBox *>(widget))
                    group->setTitle(translated);
            }
            const QString placeholder =
                widget->property("i18nPlaceholder").toString();
            if (!placeholder.isEmpty()) {
                if (auto *edit = qobject_cast<QLineEdit *>(widget))
                    edit->setPlaceholderText(QCoreApplication::translate(
                        "DriveManagerUI", placeholder.toUtf8().constData()));
            }
            const QStringList itemSources = widget->property("i18nItems").toStringList();
            if (itemSources.isEmpty()) continue;
            QStringList items;
            for (const auto &item : itemSources)
                items << QCoreApplication::translate("DriveManagerUI", item.toUtf8().constData());
            if (auto *combo = qobject_cast<QComboBox *>(widget)) {
                const QSignalBlocker blocker(combo);
                for (int i = 0; i < items.size(); ++i)
                    combo->setItemText(i, items.at(i));
            } else if (auto *table = qobject_cast<QTableWidget *>(widget)) {
                table->setHorizontalHeaderLabels(items);
            }
        }
    };
    translateStored(centralWidget);

    brandSubtitleLabel->setText(tr(
        "FILE → VIDEO → FILE · DIGITAL ARCHIVE"));
    homeNavigationButton->setText(tr("Home"));
    createNavigationButton->setText(tr("Create"));
    recoverNavigationButton->setText(tr("Recover"));
    recentNavigationButton->setText(tr("Recent"));
    advancedNavigationButton->setText(tr("Advanced"));
    settingsNavigationButton->setText(tr("Settings"));
    homeNavigationButton->setAccessibleName(homeNavigationButton->text());
    homeNavigationButton->setAccessibleDescription(tr(
        "Open the Video Set home screen without clearing current work."));
    createNavigationButton->setAccessibleName(createNavigationButton->text());
    createNavigationButton->setAccessibleDescription(tr(
        "Start a new guided Video Set creation workflow."));
    recoverNavigationButton->setAccessibleName(recoverNavigationButton->text());
    recoverNavigationButton->setAccessibleDescription(tr(
        "Choose videos or a set and recover the original file."));
    recentNavigationButton->setAccessibleName(recentNavigationButton->text());
    advancedNavigationButton->setAccessibleName(
        advancedNavigationButton->text());
    settingsNavigationButton->setAccessibleName(
        settingsNavigationButton->text());
    languageCombo->setAccessibleName(tr("User interface language"));
    settingsLanguageCombo->setAccessibleName(tr("User interface language"));
    if (auto *headerLanguage = applicationHeader->findChild<QLabel *>(
            "headerLanguageLabel"))
        headerLanguage->setVisible(false);

    settingsHeadingLabel->setText(tr("Settings"));
    settingsDescriptionLabel->setText(tr(
        "Manage language, storage, and advanced access. Changes apply immediately."));
    settingsLanguageLabel->setText(tr("Interface language:"));
    settingsOutputLabel->setText(tr("Default folder for created Video Sets:"));
    settingsOutputEdit->setAccessibleName(settingsOutputLabel->text());
    settingsOutputBrowseButton->setText(tr("Choose folder"));
    rememberRecentCheckBox->setText(tr("Remember recent Video Sets"));
    settingsOnboardingDescription->setText(tr(
        "Review the three-step guide to creating, storing, and recovering a file."));
    settingsShowOnboardingButton->setText(tr(
        "Show Getting Started Again"));
    showAdvancedToolsCheckBox->setText(tr("Show Advanced tools"));
    settingsAboutHeading->setText(
        QString::fromLatin1(vidstorex::branding::kProductName));
    settingsAboutVersion->setText(QStringLiteral("v%1").arg(
        QString::fromLatin1(ms_version())));
    settingsAboutDefinition->setText(tr(
        "A container for preserving something precious."));
    settingsAboutAuthor->setText(tr("Made by %1 • %2")
        .arg(QString::fromUtf8(vidstorex::branding::kAuthorName),
             QString::fromLatin1(vidstorex::branding::kAuthorAlias)));
    settingsLinkedInButton->setText(QStringLiteral("LinkedIn"));
    settingsLinkedInButton->setAccessibleName(tr(
        "Open Burhan Talha Yazıcı's LinkedIn profile"));
    onboardingSkipButton->setText(tr("Skip"));
    onboardingBackButton->setText(tr("Back"));
    onboardingAuthorLabel->setText(tr("Made by %1 • %2")
        .arg(QString::fromUtf8(vidstorex::branding::kAuthorName),
             QString::fromLatin1(vidstorex::branding::kAuthorAlias)));
    onboardingLinkedInButton->setText(tr("LinkedIn"));
    onboardingLinkedInButton->setAccessibleName(tr(
        "Open Burhan Talha Yazıcı's LinkedIn profile"));
    onboardingSkipButton->setAccessibleDescription(tr(
        "Complete Getting Started and open Home."));
    onboardingBackButton->setAccessibleDescription(tr(
        "Return to the previous Getting Started page."));
    setOnboardingPage(onboardingStack->currentIndex());
    onboardingProgress->setAccessibleName(tr("Getting started progress"));
    onboardingProgress->setAccessibleDescription(tr("Page %1 of 3")
        .arg(onboardingStack->currentIndex() + 1));
    for (int index = 0; index < onboardingStack->count(); ++index) {
        auto *page = onboardingStack->widget(index);
        page->setAccessibleName(onboardingTitles.at(index)->text());
        page->setAccessibleDescription(
            onboardingDescriptions.at(index)->text());
    }
    if (auto *action = applicationHeader->findChild<QAction *>(
            "advancedLandingAction"))
        action->setText(tr("Advanced Tools"));
    if (auto *action = applicationHeader->findChild<QAction *>(
            "advancedTestLabAction"))
        action->setText(tr("YouTube Test Lab"));
    if (auto *action = applicationHeader->findChild<QAction *>(
            "advancedCapacityLabAction"))
        action->setText(tr("Capacity Lab"));
    if (auto *action = applicationHeader->findChild<QAction *>(
            "advancedClassicVideoSetAction"))
        action->setText(tr("Classic Video Set Tools"));
    if (auto *action = applicationHeader->findChild<QAction *>(
            "advancedExperimentalHeading"))
        action->setText(tr("Experimental"));
    if (auto *action = applicationHeader->findChild<QAction *>(
            "advancedYouTubeSyncAction"))
        action->setText(tr("YouTube Sync (Experimental)"));
    const auto setExperimentalLabel = [this](const char *name,
                                              const char *source) {
        if (auto *label = youtubeSyncPage->findChild<QLabel *>(name))
            label->setText(tr(source));
    };
    setExperimentalLabel("experimentalYouTubeConnectionLabel", "Connection:");
    setExperimentalLabel("experimentalYouTubeChannelLabel", "Channel:");
    setExperimentalLabel("experimentalYouTubeApiLabel", "API configuration:");
    setExperimentalLabel("experimentalYouTubeOAuthLabel",
                         "OAuth client configuration:");
    setExperimentalLabel("experimentalYouTubePrivacyLabel", "Upload default:");
    youtubeConnectButton->setText(tr("Connect YouTube"));
    youtubeDisconnectButton->setText(tr("Disconnect"));
    youtubeSetupInstructionsButton->setText(tr("Open setup instructions"));
    youtubeOAuthConfigBrowseButton->setText(tr("Choose..."));
    youtubeDefaultPrivacyCombo->setItemText(0, tr("Unlisted"));
    youtubeDefaultPrivacyCombo->setItemText(1, tr("Private"));
    youtubeDefaultPrivacyCombo->setItemText(2, tr("Public"));
    youtubePrivacyTitlesCheckBox->setText(tr("Privacy-friendly titles"));
    youtubeAutoDownloadCheckBox->setText(tr(
        "Download and verify after YouTube finishes processing"));
    const QSettings youtubeSettings;
    const bool youtubeConfigured = !youtubeOAuthConfigEdit->text().isEmpty() &&
        QFileInfo::exists(youtubeOAuthConfigEdit->text());
    const bool youtubeConnected = youtubeSettings.value(
        "youtube/connected", false).toBool();
    youtubeSyncApiStatusLabel->setText(youtubeConfigured
        ? tr("Ready")
        : tr("Missing — YouTube Sync is not configured for this build."));
    youtubeSyncConnectionLabel->setText(youtubeConnected
        ? tr("Connected") : tr("Not connected"));
    youtubeSyncChannelLabel->setText(youtubeConnected
        ? youtubeSettings.value("youtube/channelTitle",
              tr("Connected account")).toString()
        : tr("—"));
    if (auto *menu = menuBar()->findChild<QMenu *>("fileMenu"))
        menu->setTitle(tr("&File"));
    if (auto *menu = menuBar()->findChild<QMenu *>("toolsMenu"))
        menu->setTitle(tr("&Tools"));
    if (auto *menu = menuBar()->findChild<QMenu *>("helpMenu"))
        menu->setTitle(tr("&Help"));
    if (auto *action = menuBar()->findChild<QAction *>("exitAction"))
        action->setText(tr("E&xit"));
    if (auto *action = menuBar()->findChild<QAction *>("clearLogsAction"))
        action->setText(tr("&Clear Logs"));
    if (gettingStartedAction)
        gettingStartedAction->setText(tr("Getting Started"));
    if (auto *action = menuBar()->findChild<QAction *>("aboutAction"))
        action->setText(tr("&About"));
    if (permanentStatus) permanentStatus->setText(tr("Ready"));
    updateOnboardingAvailability();

    videoSetIntroLabel->setText(tr(
        "<b>Video Set Assistant</b><br>Create resilient videos or recover an original file with a guided workflow. Advanced technical controls stay available separately."));
    videoSetValidationLabel->setText(tr(
        "<b>Tested with real YouTube processing</b><br>6/6 single-video exact recoveries and 4/4 Video Set parts with an exact full-file SHA-256. Results describe the tested configuration and are not a guarantee for every future upload."));

    const QStringList headings{
        tr("Your archive"),
        tr("Choose your file"),
        tr("Choose a mode"),
        tr("Review and create videos"),
        tr("Create and verify videos"),
        tr("Upload to YouTube"),
        tr("Download YouTube's processed copies"),
        tr("Check parts and recover"),
        tr("Recover and verify the file"),
        tr("Done"),
        tr("Recent")};
    const QStringList subtitles{
        tr("Create a video set or recover an existing file."),
        tr("Choose the file you want to turn into videos. Any file type is supported; the source is never moved, modified, or deleted."),
        tr("Choose how you want to balance reliability and video count."),
        tr("Reliquary calculates real packet, frame, repair, and capacity values before creating any video."),
        tr("Each completed part is decoded and checked locally before it is accepted."),
        tr("Upload your Reliquary videos to YouTube and add them to one playlist."),
        tr("Paste the playlist link, or choose the returned videos manually."),
        tr("Use a YouTube playlist for automatic recovery, or check local videos before recovering the file."),
        tr("Reliquary verifies every part and the final full-file SHA-256 before publishing the recovered file."),
        tr("The recovered file passed full-file SHA-256 verification."),
        tr("Quickly return to your recently created and recovered Video Sets.")};
    for (int index = 0; index < videoSetAssistantPageHeadings.size() &&
                            index < headings.size(); ++index)
        videoSetAssistantPageHeadings[index]->setText(headings[index]);
    for (int index = 0; index < videoSetAssistantPageSubtitles.size() &&
                            index < subtitles.size(); ++index)
        videoSetAssistantPageSubtitles[index]->setText(subtitles[index]);

    videoSetCreateCardTitle->setText(tr("Create a Video Set"));
    videoSetCreateCardDescription->setText(
        tr("Turn one file into one or more videos."));
    videoSetWelcomeCreateButton->setText(tr("New archive"));
    videoSetWelcomeCreateButton->setAccessibleName(videoSetWelcomeCreateButton->text());
    videoSetWelcomeCreateButton->setAccessibleDescription(
        tr("Turn one file into one or more videos."));
    videoSetCreateFlowLabel->setText(tr("SOURCE → VIDEO SET"));
    videoSetRecoverCardTitle->setText(tr("Recover a File"));
    videoSetRecoverCardDescription->setText(tr(
        "Rebuild the original file from downloaded Video Set videos."));
    videoSetWelcomeRecoverButton->setText(tr("Recover file"));
    videoSetWelcomeRecoverButton->setAccessibleName(videoSetWelcomeRecoverButton->text());
    videoSetWelcomeRecoverButton->setAccessibleDescription(tr(
        "Rebuild the original file from downloaded Video Set videos."));
    for (auto *button : {videoSetWelcomeCreateButton, videoSetWelcomeRecoverButton}) {
        button->ensurePolished();
        button->setMinimumWidth(button->minimumSizeHint().width());
    }
    videoSetRecoverFlowLabel->setText(tr("VIDEO → FILE"));
    videoSetTrustLabel->setText(tr("✓ Real YouTube tested"));
    videoSetTrustDetailsButton->setText(tr("Details"));
    videoSetRecentTitle->setText(tr("Recent Video Sets"));
    videoSetRecentContinueButton->setText(tr("Continue"));
    videoSetRecentOpenFolderButton->setText(tr("Open Folder"));
    videoSetRecentRemoveButton->setAccessibleName(
        tr("More recent set actions"));
    videoSetAssistantScanButton->setAccessibleName(tr("Check Videos"));
    videoSetAssistantScanButton->setAccessibleDescription(tr(
        "Inspect embedded Video Set information without rebuilding the original file."));
    videoSetAssistantRecoverButton->setAccessibleName(
        tr("Recover Original File"));
    videoSetAssistantRecoverButton->setAccessibleDescription(tr(
        "Rebuild the original file from all verified parts."));
    videoSetInstantPlaylistEdit->setAccessibleName(tr("YouTube playlist"));
    videoSetPlaylistUrlEdit->setAccessibleName(tr("YouTube playlist"));
    videoSetAssistantInputEdit->setAccessibleName(tr("Source file"));
    videoSetAssistantOutputEdit->setAccessibleName(tr("Video Set output folder"));
    videoSetAssistantRecoveryInputEdit->setAccessibleName(tr("Set or videos:"));
    videoSetAssistantRecoveryOutputEdit->setAccessibleName(tr("Recovered file folder:"));

    videoSetResilientCard->setTitle(tr("Most Reliable"));
    videoSetHighCapacityCard->setTitle(tr("Fewer & Shorter Videos"));
    if (auto *badge = videoSetResilientCard->findChild<QLabel *>(
            "videoSetResilientBadge"))
        badge->setText(tr("More redundancy"));
    if (auto *badge = videoSetHighCapacityCard->findChild<QLabel *>(
            "videoSetHighCapacityBadge"))
        badge->setText(tr("Default · Real YouTube tested"));
    videoSetResilientDescription->setText(tr(
        "Usually more videos or a longer total duration. More room for changes introduced by video compression."));
    videoSetHighCapacityDescription->setText(tr(
        "Usually fewer videos or a shorter total duration. Stores more data in each frame."));
    videoSetResilientRadio->setAccessibleDescription(
        videoSetResilientDescription->text());
    videoSetHighCapacityRadio->setAccessibleDescription(
        videoSetHighCapacityDescription->text());
    videoSetAssistantInputBrowseButton->setText(
        QFileInfo(videoSetAssistantInputEdit->text()).isReadable()
            ? tr("Change") : tr("Choose file"));
    videoSetAdvancedSettingsButton->setText(tr("Advanced Settings"));
    videoSetPartDetailsButton->setText(
        videoSetPartDetailsButton->isChecked()
            ? tr("Hide part details") : tr("Show part details"));
    videoSetTechnicalLogButton->setText(
        videoSetTechnicalLogButton->isChecked()
            ? tr("Hide technical log") : tr("Show technical log"));
    videoSetActivityDetailsButton->setText(
        videoSetActivityDetailsButton->isChecked()
            ? tr("Hide details") : tr("Details"));
    videoSetSuccessLabel->setText(tr("Your file was recovered exactly."));
    videoSetDownloadButton->setText(tr("Download Processed Videos"));
    videoSetOpenRecoveredButton->setText(tr("Open File Location"));
    videoSetCreateResultCardButton->setText(tr("Save Result Card"));
    videoSetRecoveryResultCardButton->setText(tr("Save Result Card"));
    videoSetOpenSetFolderButton->setText(tr("Open Set Folder"));
    videoSetCopyShaButton->setText(tr("Copy SHA-256"));
    videoSetReturnHomeButton->setText(tr("Return Home"));
    videoSetAssistantCancelButton->setText(tr("Cancel safely"));
    videoSetAssistantCancelButton->setAccessibleName(tr(
        "Cancel current Video Set operation safely"));
    videoSetActivityRetryButton->setText(tr("Retry"));
    videoSetPlanSafetyLabel->setText(tr(
        "Estimates may differ from actual encoded sizes. The source file will not be modified. Final recovery is accepted only after SHA-256 verification."));
    videoSetClassicToolsGroup->setTitle(tr("Classic Video Set Tools"));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "videoSetTrustEvidenceAction"))
        action->setText(tr(
            "6/6 single-video exact · 4/4 set parts + full SHA-256 exact"));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "videoSetTrustCaveatAction"))
        action->setText(tr(
            "Measured results for the tested configuration; not an absolute guarantee."));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "recentShowManifestAction"))
        action->setText(tr("Technical details"));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "recentCopyManifestAction"))
        action->setText(tr("Copy manifest location"));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "recentOpenReportAction"))
        action->setText(tr("Open report"));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "recentRemoveAction"))
        action->setText(tr("Remove from list"));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "recentFullShowManifestAction"))
        action->setText(tr("Technical details"));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "recentFullCopyManifestAction"))
        action->setText(tr("Copy manifest location"));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "recentFullOpenReportAction"))
        action->setText(tr("Open report"));
    if (auto *action = videoSetPage->findChild<QAction *>(
            "recentFullRemoveAction"))
        action->setText(tr("Remove from list"));
    videoSetAssistantTargetSpin->setSuffix(tr(" seconds"));
    videoSetAssistantMaximumSizeSpin->setSuffix(
        tr(" MiB (0 disables cap)"));
    if (videoSetMaximumSizeSpin)
        videoSetMaximumSizeSpin->setSuffix(tr(" MiB (0 disables)"));
    if (videoSetProgress && videoSetProgress->property("idleFormat").toBool())
        videoSetProgress->setFormat(tr("Video Set idle"));
    videoSetAssistantTargetSpin->setToolTip(tr(
        "Preferred duration for each planned video; actual duration follows packet and frame boundaries."));
    videoSetAssistantMaximumSizeSpin->setToolTip(tr(
        "Optional actual-size ceiling. Set 0 to disable the ceiling."));
    videoSetAssistantReserveSpin->setToolTip(tr(
        "Keeps capacity in reserve so estimates do not use the absolute limit."));
    videoSetAdvancedProfileLabel->setToolTip(tr(
        "Repair data adds recoverable packets. The selected profile and config ID remain part of the manifest."));

    const QStringList metricTitles{
        tr("Verified"), tr("Missing"), tr("Corrupt"),
        tr("Duplicates"), tr("Conflicts")};
    for (int index = 0; index < videoSetScanMetricTitles.size() &&
                            index < metricTitles.size(); ++index)
        videoSetScanMetricTitles[index]->setText(metricTitles[index]);

    videoSetAssistantPlanTable->setHorizontalHeaderLabels({
        tr("Part"), tr("Payload bytes"), tr("Frames"),
        tr("Duration"), tr("Estimated size"), tr("Status")});
    updateVideoSetPlanSummaryText();
    updateProfileCardVisuals();
    updateRecoverySummary();
    renderVideoSetEncodeProgress();
}

void DriveManagerUI::updateVideoSetPlanSummaryText() {
    if (!videoSetPlanSummaryLabel || !videoSetPlanMetricsLabel ||
        !videoSetCreateVideosButton)
        return;
    const int partCount = videoSetPlanSummaryLabel->property(
        "plannedPartCount").toInt();
    if (partCount <= 0 || !videoSetPlanMetricsLabel->property(
            "planMaximumSeconds").isValid())
        return;
    const QLocale locale(uiLanguage);
    const auto formatDuration = [&](const char *property) {
        const double seconds = videoSetPlanMetricsLabel->property(property).toDouble();
        if (seconds > 0 && seconds < 0.1)
            return tr("Less than %1 s").arg(locale.toString(0.1, 'f', 1));
        if (seconds < 60)
            return tr("%1 s").arg(locale.toString(seconds, 'f', 1));
        const auto rounded = qRound64(seconds);
        return tr("%1 min %2 s").arg(locale.toString(rounded / 60),
                                      locale.toString(rounded % 60));
    };
    const QStringList metrics{
        formatDuration("planMaximumSeconds"),
        formatDuration("planTotalSeconds"),
        locale.formattedDataSize(static_cast<qint64>(
            videoSetPlanMetricsLabel->property(
                "planTotalOutputBytes").toULongLong())),
        locale.formattedDataSize(static_cast<qint64>(
            videoSetPlanMetricsLabel->property(
                "planTemporaryBytes").toULongLong())),
        locale.formattedDataSize(static_cast<qint64>(
            videoSetPlanMetricsLabel->property(
                "planRecoveryBytes").toULongLong())),
        videoSetPlanMetricsLabel->property("planHighCapacity").toBool()
            ? tr("Fewer & Shorter Videos (High Capacity)")
            : tr("Most Reliable (Resilient)")};
    videoSetPlanSummaryLabel->setText(
        tr("Your file will be turned into %1 video(s).").arg(partCount));
    videoSetCreateVideosButton->setText(
        tr("Create %1 Videos").arg(partCount));
    const bool wideSummary = videoSetAssistantStack &&
        videoSetAssistantStack->width() >= 900;
    videoSetPlanMetricsLabel->setText(wideSummary
        ? tr("Per video: %1   •   Total duration: %2   •   Total output: %3\n"
             "Temporary disk: %4   •   Recovery disk: %5   •   Mode: %6")
              .arg(metrics.at(0), metrics.at(1), metrics.at(2),
                   metrics.at(3), metrics.at(4), metrics.at(5))
        : tr("Per video: %1\nTotal duration: %2\nTotal output: %3\n"
             "Temporary disk: %4\nRecovery disk: %5\nMode: %6")
              .arg(metrics.at(0), metrics.at(1), metrics.at(2),
                   metrics.at(3), metrics.at(4), metrics.at(5)));
    videoSetPlanMetricsLabel->updateGeometry();
}

void DriveManagerUI::updateProfileCardVisuals() {
    if (!videoSetResilientRadio || !videoSetHighCapacityRadio) return;
    const bool resilient = videoSetResilientRadio->isChecked();
    videoSetResilientCard->setProperty("selected", resilient);
    videoSetHighCapacityCard->setProperty("selected", !resilient);
    // The card border and radio indicator already mark the selection; the
    // "default" hint lives in the High Capacity card's badge.
    videoSetResilientRadio->setText(tr("Resilient"));
    videoSetHighCapacityRadio->setText(tr("High Capacity"));
    videoSetAdvancedProfileLabel->setText(resilient
        ? tr("Resilient: 8x8, 1-bit, signal 1.0, repair 5%, 1920x1080 at 30 FPS")
        : tr("High Capacity: 4x4, 1-bit, signal 1.0, repair 5%, 1920x1080 at 30 FPS; "
             "config 538F2B009FAB. Real YouTube tests: 6/6 single videos and 4/4 set parts "
             "with exact full-file SHA-256."));
    for (auto *card : {videoSetResilientCard, videoSetHighCapacityCard}) {
        card->style()->unpolish(card);
        card->style()->polish(card);
        card->update();
    }
}

void DriveManagerUI::setupVideoSetAssistant(
    QGroupBox *classicEncodeGroup,
    QGroupBox *classicRecoveryGroup) {
    auto *pageRoot = qobject_cast<QVBoxLayout *>(videoSetPage->layout());
    if (!pageRoot) return;

    videoSetIntroLabel->setVisible(false);
    videoSetValidationLabel->setVisible(false);

    videoSetWorkflowArea = new QFrame();
    videoSetWorkflowArea->setObjectName("videoSetWorkflowArea");
    videoSetWorkflowArea->setSizePolicy(QSizePolicy::Expanding,
                                         QSizePolicy::Expanding);
    auto *workflowAreaLayout = new QHBoxLayout(videoSetWorkflowArea);
    workflowAreaLayout->setContentsMargins(0, 0, 0, 0);
    workflowAreaLayout->setSpacing(0);
    videoSetWorkflowMain = new QWidget();
    videoSetWorkflowMain->setObjectName("videoSetWorkflowMain");
    videoSetWorkflowMain->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    videoSetWorkflowMain->setMaximumWidth(
        vidstorex_ui::Layout::WorkflowTaskMaxWidth);
    auto *root = new QVBoxLayout(videoSetWorkflowMain);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(vidstorex_ui::Spacing::Sm);
    workflowAreaLayout->addWidget(videoSetWorkflowMain, 1);
    pageRoot->insertWidget(2, videoSetWorkflowArea, 1);

    videoSetStepIndicator = new VidStoreXStepper();
    root->addWidget(videoSetStepIndicator);

    videoSetPrimaryMessage = new QLabel();
    videoSetPrimaryMessage->setObjectName("videoSetAssistantPrimaryMessage");
    videoSetPrimaryMessage->setWordWrap(true);
    videoSetPrimaryMessage->setProperty("sectionTitle", true);
    root->addWidget(videoSetPrimaryMessage);

    videoSetActivityPanel = new VidStoreXGlassFrame();
    videoSetActivityPanel->setObjectName("videoSetActivityPanel");
    videoSetActivityPanel->setFrameShape(QFrame::StyledPanel);
    videoSetActivityPanel->setMinimumHeight(0);
    videoSetActivityPanel->setSizePolicy(QSizePolicy::Expanding,
                                         QSizePolicy::Preferred);
    videoSetActivityPanel->setProperty("vsxSurface", "raised");
    videoSetActivityPanel->setProperty("observedScan", false);
    videoSetActivityPanel->setProperty("observedDownload", false);
    videoSetActivityPanel->setProperty("observedRecovery", false);
    videoSetActivityPanel->setProperty("observedFinalHash", false);
    auto *activityLayout = new QVBoxLayout(videoSetActivityPanel);
    activityLayout->setContentsMargins(10, 8, 10, 8);
    activityLayout->setSpacing(4);
    auto *activityHeading = new QHBoxLayout();
    videoSetActivityIcon = new QLabel("●");
    videoSetActivityIcon->setObjectName("videoSetActivityIcon");
    videoSetActivityTitle = new QLabel("No operation is running");
    videoSetActivityTitle->setObjectName("videoSetActivityTitle");
    videoSetActivityTitle->setProperty("cardTitle", true);
    videoSetActivityElapsed = new QLabel("Elapsed: 0:00");
    videoSetActivityElapsed->setObjectName("videoSetElapsedTime");
    videoSetActivityRemaining = new QLabel();
    videoSetActivityRemaining->setObjectName("videoSetEstimatedRemaining");
    activityHeading->addWidget(videoSetActivityIcon);
    activityHeading->addWidget(videoSetActivityTitle, 1);
    activityHeading->addWidget(videoSetActivityElapsed);
    activityHeading->addWidget(videoSetActivityRemaining);
    activityLayout->addLayout(activityHeading);
    videoSetActivityDescription = new QLabel();
    videoSetActivityDescription->setObjectName("videoSetActivityDescription");
    videoSetActivityDescription->setWordWrap(true);
    activityLayout->addWidget(videoSetActivityDescription);
    videoSetActivityProgressLabel = new QLabel();
    videoSetActivityProgressLabel->setObjectName("videoSetBlockProgressLabel");
    activityLayout->addWidget(videoSetActivityProgressLabel);
    videoSetActivityProgress = new VidStoreXBlockProgress();
    activityLayout->addWidget(videoSetActivityProgress);
    auto *activityDetails = new QHBoxLayout();
    videoSetActivityCounter = new QLabel();
    videoSetActivityCounter->setObjectName("videoSetProgressCounter");
    videoSetActivityCurrentItem = new QLabel();
    videoSetActivityCurrentItem->setObjectName("videoSetCurrentItem");
    activityDetails->addWidget(videoSetActivityCounter);
    activityDetails->addWidget(videoSetActivityCurrentItem, 1);
    activityLayout->addLayout(activityDetails);
    videoSetActivityWatchdog = new QLabel(
        "This is taking longer than usual. Reliquary is still working; no action is required.");
    videoSetActivityWatchdog->setObjectName("videoSetActivityWatchdog");
    videoSetActivityWatchdog->setWordWrap(true);
    videoSetActivityWatchdog->setVisible(false);
    activityLayout->addWidget(videoSetActivityWatchdog);
    auto *activityActions = new QHBoxLayout();
    videoSetAssistantCancelButton = new QPushButton("Cancel safely");
    videoSetAssistantCancelButton->setObjectName("videoSetCancelButton");
    videoSetAssistantCancelButton->setAccessibleName("Cancel current Video Set operation safely");
    videoSetActivityRetryButton = new QPushButton("Retry");
    videoSetActivityRetryButton->setObjectName("videoSetRetryButton");
    activityActions->addWidget(videoSetAssistantCancelButton);
    activityActions->addWidget(videoSetActivityRetryButton);
    activityActions->addStretch();
    videoSetActivityDetailsButton = new QToolButton();
    videoSetActivityDetailsButton->setObjectName(
        "videoSetActivityDetailsToggle");
    videoSetActivityDetailsButton->setCheckable(true);
    videoSetActivityDetailsButton->setArrowType(Qt::RightArrow);
    videoSetActivityDetailsButton->setToolButtonStyle(
        Qt::ToolButtonTextBesideIcon);
    activityActions->addWidget(videoSetActivityDetailsButton);
    activityLayout->addLayout(activityActions);
    videoSetActivityDetails = new QWidget();
    videoSetActivityDetails->setObjectName("videoSetActivityDetails");
    auto *operationDetailsLayout = new QVBoxLayout(videoSetActivityDetails);
    operationDetailsLayout->setContentsMargins(0, 0, 0, 0);
    operationDetailsLayout->setSpacing(vidstorex_ui::Spacing::Xs);
    videoSetActivitySourceSummary = new QLabel();
    videoSetActivitySourceSummary->setObjectName("videoSetProcessingSummary");
    videoSetActivitySourceSummary->setWordWrap(true);
    videoSetActivitySourceSummary->setProperty("muted", true);
    operationDetailsLayout->addWidget(videoSetActivitySourceSummary);
    videoSetActivityDetails->setVisible(false);
    activityLayout->addWidget(videoSetActivityDetails);
    root->addWidget(videoSetActivityPanel);

    videoSetAssistantStack = new QStackedWidget();
    videoSetAssistantStack->setObjectName("videoSetAssistantStack");
    // QStackedWidget otherwise reports the tallest page as the minimum for
    // every step, which creates a scrollbar even when the current workflow
    // page comfortably fits in the viewport.
    videoSetAssistantStack->setSizePolicy(QSizePolicy::Ignored,
                                           QSizePolicy::Ignored);
    videoSetAssistantScrollArea = new QScrollArea();
    auto *assistantScroll = videoSetAssistantScrollArea;
    assistantScroll->setObjectName("videoSetAssistantScrollArea");
    assistantScroll->setWidgetResizable(true);
    assistantScroll->setFrameShape(QFrame::NoFrame);
    assistantScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    assistantScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    assistantScroll->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    assistantScroll->setWidget(videoSetAssistantStack);
    assistantScroll->viewport()->installEventFilter(this);
    assistantScroll->setMinimumHeight(180);
    root->addWidget(assistantScroll, 1);

    videoSetWizardActionBar = new VidStoreXGlassFrame();
    static_cast<VidStoreXGlassFrame *>(videoSetWizardActionBar)->setSurface(
        VidStoreXGlassFrame::Surface::Chrome);
    videoSetWizardActionBar->setObjectName("videoSetWizardActionBar");
    videoSetWizardActionBar->setProperty("vsxRole", "wizardActionBar");
    videoSetWizardActionBar->setMinimumHeight(58);
    videoSetWizardActionBar->setMaximumHeight(72);
    auto *actionBarLayout = new QVBoxLayout(videoSetWizardActionBar);
    actionBarLayout->setContentsMargins(16, 8, 16, 8);
    actionBarLayout->setSpacing(0);
    videoSetWizardActionStack = new QStackedWidget();
    videoSetWizardActionStack->setObjectName("videoSetWizardActionStack");
    actionBarLayout->addWidget(videoSetWizardActionStack);
    pageRoot->insertWidget(3, videoSetWizardActionBar);

    const auto makePage = [this](const QString &title,
                                 const QString &description) {
        auto *page = new QWidget();
        page->setProperty("responsivePage", true);
        page->installEventFilter(this);
        auto *layout = new QVBoxLayout(page);
        layout->setContentsMargins(24, 16, 24, 18);
        layout->setSpacing(10);
        auto *heading = new QLabel(title);
        heading->setObjectName(QString("videoSetPageHeading%1")
            .arg(videoSetAssistantPageHeadings.size()));
        heading->setWordWrap(true);
        heading->setProperty("pageTitle", true);
        layout->addWidget(heading);
        auto *subtitle = new QLabel(description);
        subtitle->setObjectName(QString("videoSetPageSubtitle%1")
            .arg(videoSetAssistantPageSubtitles.size()));
        subtitle->setWordWrap(true);
        subtitle->setProperty("muted", true);
        subtitle->setMaximumWidth(980);
        layout->addWidget(subtitle);
        videoSetAssistantPageHeadings.push_back(heading);
        videoSetAssistantPageSubtitles.push_back(subtitle);
        videoSetAssistantStack->addWidget(page);
        auto *actionPage = new QWidget();
        actionPage->setObjectName(QString("videoSetWizardActionPage%1")
            .arg(videoSetWizardActionStack->count()));
        actionPage->setProperty("hasActions", false);
        videoSetWizardActionStack->addWidget(actionPage);
        return page;
    };
    const auto pageLayout = [](QWidget *page) {
        return qobject_cast<QVBoxLayout *>(page->layout());
    };
    const auto configureActionRow = [this](
            QWidget *page, const QList<QWidget *> &left,
            const QList<QWidget *> &right) {
        const int index = videoSetAssistantStack->indexOf(page);
        if (index < 0 || index >= videoSetWizardActionStack->count()) return;
        auto *actionPage = videoSetWizardActionStack->widget(index);
        auto *buttons = new QHBoxLayout(actionPage);
        buttons->setContentsMargins(0, 0, 0, 0);
        buttons->setSpacing(8);
        for (auto *widget : left)
            if (widget) buttons->addWidget(widget);
        buttons->addStretch();
        for (auto *widget : right)
            if (widget) buttons->addWidget(widget);
        actionPage->setProperty("hasActions", !left.isEmpty() ||
                                             !right.isEmpty());
    };
    const auto addNavigation = [&configureActionRow](
            QWidget *page, QPushButton *back, QPushButton *primary) {
        if (primary) {
            primary->setAutoDefault(true);
            primary->setDefault(true);
        }
        configureActionRow(page, back ? QList<QWidget *>{back}
                                      : QList<QWidget *>{},
                           primary ? QList<QWidget *>{primary}
                                   : QList<QWidget *>{});
    };

    // 0: Welcome
    auto *welcome = makePage(
        "Video Set Assistant",
        "Store one file across multiple videos, or recover a file from downloaded videos.");
    welcome->setObjectName("videoSetAssistantWelcomePage");
    videoSetWelcomePage = welcome;
    auto *welcomeLayout = pageLayout(welcome);
    auto *collectionLayout = new QBoxLayout(QBoxLayout::LeftToRight);
    collectionLayout->setObjectName("videoSetHomeCollectionLayout");
    auto *collectionDetail = new VidStoreXGlassFrame();
    collectionDetail->setObjectName("videoSetCollectionDetail");
    auto *collectionDetailLayout = new QVBoxLayout(collectionDetail);
    collectionDetailLayout->setContentsMargins(20, 12, 20, 16);
    collectionDetailLayout->setSpacing(8);
    videoSetArchiveRelic = new VidStoreXArchiveRelic();
    collectionDetailLayout->addWidget(videoSetArchiveRelic, 1);
    videoSetArchiveName = new QLabel();
    videoSetArchiveName->setObjectName("videoSetArchiveName");
    videoSetArchiveName->setWordWrap(true);
    videoSetArchiveName->setTextFormat(Qt::PlainText);
    collectionDetailLayout->addWidget(videoSetArchiveName);
    videoSetArchiveMetadata = new QLabel();
    videoSetArchiveMetadata->setObjectName("videoSetArchiveMetadata");
    videoSetArchiveMetadata->setWordWrap(true);
    videoSetArchiveMetadata->setTextFormat(Qt::PlainText);
    collectionDetailLayout->addWidget(videoSetArchiveMetadata);
    videoSetArchiveStatus = new QLabel();
    videoSetArchiveStatus->setObjectName("videoSetArchiveStatus");
    videoSetArchiveStatus->setTextFormat(Qt::PlainText);
    collectionDetailLayout->addWidget(videoSetArchiveStatus, 0, Qt::AlignLeft);
    auto *choiceLayout = new QHBoxLayout();
    choiceLayout->setObjectName("videoSetHomeChoiceLayout");
    choiceLayout->setSpacing(4);
    videoSetCreateCard = new QFrame();
    videoSetCreateCard->setObjectName("videoSetCreateCard");
    videoSetCreateCard->setProperty("card", true);
    videoSetCreateCard->setSizePolicy(QSizePolicy::Expanding,
                                      QSizePolicy::Preferred);
    auto *createCardLayout = new QVBoxLayout(videoSetCreateCard);
    createCardLayout->setContentsMargins(4, 4, 4, 4);
    createCardLayout->setSpacing(0);
    auto *createGlyph = new VidStoreXDataGlyph(
        VidStoreXDataGlyph::Mode::FileToBlocks);
    createGlyph->setObjectName("videoSetCreateGlyph");
    createCardLayout->addWidget(createGlyph, 0, Qt::AlignLeft);
    createGlyph->hide();
    videoSetCreateCardTitle = new QLabel("Create a Video Set");
    videoSetCreateCardTitle->setObjectName("videoSetCreateCardTitle");
    videoSetCreateCardTitle->setProperty("cardTitle", true);
    createCardLayout->addWidget(videoSetCreateCardTitle);
    videoSetCreateCardDescription = new QLabel(
        "Turn one file into one or more videos.");
    videoSetCreateCardDescription->setWordWrap(true);
    videoSetCreateCardDescription->setProperty("muted", true);
    createCardLayout->addWidget(videoSetCreateCardDescription);
    videoSetCreateFlowLabel = new QLabel("SOURCE → VIDEO SET");
    videoSetCreateFlowLabel->setObjectName("videoSetCreateFlowLabel");
    videoSetCreateFlowLabel->setProperty("eyebrow", true);
    createCardLayout->addWidget(videoSetCreateFlowLabel);
    auto *createRail = new VidStoreXSignalRail();
    createRail->setObjectName("videoSetCreateSignalRail");
    createRail->setFixedWidth(96);
    createCardLayout->addWidget(createRail, 0, Qt::AlignLeft);
    videoSetWelcomeCreateButton = new QPushButton("Choose a file");
    videoSetWelcomeCreateButton->setObjectName("videoSetAssistantCreateChoice");
    videoSetWelcomeCreateButton->setAccessibleName("Create a Video Set");
    videoSetWelcomeCreateButton->setAccessibleDescription(
        "Turn one file into one or more videos.");
    videoSetWelcomeCreateButton->setProperty("primary", true);
    videoSetWelcomeCreateButton->setIcon({});
    createCardLayout->addWidget(videoSetWelcomeCreateButton);

    videoSetRecoverCard = new QFrame();
    videoSetRecoverCard->setObjectName("videoSetRecoverCard");
    videoSetRecoverCard->setProperty("card", true);
    videoSetRecoverCard->setSizePolicy(QSizePolicy::Expanding,
                                       QSizePolicy::Preferred);
    auto *recoverCardLayout = new QVBoxLayout(videoSetRecoverCard);
    recoverCardLayout->setContentsMargins(4, 4, 4, 4);
    recoverCardLayout->setSpacing(0);
    auto *recoverGlyph = new VidStoreXDataGlyph(
        VidStoreXDataGlyph::Mode::BlocksToFile);
    recoverGlyph->setObjectName("videoSetRecoverGlyph");
    recoverCardLayout->addWidget(recoverGlyph, 0, Qt::AlignLeft);
    recoverGlyph->hide();
    videoSetRecoverCardTitle = new QLabel("Recover a File");
    videoSetRecoverCardTitle->setObjectName("videoSetRecoverCardTitle");
    videoSetRecoverCardTitle->setProperty("cardTitle", true);
    recoverCardLayout->addWidget(videoSetRecoverCardTitle);
    videoSetRecoverCardDescription = new QLabel(
        "Rebuild the original file from downloaded Video Set videos.");
    videoSetRecoverCardDescription->setWordWrap(true);
    videoSetRecoverCardDescription->setProperty("muted", true);
    recoverCardLayout->addWidget(videoSetRecoverCardDescription);
    videoSetRecoverFlowLabel = new QLabel("VIDEO → FILE");
    videoSetRecoverFlowLabel->setObjectName("videoSetRecoverFlowLabel");
    videoSetRecoverFlowLabel->setProperty("eyebrow", true);
    recoverCardLayout->addWidget(videoSetRecoverFlowLabel);
    auto *recoverRail = new VidStoreXSignalRail();
    recoverRail->setObjectName("videoSetRecoverSignalRail");
    recoverRail->setFixedWidth(96);
    recoverCardLayout->addWidget(recoverRail, 0, Qt::AlignLeft);
    videoSetWelcomeRecoverButton = new QPushButton("Choose videos or set");
    videoSetWelcomeRecoverButton->setObjectName("videoSetAssistantRecoverChoice");
    videoSetWelcomeRecoverButton->setAccessibleName("Recover a File");
    videoSetWelcomeRecoverButton->setAccessibleDescription(
        "Rebuild the original file from downloaded Video Set videos.");
    videoSetWelcomeRecoverButton->setProperty("primary", true);
    videoSetWelcomeRecoverButton->setIcon(
        vidstorex_ui::navigationIcon(vidstorex_ui::NavigationSymbol::Recover, palette()));
    recoverCardLayout->addWidget(videoSetWelcomeRecoverButton);
    choiceLayout->addWidget(videoSetRecoverCard);
    choiceLayout->addWidget(videoSetCreateCard);
    auto *homeDock = new VidStoreXGlassFrame();
    homeDock->setObjectName("videoSetHomeActionDock");
    homeDock->setSurface(VidStoreXGlassFrame::Surface::Chrome);
    auto *homeDockLayout = new QVBoxLayout(homeDock);
    homeDockLayout->setContentsMargins(6, 6, 6, 6);
    homeDockLayout->setSizeConstraint(QLayout::SetFixedSize);
    homeDockLayout->addLayout(choiceLayout);
    homeDock->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    collectionDetailLayout->addWidget(homeDock, 0, Qt::AlignHCenter);
    // The collection detail carries the explanation; the dock only carries actions.
    for (auto *label : {videoSetCreateCardTitle, videoSetRecoverCardTitle,
                        videoSetCreateCardDescription, videoSetRecoverCardDescription,
                        videoSetCreateFlowLabel, videoSetRecoverFlowLabel})
        label->hide();
    createRail->hide();
    recoverRail->hide();
    auto *trustStrip = new QFrame();
    trustStrip->setObjectName("videoSetTrustStrip");
    trustStrip->setProperty("vsxSurface", "raised");
    auto *trustLayout = new QHBoxLayout(trustStrip);
    trustLayout->setContentsMargins(12, 7, 8, 7);
    videoSetTrustLabel = new QLabel(QString::fromUtf8(
        "✓ Real YouTube tested"));
    videoSetTrustLabel->setObjectName("videoSetTrustLabel");
    videoSetTrustLabel->setProperty("vsxState", "success");
    videoSetTrustDetailsButton = new QToolButton();
    videoSetTrustDetailsButton->setObjectName("videoSetTrustDetails");
    videoSetTrustDetailsButton->setText("Details");
    videoSetTrustDetailsButton->setProperty("vsxRole", "ghost");
    videoSetTrustDetailsButton->setPopupMode(QToolButton::InstantPopup);
    auto *trustMenu = new QMenu(videoSetTrustDetailsButton);
    auto *trustEvidence = trustMenu->addAction(
        "6/6 single-video exact · 4/4 set parts + full SHA-256 exact");
    trustEvidence->setObjectName("videoSetTrustEvidenceAction");
    trustEvidence->setEnabled(false);
    auto *trustCaveat = trustMenu->addAction(
        "Measured results for the tested configuration; not an absolute guarantee.");
    trustCaveat->setObjectName("videoSetTrustCaveatAction");
    trustCaveat->setEnabled(false);
    videoSetTrustDetailsButton->setMenu(trustMenu);
    trustLayout->addWidget(videoSetTrustLabel);
    trustLayout->addStretch();
    trustLayout->addWidget(videoSetTrustDetailsButton);
    videoSetRecentGroup = new VidStoreXGlassFrame();
    videoSetRecentGroup->setObjectName("videoSetRecentGroup");
    videoSetRecentGroup->setProperty("card", true);
    auto *recentLayout = new QVBoxLayout(videoSetRecentGroup);
    recentLayout->setContentsMargins(16, 12, 16, 12);
    recentLayout->setSpacing(8);
    auto *recentHeader = new QHBoxLayout();
    recentHeader->setSpacing(vidstorex_ui::Layout::CompactActionGap);
    videoSetRecentTitle = new QLabel("Recent Video Sets");
    videoSetRecentTitle->setObjectName("videoSetRecentTitle");
    videoSetRecentTitle->setProperty("sectionTitle", true);
    recentHeader->addWidget(videoSetRecentTitle);
    recentHeader->addStretch();
    recentLayout->addLayout(recentHeader);
    videoSetRecentList = new QListWidget();
    videoSetRecentList->setObjectName("videoSetRecentList");
    videoSetRecentList->setSizePolicy(QSizePolicy::Preferred,
                                      QSizePolicy::Fixed);
    videoSetRecentList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    videoSetRecentList->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    videoSetRecentList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    recentLayout->addWidget(videoSetRecentList);
    videoSetRecentEmptyState = new QFrame();
    videoSetRecentEmptyState->setObjectName("videoSetRecentEmptyState");
    auto *emptyLayout = new QVBoxLayout(videoSetRecentEmptyState);
    emptyLayout->setContentsMargins(0, 0, 0, 0);
    videoSetRecentEmptyLabel = new QLabel("No recent Video Sets yet.");
    videoSetRecentEmptyLabel->setObjectName("videoSetRecentEmptyLabel");
    videoSetRecentEmptyLabel->setProperty("muted", true);
    videoSetRecentEmptyLabel->setWordWrap(true);
    emptyLayout->addWidget(videoSetRecentEmptyLabel);
    recentLayout->addWidget(videoSetRecentEmptyState);
    videoSetRecentContinueButton = new QPushButton("Continue");
    videoSetRecentContinueButton->setObjectName(
        "videoSetRecentContinueButton");
    videoSetRecentOpenFolderButton = new QPushButton("Open folder");
    videoSetRecentRemoveButton = new QPushButton(QString::fromUtf8("•••"));
    videoSetRecentRemoveButton->setObjectName("videoSetRecentOverflow");
    videoSetRecentRemoveButton->setAccessibleName("More recent set actions");
    auto *recentMenu = new QMenu(videoSetRecentRemoveButton);
    auto *recentShowManifestAction = recentMenu->addAction("Technical details");
    recentShowManifestAction->setObjectName("recentShowManifestAction");
    auto *recentCopyManifestAction = recentMenu->addAction(
        "Copy manifest location");
    recentCopyManifestAction->setObjectName("recentCopyManifestAction");
    auto *recentOpenReportAction = recentMenu->addAction("Open report");
    recentOpenReportAction->setObjectName("recentOpenReportAction");
    recentMenu->addSeparator();
    auto *recentRemoveAction = recentMenu->addAction("Remove from list");
    recentRemoveAction->setObjectName("recentRemoveAction");
    videoSetRecentRemoveButton->setMenu(recentMenu);
    for (auto *button : {videoSetRecentContinueButton,
                         videoSetRecentOpenFolderButton,
                         videoSetRecentRemoveButton})
        button->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    videoSetRecentRemoveButton->setFixedWidth(42);
    recentLayout->addStretch();
    auto *recentActions = new QHBoxLayout();
    recentActions->setSpacing(6);
    recentActions->addWidget(videoSetRecentContinueButton);
    recentActions->addWidget(videoSetRecentOpenFolderButton);
    recentActions->addStretch();
    recentActions->addWidget(videoSetRecentRemoveButton);
    recentLayout->addLayout(recentActions);
    collectionLayout->addWidget(videoSetRecentGroup, 1);
    collectionLayout->addWidget(collectionDetail, 2);
    welcomeLayout->addLayout(collectionLayout);
    welcomeLayout->addWidget(trustStrip);
    welcomeLayout->addStretch();
    connect(videoSetRecentList, &QListWidget::currentRowChanged,
            this, [this] { updateVideoSetArchivePreview(); });

    // 1: Source
    auto *source = makePage(
        "1. Choose a file",
        "Choose the file you want to turn into videos. Any file type is supported; the source is never moved, modified, or deleted.");
    source->setObjectName("videoSetAssistantSourcePage");
    source->setProperty("workflowPage", true);
    auto *sourceLayout = pageLayout(source);
    videoSetSourceDropLabel = new QLabel(
        "Drop one file here, or use Choose file below.");
    videoSetSourceDropLabel->setObjectName("videoSetSourceDropArea");
    videoSetSourceDropLabel->setAlignment(Qt::AlignCenter);
    videoSetSourceDropLabel->setMinimumHeight(70);
    videoSetSourceDropLabel->setProperty("vsxRole", "dropZone");
    videoSetSourceDropLabel->setAcceptDrops(true);
    videoSetSourceDropLabel->installEventFilter(this);
    sourceLayout->addWidget(videoSetSourceDropLabel);
    auto *sourceForm = new QGridLayout();
    videoSetAssistantInputEdit = new QLineEdit();
    videoSetAssistantInputEdit->setObjectName("videoSetAssistantSourcePath");
    videoSetAssistantInputEdit->setPlaceholderText("Source file");
    videoSetAssistantInputBrowseButton = new QPushButton("Choose file...");
    videoSetAssistantInputBrowseButton->setObjectName("videoSetAssistantChooseFile");
    videoSetAssistantInputBrowseButton->setSizePolicy(
        QSizePolicy::Maximum, QSizePolicy::Fixed);
    videoSetAssistantOutputEdit = new QLineEdit();
    videoSetAssistantOutputEdit->setObjectName("videoSetAssistantOutputRoot");
    videoSetAssistantOutputEdit->setPlaceholderText("Video Set output folder");
    videoSetAssistantOutputBrowseButton = new QPushButton("Choose folder...");
    videoSetAssistantOutputBrowseButton->setObjectName("videoSetAssistantChooseOutput");
    videoSetAssistantOutputBrowseButton->setSizePolicy(
        QSizePolicy::Maximum, QSizePolicy::Fixed);
    sourceForm->setColumnStretch(1, 1);
    sourceForm->setColumnStretch(2, 0);
    auto *sourceLabel = new QLabel("File:");
    sourceLabel->setBuddy(videoSetAssistantInputEdit);
    sourceForm->addWidget(sourceLabel, 0, 0);
    sourceForm->addWidget(videoSetAssistantInputEdit, 0, 1);
    sourceForm->addWidget(videoSetAssistantInputBrowseButton, 0, 2);
    auto *sourceOutputLabel = new QLabel("Output folder:");
    sourceOutputLabel->setBuddy(videoSetAssistantOutputEdit);
    sourceForm->addWidget(sourceOutputLabel, 1, 0);
    sourceForm->addWidget(videoSetAssistantOutputEdit, 1, 1);
    sourceForm->addWidget(videoSetAssistantOutputBrowseButton, 1, 2);
    sourceLayout->addLayout(sourceForm);
    // Optional encryption. The password reaches the CLI over standard input,
    // never on its command line, and is not written anywhere.
    videoSetEncryptCheckBox = new QCheckBox("Encrypt the videos with a password");
    videoSetEncryptCheckBox->setObjectName("videoSetAssistantEncrypt");
    videoSetPasswordEdit = new QLineEdit();
    videoSetPasswordEdit->setObjectName("videoSetAssistantPassword");
    videoSetPasswordEdit->setEchoMode(QLineEdit::Password);
    videoSetPasswordEdit->setPlaceholderText("Password");
    videoSetPasswordConfirmEdit = new QLineEdit();
    videoSetPasswordConfirmEdit->setObjectName("videoSetAssistantPasswordConfirm");
    videoSetPasswordConfirmEdit->setEchoMode(QLineEdit::Password);
    videoSetPasswordConfirmEdit->setPlaceholderText("Repeat password");
    for (auto *edit : {videoSetPasswordEdit, videoSetPasswordConfirmEdit}) {
        edit->setVisible(false);
        edit->setAttribute(Qt::WA_InputMethodEnabled, false);
    }
    auto *passwordRow = new QHBoxLayout();
    passwordRow->addWidget(videoSetPasswordEdit, 1);
    passwordRow->addWidget(videoSetPasswordConfirmEdit, 1);
    auto *encryptionHint = new QLabel(
        "Without encryption, anyone who has the video links can recover the file. "
        "Reliquary never stores the password: if it is lost, the file cannot be recovered.");
    encryptionHint->setObjectName("videoSetAssistantEncryptionHint");
    encryptionHint->setWordWrap(true);
    encryptionHint->setProperty("muted", true);
    sourceLayout->addWidget(videoSetEncryptCheckBox);
    sourceLayout->addLayout(passwordRow);
    sourceLayout->addWidget(encryptionHint);
    connect(videoSetEncryptCheckBox, &QCheckBox::toggled, this, [this](const bool on) {
        videoSetPasswordEdit->setVisible(on);
        videoSetPasswordConfirmEdit->setVisible(on);
        if (on) videoSetPasswordEdit->setFocus();
        if (!on) {
            videoSetPasswordEdit->clear();
            videoSetPasswordConfirmEdit->clear();
        }
    });
    videoSetSourceInfoLabel = new QLabel("No file selected.");
    videoSetSourceInfoLabel->setObjectName("videoSetAssistantSourceInfo");
    videoSetSourceInfoLabel->setWordWrap(true);
    sourceLayout->addWidget(videoSetSourceInfoLabel);
    sourceLayout->addStretch();
    auto *sourceBack = new QPushButton("Back");
    sourceBack->setObjectName("videoSetAssistantSourceBack");
    sourceBack->setProperty("vsxRole", "ghost");
    videoSetSourceContinueButton = new QPushButton("Continue");
    videoSetSourceContinueButton->setObjectName("videoSetAssistantSourceContinue");
    addNavigation(source, sourceBack, videoSetSourceContinueButton);

    // 2: Mode
    auto *mode = makePage(
        "2. Choose a mode",
        "Choose how you want to balance reliability and video count.");
    mode->setObjectName("videoSetAssistantModePage");
    mode->setProperty("workflowPage", true);
    auto *modeLayout = pageLayout(mode);
    videoSetProfileCards = new QButtonGroup(this);
    auto *profileCardsLayout = new QHBoxLayout();
    profileCardsLayout->setObjectName("videoSetProfileCardsLayout");
    videoSetResilientCard = new QGroupBox("Most Reliable");
    videoSetResilientCard->setObjectName("videoSetResilientCard");
    videoSetResilientCard->setProperty("card", true);
    auto *resilientLayout = new QVBoxLayout(videoSetResilientCard);
    resilientLayout->setContentsMargins(18, 20, 18, 18);
    resilientLayout->setSpacing(9);
    auto *resilientGlyph = new VidStoreXDataGlyph(
        VidStoreXDataGlyph::Mode::Verified);
    resilientGlyph->setObjectName("videoSetResilientGlyph");
    resilientLayout->addWidget(resilientGlyph, 0, Qt::AlignLeft);
    videoSetResilientRadio = new QRadioButton("Resilient");
    videoSetResilientRadio->setObjectName("videoSetResilientChoice");
    resilientLayout->addWidget(videoSetResilientRadio);
    auto *resilientBadge = new QLabel("More redundancy");
    resilientBadge->setObjectName("videoSetResilientBadge");
    resilientBadge->setProperty("badge", true);
    resilientBadge->setProperty("vsxRole", "badge");
    resilientLayout->addWidget(resilientBadge, 0, Qt::AlignLeft);
    videoSetResilientDescription = new QLabel(
        "Uses more video time for the most conservative storage mode.\n"
        "Technical: 8x8, 1-bit, signal 1.0, repair 5%.");
    videoSetResilientDescription->setWordWrap(true);
    videoSetResilientDescription->setProperty("muted", true);
    resilientLayout->addWidget(videoSetResilientDescription);
    auto *resilientRail = new VidStoreXSignalRail();
    resilientRail->setObjectName("videoSetResilientSignalRail");
    resilientLayout->addWidget(resilientRail);
    videoSetHighCapacityCard = new QGroupBox("Fewer & Shorter Videos");
    videoSetHighCapacityCard->setObjectName("videoSetHighCapacityCard");
    videoSetHighCapacityCard->setProperty("card", true);
    auto *capacityLayout = new QVBoxLayout(videoSetHighCapacityCard);
    capacityLayout->setContentsMargins(18, 20, 18, 18);
    capacityLayout->setSpacing(9);
    auto *capacityGlyph = new VidStoreXDataGlyph(
        VidStoreXDataGlyph::Mode::FileToBlocks);
    capacityGlyph->setObjectName("videoSetHighCapacityGlyph");
    capacityLayout->addWidget(capacityGlyph, 0, Qt::AlignLeft);
    videoSetHighCapacityRadio = new QRadioButton("High Capacity (default)");
    videoSetHighCapacityRadio->setObjectName("videoSetHighCapacityChoice");
    videoSetHighCapacityRadio->setChecked(true);
    capacityLayout->addWidget(videoSetHighCapacityRadio);
    auto *capacityBadge = new QLabel("Default · Real YouTube tested");
    capacityBadge->setObjectName("videoSetHighCapacityBadge");
    capacityBadge->setProperty("badge", true);
    capacityBadge->setProperty("vsxRole", "badge");
    capacityLayout->addWidget(capacityBadge, 0, Qt::AlignLeft);
    videoSetHighCapacityDescription = new QLabel(
        "Stores more data in each video and produces fewer or shorter videos.\n"
        "Real YouTube tested: 6/6 single-video exact and 4/4 Video Set parts with full-file SHA exact.\n"
        "Technical: 4x4, 1-bit, signal 1.0, repair 5%; config 538F2B009FAB.");
    videoSetHighCapacityDescription->setWordWrap(true);
    videoSetHighCapacityDescription->setProperty("muted", true);
    capacityLayout->addWidget(videoSetHighCapacityDescription);
    auto *capacityRail = new VidStoreXSignalRail();
    capacityRail->setObjectName("videoSetHighCapacitySignalRail");
    capacityLayout->addWidget(capacityRail);
    videoSetProfileCards->addButton(videoSetResilientRadio, 0);
    videoSetProfileCards->addButton(videoSetHighCapacityRadio, 1);
    profileCardsLayout->addWidget(videoSetHighCapacityCard);
    profileCardsLayout->addWidget(videoSetResilientCard);
    modeLayout->addLayout(profileCardsLayout);
    videoSetAdvancedSettingsButton = new QToolButton();
    videoSetAdvancedSettingsButton->setObjectName("videoSetAdvancedSettingsToggle");
    videoSetAdvancedSettingsButton->setText("Advanced settings");
    videoSetAdvancedSettingsButton->setCheckable(true);
    videoSetAdvancedSettingsButton->setArrowType(Qt::RightArrow);
    videoSetAdvancedSettingsButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    modeLayout->addWidget(videoSetAdvancedSettingsButton);
    videoSetAdvancedSettingsWidget = new QWidget();
    videoSetAdvancedSettingsWidget->setObjectName("videoSetAdvancedSettingsPanel");
    auto *advancedLayout = new QGridLayout(videoSetAdvancedSettingsWidget);
    videoSetAssistantTargetSpin = new QSpinBox();
    videoSetAssistantTargetSpin->setObjectName("videoSetAssistantTargetDuration");
    videoSetAssistantTargetSpin->setRange(1, 86400);
    videoSetAssistantTargetSpin->setValue(600);
    videoSetAssistantTargetSpin->setSuffix(" seconds");
    videoSetAssistantMaximumSizeSpin = new QSpinBox();
    videoSetAssistantMaximumSizeSpin->setObjectName("videoSetAssistantMaximumSize");
    videoSetAssistantMaximumSizeSpin->setRange(0, 1024 * 1024);
    videoSetAssistantMaximumSizeSpin->setValue(1500);
    videoSetAssistantMaximumSizeSpin->setSuffix(" MiB (0 disables cap)");
    videoSetAssistantReserveSpin = new QDoubleSpinBox();
    videoSetAssistantReserveSpin->setObjectName("videoSetAssistantReserve");
    videoSetAssistantReserveSpin->setRange(0.0, 99.0);
    videoSetAssistantReserveSpin->setValue(10.0);
    videoSetAssistantReserveSpin->setSuffix("%");
    videoSetAdvancedProfileLabel = new QLabel(
        "High Capacity: 4x4, 1-bit, signal 1.0, repair 5%, 1920x1080 at 30 FPS; config 538F2B009FAB");
    videoSetAdvancedProfileLabel->setObjectName("videoSetAdvancedProfileDetails");
    videoSetAdvancedProfileLabel->setWordWrap(true);
    advancedLayout->addWidget(new QLabel("Target duration:"), 0, 0);
    advancedLayout->addWidget(videoSetAssistantTargetSpin, 0, 1);
    advancedLayout->addWidget(new QLabel("Maximum actual video size:"), 1, 0);
    advancedLayout->addWidget(videoSetAssistantMaximumSizeSpin, 1, 1);
    advancedLayout->addWidget(new QLabel("Safety reserve:"), 2, 0);
    advancedLayout->addWidget(videoSetAssistantReserveSpin, 2, 1);
    advancedLayout->addWidget(new QLabel("Container:"), 3, 0);
    advancedLayout->addWidget(new QLabel("MKV (current backend format)"), 3, 1);
    advancedLayout->addWidget(videoSetAdvancedProfileLabel, 4, 0, 1, 2);
    videoSetAdvancedSettingsWidget->setVisible(false);
    modeLayout->addWidget(videoSetAdvancedSettingsWidget);
    modeLayout->addStretch();
    auto *modeBack = new QPushButton("Back");
    modeBack->setObjectName("videoSetAssistantModeBack");
    modeBack->setProperty("vsxRole", "ghost");
    videoSetModeContinueButton = new QPushButton("Calculate plan");
    videoSetModeContinueButton->setObjectName("videoSetAssistantCalculatePlan");
    addNavigation(mode, modeBack, videoSetModeContinueButton);

    // 3: Plan
    auto *plan = makePage(
        "3. Review the plan",
        "The plan uses the existing encoder's real packet, frame, repair, and capacity calculations.");
    plan->setObjectName("videoSetAssistantPlanPage");
    plan->setProperty("workflowPage", true);
    auto *planLayout = pageLayout(plan);
    videoSetPlanSummaryLabel = new QLabel("Calculating plan...");
    videoSetPlanSummaryLabel->setObjectName("videoSetAssistantPlanSummary");
    videoSetPlanSummaryLabel->setWordWrap(true);
    videoSetPlanSummaryLabel->setProperty("sectionTitle", true);
    planLayout->addWidget(videoSetPlanSummaryLabel);
    videoSetPlanMetricsLabel = new QLabel();
    videoSetPlanMetricsLabel->setObjectName("videoSetAssistantPlanMetrics");
    videoSetPlanMetricsLabel->setWordWrap(true);
    planLayout->addWidget(videoSetPlanMetricsLabel);
    videoSetPlanSafetyLabel = new QLabel(
        "Estimates may differ from actual encoded sizes. The source file will not be modified. "
        "Final recovery is accepted only after SHA-256 verification.");
    videoSetPlanSafetyLabel->setWordWrap(true);
    videoSetPlanSafetyLabel->setProperty("muted", true);
    planLayout->addWidget(videoSetPlanSafetyLabel);
    videoSetPartDetailsButton = new QToolButton();
    videoSetPartDetailsButton->setObjectName("videoSetPartDetailsToggle");
    videoSetPartDetailsButton->setText("Show part details");
    videoSetPartDetailsButton->setCheckable(true);
    videoSetPartDetailsButton->setArrowType(Qt::RightArrow);
    videoSetPartDetailsButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    planLayout->addWidget(videoSetPartDetailsButton);
    videoSetAssistantPlanTable = new QTableWidget(0, 6);
    videoSetAssistantPlanTable->setObjectName("videoSetAssistantPlanTable");
    videoSetAssistantPlanTable->setHorizontalHeaderLabels(
        {"Part", "Payload bytes", "Frames", "Duration", "Estimated size", "Status"});
    videoSetAssistantPlanTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);
    videoSetAssistantPlanTable->setVisible(false);
    planLayout->addWidget(videoSetAssistantPlanTable);
    planLayout->addStretch();
    auto *planBack = new QPushButton("Back");
    planBack->setObjectName("videoSetAssistantPlanBack");
    planBack->setProperty("vsxRole", "ghost");
    videoSetCreateVideosButton = new QPushButton("Create Videos");
    videoSetCreateVideosButton->setObjectName("videoSetAssistantCreateVideos");
    addNavigation(plan, planBack, videoSetCreateVideosButton);

    // 4: Encode progress
    auto *progress = makePage(
        "4. Create and verify videos",
        "Each completed part is decoded and checked locally before it is accepted.");
    progress->setObjectName("videoSetAssistantProgressPage");
    progress->setProperty("workflowPage", true);
    auto *progressLayout = pageLayout(progress);
    videoSetAssistantProgress = new QProgressBar();
    videoSetAssistantProgress->setObjectName("videoSetAssistantProgress");
    videoSetAssistantProgress->setRange(0, 100);
    progressLayout->addWidget(videoSetAssistantProgress);
    videoSetAssistantProgress->setVisible(false);
    // Figures first, then the three stages the backend really goes through.
    // Text-only by design: the part grid / Data Path visuals stay removed.
    videoSetEncodeMetrics = new QWidget();
    videoSetEncodeMetrics->setObjectName("videoSetEncodeMetrics");
    auto *encodeMetrics = new QHBoxLayout(videoSetEncodeMetrics);
    encodeMetrics->setContentsMargins(0, 0, 0, 0);
    encodeMetrics->setSpacing(vidstorex_ui::Spacing::Sm);
    for (int index = 0; index < 4; ++index) {
        auto *metric = new QFrame();
        metric->setObjectName(QString("videoSetEncodeMetric%1").arg(index));
        metric->setProperty("metricCard", true);
        auto *metricLayout = new QVBoxLayout(metric);
        metricLayout->setContentsMargins(12, 10, 12, 10);
        metricLayout->setSpacing(2);
        auto *value = new QLabel(QString::fromUtf8("—"));
        value->setObjectName(
            QString("videoSetEncodeMetricValue%1").arg(index));
        value->setAlignment(Qt::AlignCenter);
        value->setProperty("metricValue", true);
        auto *title = new QLabel();
        title->setObjectName(
            QString("videoSetEncodeMetricTitle%1").arg(index));
        title->setAlignment(Qt::AlignCenter);
        title->setProperty("muted", true);
        metricLayout->addWidget(value);
        metricLayout->addWidget(title);
        videoSetEncodeMetricValues.push_back(value);
        videoSetEncodeMetricTitles.push_back(title);
        encodeMetrics->addWidget(metric, 1);
    }
    progressLayout->addWidget(videoSetEncodeMetrics);
    auto *encodeStages = new VidStoreXGlassFrame();
    videoSetEncodeStages = encodeStages;
    encodeStages->setObjectName("videoSetEncodeStages");
    encodeStages->setProperty("vsxSurface", "raised");
    auto *stageGrid = new QGridLayout(encodeStages);
    stageGrid->setContentsMargins(16, 12, 16, 12);
    stageGrid->setHorizontalSpacing(vidstorex_ui::Spacing::Md);
    stageGrid->setVerticalSpacing(vidstorex_ui::Spacing::Md);
    stageGrid->setColumnStretch(1, 1);
    for (int index = 0; index < 3; ++index) {
        auto *marker = new QLabel();
        marker->setObjectName(
            QString("videoSetEncodeStageMarker%1").arg(index));
        marker->setFixedSize(20, 20);
        marker->setProperty("stageMarker", -1);
        auto *title = new QLabel();
        title->setObjectName(
            QString("videoSetEncodeStageTitle%1").arg(index));
        auto *detail = new QLabel();
        detail->setObjectName(
            QString("videoSetEncodeStageDetail%1").arg(index));
        detail->setProperty("muted", true);
        detail->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        stageGrid->addWidget(marker, index, 0, Qt::AlignVCenter);
        stageGrid->addWidget(title, index, 1);
        stageGrid->addWidget(detail, index, 2);
        videoSetEncodeStageMarkers.push_back(marker);
        videoSetEncodeStageTitles.push_back(title);
        videoSetEncodeStageDetails.push_back(detail);
    }
    progressLayout->addWidget(encodeStages);
    // Outcome notices: a warning when stopped, a success line when done.
    videoSetProgressPhaseLabel = new QLabel();
    videoSetProgressPhaseLabel->setObjectName("videoSetAssistantPhase");
    videoSetProgressPhaseLabel->setWordWrap(true);
    videoSetProgressPhaseLabel->setVisible(false);
    videoSetProgressPartLabel = new QLabel();
    videoSetProgressPartLabel->setObjectName("videoSetAssistantCurrentPart");
    videoSetProgressPartLabel->setWordWrap(true);
    videoSetProgressPartLabel->setVisible(false);
    progressLayout->addWidget(videoSetProgressPhaseLabel);
    progressLayout->addWidget(videoSetProgressPartLabel);
    progressLayout->addStretch();
    videoSetProgressResumeButton = new QPushButton("Resume");
    videoSetProgressResumeButton->setObjectName("videoSetAssistantResume");
    videoSetProgressOpenFolderButton = new QPushButton("Open Videos Folder");
    videoSetProgressOpenFolderButton->setObjectName(
        "videoSetAssistantProgressOpenFolder");
    // Primary button: draw the folder in the on-accent ink, not muted text.
    videoSetProgressOpenFolderButton->setIcon(vidstorex_ui::navigationIcon(
        vidstorex_ui::NavigationSymbol::Folder,
        vidstorex_ui::themeTokens(palette()).onAccent));
    videoSetCreateResultCardButton = new QPushButton("Save Result Card");
    videoSetCreateResultCardButton->setObjectName(
        "videoSetCreateResultCardButton");
    videoSetProgressContinueButton = new QPushButton("Continue to upload guide");
    videoSetProgressContinueButton->setObjectName("videoSetAssistantProgressContinue");
    configureActionRow(progress,
        {videoSetProgressResumeButton, videoSetProgressOpenFolderButton,
         videoSetCreateResultCardButton},
        {videoSetProgressContinueButton});

    // 5: Upload guide
    auto *upload = makePage(
        "5. Upload to YouTube",
        "Upload your Reliquary videos to YouTube and add them to one playlist.");
    upload->setObjectName("videoSetAssistantUploadPage");
    upload->setProperty("workflowPage", true);
    auto *uploadLayout = pageLayout(upload);
    auto *instructions = new VidStoreXGlassFrame();
    instructions->setProperty("vsxSurface", "raised");
    auto *instructionList = new QGridLayout(instructions);
    instructionList->setColumnStretch(1, 1);
    const QStringList instructionTexts{
        "Open the videos folder.",
        "Upload all parts to YouTube.",
        "Set them to Unlisted when possible.",
        "Wait for 1080p processing to finish.",
        "Add the videos to one playlist."};
    for (int index = 0; index < instructionTexts.size(); ++index) {
        auto *number = new QLabel(QString::number(index + 1));
        number->setProperty("vsxRole", "badge");
        auto *text = new QLabel(instructionTexts[index]);
        text->setWordWrap(true);
        text->setProperty("i18nSource", instructionTexts[index]);
        instructionList->addWidget(number, index, 0, Qt::AlignTop);
        instructionList->addWidget(text, index, 1);
    }
    uploadLayout->addWidget(instructions);
    youtubeSyncOperationCard = new QFrame();
    youtubeSyncOperationCard->setObjectName("youtubeSyncCard");
    youtubeSyncOperationCard->setProperty("vsxSurface", "raised");
    auto *syncLayout = new QVBoxLayout(youtubeSyncOperationCard);
    auto *syncTitle = new QLabel("YouTube Sync  •  Experimental");
    syncTitle->setObjectName("youtubeSyncTitle");
    syncTitle->setProperty("sectionTitle", true);
    syncTitle->setProperty("i18nSource", "YouTube Sync  •  Experimental");
    syncLayout->addWidget(syncTitle);
    videoSetYouTubeSyncStatus = new QLabel(
        "Optional official API upload. Manual upload always remains available.");
    videoSetYouTubeSyncStatus->setObjectName("youtubeSyncStatus");
    videoSetYouTubeSyncStatus->setWordWrap(true);
    videoSetYouTubeSyncStatus->setProperty(
        "i18nSource",
        "Optional official API upload. Manual upload always remains available.");
    syncLayout->addWidget(videoSetYouTubeSyncStatus);
    videoSetYouTubeSyncProgress = new QProgressBar();
    videoSetYouTubeSyncProgress->setObjectName("youtubeSyncProgress");
    videoSetYouTubeSyncProgress->setRange(0, 100);
    syncLayout->addWidget(videoSetYouTubeSyncProgress);
    auto *syncActions = new QHBoxLayout();
    videoSetYouTubeSyncButton = new QPushButton("Upload with YouTube Sync");
    videoSetYouTubeSyncButton->setObjectName("youtubeSyncStartButton");
    videoSetYouTubeSyncPauseButton = new QPushButton("Pause Upload");
    videoSetYouTubeSyncPauseButton->setObjectName("youtubeSyncPauseButton");
    videoSetYouTubeSyncPauseButton->setEnabled(false);
    syncActions->addWidget(videoSetYouTubeSyncButton);
    syncActions->addWidget(videoSetYouTubeSyncPauseButton);
    syncActions->addStretch();
    syncLayout->addLayout(syncActions);
    auto *uploadPrivacy = new QLabel(
        "Upload the videos manually. You can recover your file later by pasting the playlist link into Reliquary.");
    uploadPrivacy->setObjectName("videoSetUploadPrivacyNotice");
    uploadPrivacy->setProperty("muted", true);
    uploadPrivacy->setProperty("i18nSource",
        "Upload the videos manually. You can recover your file later by pasting the playlist link into Reliquary.");
    uploadLayout->addWidget(uploadPrivacy);
    auto *uploadActions = new QHBoxLayout();
    videoSetOpenVideosButton = new QPushButton("Open Videos Folder");
    videoSetOpenVideosButton->setObjectName("videoSetOpenVideosFolderButton");
    videoSetOpenYouTubeButton = new QPushButton("Open YouTube");
    videoSetOpenYouTubeButton->setObjectName("videoSetOpenYouTubeButton");
    videoSetOpenChecklistButton = new QPushButton("Open Upload Checklist");
    uploadActions->addWidget(videoSetOpenVideosButton);
    uploadActions->addWidget(videoSetOpenYouTubeButton);
    uploadActions->addWidget(videoSetOpenChecklistButton);
    uploadLayout->addLayout(uploadActions);
    uploadLayout->addStretch();
    videoSetUploadedButton = new QPushButton("I have uploaded the videos");
    videoSetUploadedButton->setObjectName("videoSetAssistantUploaded");
    addNavigation(upload, nullptr, videoSetUploadedButton);

    // 6: Download
    auto *download = makePage(
        "6. Download YouTube's processed copies",
        "Paste the playlist link. Reliquary calls yt-dlp directly without PowerShell, cookies, login, or shell command construction.");
    download->setObjectName("videoSetAssistantDownloadPage");
    download->setProperty("workflowPage", true);
    auto *downloadLayout = pageLayout(download);
    auto *downloadForm = new QGridLayout();
    videoSetPlaylistUrlEdit = new QLineEdit();
    videoSetPlaylistUrlEdit->setObjectName("videoSetPlaylistUrl");
    videoSetPlaylistUrlEdit->setPlaceholderText(
        "https://www.youtube.com/playlist?list=...");
    videoSetDownloadButton = new QPushButton("Download Processed Videos");
    videoSetDownloadButton->setObjectName("videoSetDownloadReturnedVideos");
    downloadForm->addWidget(new QLabel("Playlist URL:"), 0, 0);
    downloadForm->addWidget(videoSetPlaylistUrlEdit, 0, 1);
    downloadLayout->addLayout(downloadForm);
    auto *downloadAlternatives = new QHBoxLayout();
    videoSetSelectYtDlpButton = new QPushButton("Select yt-dlp executable");
    videoSetManualReturnedButton = new QPushButton("Choose returned videos manually");
    downloadAlternatives->addWidget(videoSetSelectYtDlpButton);
    downloadAlternatives->addWidget(videoSetManualReturnedButton);
    downloadLayout->addLayout(downloadAlternatives);
    videoSetDownloadStatusLabel = new QLabel("Waiting for a playlist link.");
    videoSetDownloadStatusLabel->setObjectName("videoSetDownloadStatus");
    videoSetDownloadStatusLabel->setWordWrap(true);
    downloadLayout->addWidget(videoSetDownloadStatusLabel);
    videoSetDownloadProgress = new QProgressBar();
    videoSetDownloadProgress->setRange(0, 100);
    downloadLayout->addWidget(videoSetDownloadProgress);
    videoSetDownloadProgress->setVisible(false);
    downloadLayout->addStretch();
    configureActionRow(download,
        {videoSetSelectYtDlpButton, videoSetManualReturnedButton},
        {videoSetDownloadButton});

    // 7: Scan and recovery setup
    auto *scan = makePage(
        "7. Check parts and recover",
        "Select a set, manifest, or returned-video folder. Embedded metadata identifies parts even when files are renamed or shuffled.");
    scan->setObjectName("videoSetAssistantRecoverPage");
    scan->setProperty("workflowPage", true);
    auto *scanLayout = pageLayout(scan);
    auto *instantCard = new VidStoreXGlassFrame();
    instantCard->setObjectName("instantPlaylistRecoveryCard");
    instantCard->setProperty("vsxSurface", "raised");
    auto *instantLayout = new QGridLayout(instantCard);
    instantLayout->setContentsMargins(8, 4, 8, 4);
    instantLayout->setVerticalSpacing(2);
    auto *instantTitle = new QLabel(tr("YouTube playlist"));
    instantTitle->setObjectName("instantPlaylistRecoveryTitle");
    instantTitle->setProperty("sectionTitle", true);
    instantTitle->setProperty("i18nSource", "YouTube playlist");
    videoSetInstantPlaylistEdit = new QLineEdit();
    videoSetInstantPlaylistEdit->setObjectName("instantPlaylistUrl");
    videoSetInstantPlaylistEdit->setPlaceholderText(
        "Paste a YouTube playlist link");
    videoSetInstantRecoverButton = new QPushButton("Recover from Playlist");
    videoSetInstantRecoverButton->setObjectName("instantPlaylistRecoverButton");
    videoSetInstantRecoverButton->setEnabled(false);
    videoSetInstantRecoverButton->setSizePolicy(
        QSizePolicy::Maximum, QSizePolicy::Fixed);
    videoSetInstantRecoveryStatus = new QLabel(
        "Paste a playlist link to download, scan, and recover one complete set.");
    videoSetInstantRecoveryStatus->setObjectName("instantPlaylistRecoveryStatus");
    instantTitle->setBuddy(videoSetInstantPlaylistEdit);
    videoSetInstantRecoveryStatus->setWordWrap(true);
    instantLayout->addWidget(instantTitle, 0, 0, 1, 3);
    instantLayout->addWidget(videoSetInstantPlaylistEdit, 1, 0, 1, 2);
    instantLayout->addWidget(videoSetInstantRecoverButton, 1, 2);
    instantLayout->addWidget(videoSetInstantRecoveryStatus, 2, 0, 1, 3);
    scanLayout->addWidget(instantCard);
    auto *localCard = new VidStoreXGlassFrame();
    localCard->setProperty("vsxSurface", "raised");
    auto *scanForm = new QGridLayout(localCard);
    auto *localTitle = new QLabel(tr("Local videos"));
    localTitle->setProperty("sectionTitle", true);
    localTitle->setProperty("i18nSource", "Local videos");
    videoSetAssistantRecoveryInputEdit = new QLineEdit();
    videoSetAssistantRecoveryInputEdit->setObjectName("videoSetAssistantReturnedPath");
    videoSetAssistantRecoveryInputEdit->setPlaceholderText(
        "Video Set folder, set_manifest.json, video, or returned folder");
    auto *scanBrowse = new QPushButton("Choose folder...");
    scanBrowse->setObjectName("videoSetAssistantChooseReturnedFolder");
    auto *scanFileBrowse = new QPushButton("Choose manifest or video...");
    scanFileBrowse->setObjectName("videoSetAssistantChooseReturnedFile");
    videoSetAssistantRecoveryOutputEdit = new QLineEdit();
    videoSetAssistantRecoveryOutputEdit->setObjectName("videoSetAssistantRecoveryOutput");
    videoSetAssistantRecoveryOutputEdit->setPlaceholderText("Recovered output folder");
    auto *scanOutputBrowse = new QPushButton("Output folder...");
    scanOutputBrowse->setObjectName("videoSetAssistantChooseRecoveryOutput");
    for (auto *button : {scanBrowse, scanFileBrowse, scanOutputBrowse})
        button->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    scanForm->setColumnStretch(1, 1);
    scanForm->setColumnStretch(2, 0);
    auto *localActions = new QHBoxLayout();
    localActions->addWidget(scanBrowse);
    localActions->addWidget(scanFileBrowse);
    auto *returnedLabel = new QLabel("Set or videos:");
    returnedLabel->setBuddy(videoSetAssistantRecoveryInputEdit);
    scanForm->addWidget(localTitle, 0, 0, 1, 3);
    scanForm->addWidget(returnedLabel, 1, 0);
    scanForm->addWidget(videoSetAssistantRecoveryInputEdit, 1, 1);
    scanForm->addLayout(localActions, 1, 2);
    auto *localHint = new QLabel(QT_TR_NOOP(
        "For local videos, select a source and then Check Videos."));
    localHint->setWordWrap(true);
    scanForm->addWidget(localHint, 2, 0, 1, 3);
    scanLayout->addWidget(localCard);
    auto *outputForm = new QHBoxLayout();
    auto *outputLabel = new QLabel("Recovered file folder:");
    outputLabel->setBuddy(videoSetAssistantRecoveryOutputEdit);
    outputForm->addWidget(outputLabel);
    outputForm->addWidget(videoSetAssistantRecoveryOutputEdit, 1);
    outputForm->addWidget(scanOutputBrowse);
    scanLayout->addLayout(outputForm);
    auto *recoveryPasswordForm = new QHBoxLayout();
    videoSetRecoveryPasswordEdit = new QLineEdit();
    videoSetRecoveryPasswordEdit->setObjectName("videoSetAssistantRecoveryPassword");
    videoSetRecoveryPasswordEdit->setEchoMode(QLineEdit::Password);
    videoSetRecoveryPasswordEdit->setAttribute(Qt::WA_InputMethodEnabled, false);
    videoSetRecoveryPasswordEdit->setPlaceholderText("Only for encrypted Video Sets");
    auto *recoveryPasswordLabel = new QLabel("Password:");
    recoveryPasswordLabel->setBuddy(videoSetRecoveryPasswordEdit);
    recoveryPasswordForm->addWidget(recoveryPasswordLabel);
    recoveryPasswordForm->addWidget(videoSetRecoveryPasswordEdit, 1);
    scanLayout->addLayout(recoveryPasswordForm);
    videoSetScanOutcome = new VidStoreXGlassFrame();
    videoSetScanOutcome->setProperty("vsxSurface", "raised");
    auto *outcomeLayout = new QVBoxLayout(videoSetScanOutcome);
    videoSetScanSummaryLabel = new QLabel();
    videoSetScanSummaryLabel->setObjectName("videoSetAssistantScanSummary");
    videoSetScanSummaryLabel->setWordWrap(true);
    videoSetScanSummaryLabel->setProperty("sectionTitle", true);
    outcomeLayout->addWidget(videoSetScanSummaryLabel);
    videoSetRecoveryAvailabilityLabel = new QLabel();
    videoSetRecoveryAvailabilityLabel->setObjectName("videoSetRecoveryAvailability");
    videoSetRecoveryAvailabilityLabel->setWordWrap(true);
    outcomeLayout->addWidget(videoSetRecoveryAvailabilityLabel);
    videoSetScanIssuesLabel = new QLabel();
    videoSetScanIssuesLabel->setObjectName("videoSetScanIssues");
    videoSetScanIssuesLabel->setTextFormat(Qt::PlainText);
    videoSetScanIssuesLabel->setWordWrap(true);
    outcomeLayout->addWidget(videoSetScanIssuesLabel);
    scanLayout->insertWidget(2, videoSetScanOutcome);
    videoSetScanMetrics = new QWidget();
    auto *scanMetrics = new QHBoxLayout(videoSetScanMetrics);
    scanMetrics->setContentsMargins(0, 0, 0, 0);
    const QStringList metricNames{
        "Verified", "Missing", "Corrupt", "Duplicates", "Conflicts"};
    for (int index = 0; index < metricNames.size(); ++index) {
        auto *metric = new QFrame();
        metric->setObjectName(QString("videoSetScanMetric%1").arg(index));
        metric->setProperty("metricCard", true);
        auto *metricLayout = new QVBoxLayout(metric);
        auto *value = new QLabel("0");
        value->setObjectName(QString("videoSetScanMetricValue%1").arg(index));
        value->setAlignment(Qt::AlignCenter);
        value->setProperty("metricValue", true);
        auto *title = new QLabel(metricNames[index]);
        title->setObjectName(QString("videoSetScanMetricTitle%1").arg(index));
        title->setAlignment(Qt::AlignCenter);
        metricLayout->addWidget(value);
        metricLayout->addWidget(title);
        videoSetScanMetricValues.push_back(value);
        videoSetScanMetricTitles.push_back(title);
        scanMetrics->addWidget(metric);
    }
    scanLayout->addWidget(videoSetScanMetrics);
    videoSetDetectedSetsList = new QListWidget();
    videoSetDetectedSetsList->setObjectName("videoSetDetectedSetsList");
    videoSetDetectedSetsList->setMaximumHeight(48);
    scanLayout->addWidget(videoSetDetectedSetsList);
    videoSetAssistantScanButton = new QPushButton("Check Videos");
    videoSetAssistantScanButton->setObjectName("videoSetAssistantScan");
    videoSetOpenReturnedButton = new QPushButton("Open Returned Folder");
    videoSetAssistantRecoverButton = new QPushButton("Recover Original File");
    videoSetAssistantRecoverButton->setObjectName("videoSetAssistantRecover");
    configureActionRow(scan,
        {videoSetOpenReturnedButton},
        {videoSetAssistantScanButton, videoSetAssistantRecoverButton});
    scanLayout->addStretch();

    // 8: Recovery progress
    auto *recovery = makePage(
        "8. Recover and verify the file",
        "The partial output remains private to this set until every part and the final full-file SHA-256 are verified.");
    recovery->setObjectName("videoSetAssistantRecoveryProgressPage");
    recovery->setProperty("workflowPage", true);
    auto *recoveryLayout = pageLayout(recovery);
    videoSetRecoveryProgressBar = new QProgressBar();
    videoSetRecoveryProgressBar->setRange(0, 0);
    recoveryLayout->addWidget(videoSetRecoveryProgressBar);
    videoSetRecoveryProgressBar->setVisible(false);
    videoSetRecoveryProgressLabel = new QLabel("Reading returned video");
    videoSetRecoveryProgressLabel->setObjectName("videoSetAssistantRecoveryPhase");
    recoveryLayout->addWidget(videoSetRecoveryProgressLabel);
    recoveryLayout->addStretch();

    // 9: Done
    auto *done = makePage(
        "Done",
        "Recovery is successful only when the final SHA-256 matches.");
    done->setObjectName("videoSetAssistantDonePage");
    done->setProperty("workflowPage", true);
    auto *doneLayout = pageLayout(done);
    videoSetSuccessIcon = new QLabel();
    videoSetSuccessIcon->setObjectName("videoSetSuccessIcon");
    videoSetSuccessIcon->setPixmap(vidstorex_ui::verifiedBadge(
        palette(), 36, qMax<qreal>(2.0, devicePixelRatioF())));
    auto *successHeader = new QHBoxLayout();
    successHeader->addWidget(videoSetSuccessIcon);
    videoSetSuccessLabel = new QLabel("Your file was recovered exactly.");
    videoSetSuccessLabel->setObjectName("videoSetAssistantExactSuccess");
    videoSetSuccessLabel->setProperty("pageTitle", true);
    successHeader->addWidget(videoSetSuccessLabel, 1);
    doneLayout->addLayout(successHeader);
    videoSetSuccessRail = new VidStoreXSignalRail();
    videoSetSuccessRail->setObjectName("videoSetSuccessSignalRail");
    videoSetSuccessRail->setAccessibleName({});
    doneLayout->addWidget(videoSetSuccessRail);
    auto *successVerification = new QLabel(
        "VERIFIED BLOCKS → FULL-FILE SHA-256 → EXACT OUTPUT");
    successVerification->setObjectName("videoSetSuccessVerificationStrip");
    successVerification->setProperty("eyebrow", true);
    successVerification->setProperty("i18nSource",
        "VERIFIED BLOCKS → FULL-FILE SHA-256 → EXACT OUTPUT");
    doneLayout->addWidget(successVerification);
    videoSetSuccessDetailsLabel = new QLabel();
    videoSetSuccessDetailsLabel->setObjectName(
        "videoSetSuccessDetailsText");
    videoSetSuccessDetailsLabel->setWordWrap(true);
    videoSetSuccessDetailsLabel->setTextFormat(Qt::PlainText);
    auto *successDetailsCard = new VidStoreXGlassFrame();
    successDetailsCard->setObjectName("videoSetSuccessDetailsCard");
    successDetailsCard->setProperty("vsxSurface", "raised");
    auto *successDetailsLayout = new QVBoxLayout(successDetailsCard);
    successDetailsLayout->addWidget(videoSetSuccessDetailsLabel);
    doneLayout->addWidget(successDetailsCard);
    auto *doneActions = new QHBoxLayout();
    videoSetOpenRecoveredButton = new QPushButton("Open Recovered File Location");
    videoSetOpenRecoveredButton->setObjectName("videoSetOpenRecoveredLocation");
    videoSetOpenSetFolderButton = new QPushButton("Open Set Folder");
    videoSetOpenSetFolderButton->setObjectName("videoSetOpenSetFolder");
    videoSetCopyShaButton = new QPushButton("Copy SHA-256");
    videoSetRecoveryResultCardButton = new QPushButton("Save Result Card");
    videoSetRecoveryResultCardButton->setObjectName(
        "videoSetRecoveryResultCardButton");
    videoSetReturnHomeButton = new QPushButton("Return Home");
    doneActions->addWidget(videoSetOpenRecoveredButton);
    doneActions->addWidget(videoSetRecoveryResultCardButton);
    doneActions->addWidget(videoSetOpenSetFolderButton);
    doneActions->addWidget(videoSetCopyShaButton);
    doneActions->addStretch();
    doneActions->addWidget(videoSetReturnHomeButton);
    doneLayout->addLayout(doneActions);
    doneLayout->addStretch();

    // 10: Dedicated Recent history. Home keeps only a compact preview.
    videoSetRecentPage = makePage(
        "Recent",
        "Quickly return to your recently created and recovered Video Sets.");
    videoSetRecentPage->setObjectName("videoSetRecentPage");
    videoSetRecentPageTitle = videoSetAssistantPageHeadings.back();
    videoSetRecentPageTitle->setObjectName("videoSetRecentPageTitle");
    videoSetRecentPageDescription = videoSetAssistantPageSubtitles.back();
    videoSetRecentPageDescription->setObjectName(
        "videoSetRecentPageDescription");
    auto *recentPageLayout = pageLayout(videoSetRecentPage);
    auto *recentFullGroup = new VidStoreXGlassFrame();
    recentFullGroup->setObjectName("videoSetRecentFullGroup");
    recentFullGroup->setProperty("card", true);
    auto *recentFullLayout = new QVBoxLayout(recentFullGroup);
    recentFullLayout->setContentsMargins(16, 12, 16, 12);
    recentFullLayout->setSpacing(8);
    auto *recentFullHeader = new QHBoxLayout();
    recentFullHeader->setSpacing(vidstorex_ui::Layout::CompactActionGap);
    auto *recentFullHeading = new QLabel("Recent Video Sets");
    recentFullHeading->setObjectName("videoSetRecentFullHeading");
    recentFullHeading->setProperty("sectionTitle", true);
    recentFullHeader->addWidget(recentFullHeading);
    recentFullHeader->addStretch();
    videoSetRecentFullContinueButton = new QPushButton("Continue");
    videoSetRecentFullContinueButton->setObjectName(
        "videoSetRecentFullContinueButton");
    videoSetRecentFullOpenFolderButton = new QPushButton("Open Folder");
    videoSetRecentFullOpenFolderButton->setObjectName(
        "videoSetRecentFullOpenFolderButton");
    videoSetRecentFullRemoveButton = new QPushButton(
        QString::fromUtf8("•••"));
    videoSetRecentFullRemoveButton->setObjectName(
        "videoSetRecentFullOverflow");
    videoSetRecentFullRemoveButton->setAccessibleName(
        "More recent set actions");
    auto *recentFullMenu = new QMenu(videoSetRecentFullRemoveButton);
    auto *recentFullShowManifestAction = recentFullMenu->addAction(
        "Technical details");
    recentFullShowManifestAction->setObjectName(
        "recentFullShowManifestAction");
    auto *recentFullCopyManifestAction = recentFullMenu->addAction(
        "Copy manifest location");
    recentFullCopyManifestAction->setObjectName(
        "recentFullCopyManifestAction");
    auto *recentFullOpenReportAction = recentFullMenu->addAction(
        "Open report");
    recentFullOpenReportAction->setObjectName("recentFullOpenReportAction");
    recentFullMenu->addSeparator();
    auto *recentFullRemoveAction = recentFullMenu->addAction(
        "Remove from list");
    recentFullRemoveAction->setObjectName("recentFullRemoveAction");
    videoSetRecentFullRemoveButton->setMenu(recentFullMenu);
    recentFullHeader->addWidget(videoSetRecentFullContinueButton);
    recentFullHeader->addWidget(videoSetRecentFullOpenFolderButton);
    recentFullHeader->addWidget(videoSetRecentFullRemoveButton);
    recentFullLayout->addLayout(recentFullHeader);
    videoSetRecentFullList = new QListWidget();
    videoSetRecentFullList->setObjectName("videoSetRecentFullList");
    videoSetRecentFullList->setVerticalScrollMode(
        QAbstractItemView::ScrollPerPixel);
    videoSetRecentFullList->setHorizontalScrollBarPolicy(
        Qt::ScrollBarAlwaysOff);
    videoSetRecentFullList->setSizePolicy(QSizePolicy::Expanding,
                                          QSizePolicy::Expanding);
    recentFullLayout->addWidget(videoSetRecentFullList, 1);
    videoSetRecentFullEmptyState = new QFrame();
    videoSetRecentFullEmptyState->setObjectName(
        "videoSetRecentFullEmptyState");
    auto *recentFullEmptyLayout = new QVBoxLayout(
        videoSetRecentFullEmptyState);
    videoSetRecentFullEmptyLabel = new QLabel(
        "No recent Video Sets yet.\nWhen you create or recover a Video Set, it will appear here.");
    videoSetRecentFullEmptyLabel->setObjectName(
        "videoSetRecentFullEmptyLabel");
    videoSetRecentFullEmptyLabel->setWordWrap(true);
    videoSetRecentFullEmptyLabel->setAlignment(Qt::AlignCenter);
    videoSetRecentFullEmptyCreateButton = new QPushButton(
        "Create a Video Set");
    videoSetRecentFullEmptyCreateButton->setObjectName(
        "videoSetRecentFullEmptyCreate");
    videoSetRecentFullEmptyCreateButton->setProperty("vsxRole", "secondary");
    recentFullEmptyLayout->addStretch();
    recentFullEmptyLayout->addWidget(videoSetRecentFullEmptyLabel);
    recentFullEmptyLayout->addWidget(
        videoSetRecentFullEmptyCreateButton, 0, Qt::AlignHCenter);
    recentFullEmptyLayout->addStretch();
    recentFullLayout->addWidget(videoSetRecentFullEmptyState, 1);
    recentPageLayout->addWidget(recentFullGroup, 1);

    // Technical output is available but hidden in the normal workflow.
    pageRoot->removeWidget(videoSetLog);
    videoSetTechnicalLogButton = new QToolButton();
    videoSetTechnicalLogButton->setObjectName("videoSetTechnicalLogToggle");
    videoSetTechnicalLogButton->setText("Show technical log");
    videoSetTechnicalLogButton->setCheckable(true);
    videoSetTechnicalLogButton->setArrowType(Qt::RightArrow);
    videoSetTechnicalLogButton->setToolButtonStyle(
        Qt::ToolButtonTextBesideIcon);
    operationDetailsLayout->addWidget(videoSetTechnicalLogButton);
    videoSetLog->setObjectName("videoSetTechnicalLog");
    videoSetLog->setVisible(false);
    videoSetLog->setFontFamily("Consolas");
    videoSetLog->setMaximumHeight(180);
    videoSetLog->document()->setMaximumBlockCount(5000);
    operationDetailsLayout->addWidget(videoSetLog);

    // Keep every established manual control together on its own Advanced page.
    pageRoot->removeWidget(classicEncodeGroup);
    pageRoot->removeWidget(videoSetPlanTable);
    pageRoot->removeWidget(videoSetProgress);
    pageRoot->removeWidget(classicRecoveryGroup);
    videoSetClassicToolsGroup = new QGroupBox("Classic Video Set Tools");
    videoSetClassicToolsGroup->setObjectName("videoSetClassicTools");
    videoSetClassicToolsGroup->setCheckable(false);
    auto *classicLayout = new QVBoxLayout(videoSetClassicToolsGroup);
    classicLayout->addWidget(classicEncodeGroup);
    classicLayout->addWidget(videoSetPlanTable);
    classicLayout->addWidget(videoSetProgress);
    classicLayout->addWidget(classicRecoveryGroup);
    pageRoot->addWidget(videoSetClassicToolsGroup);

    const QSettings settings;
    const bool advancedVisible = settings.value(
        "videoSet/advancedVisible", false).toBool();
    videoSetAdvancedSettingsButton->setChecked(advancedVisible);
    videoSetAdvancedSettingsWidget->setVisible(advancedVisible);
    videoSetAdvancedSettingsButton->setArrowType(
        advancedVisible ? Qt::DownArrow : Qt::RightArrow);
    videoSetClassicToolsGroup->setVisible(true);
    classicEncodeGroup->setVisible(true);
    videoSetPlanTable->setVisible(true);
    videoSetProgress->setVisible(true);
    classicRecoveryGroup->setVisible(true);
    setPathText(videoSetAssistantOutputEdit, settings.value(
        "ui/defaultVideoSetOutputFolder",
        settings.value("videoSet/lastOutputRoot",
            QStandardPaths::writableLocation(
                QStandardPaths::DocumentsLocation))).toString());
    videoSetPlaylistUrlEdit->setText(settings.value(
        "videoSet/lastPlaylistUrl").toString());
    setPathText(videoSetAssistantRecoveryOutputEdit, settings.value(
        "videoSet/lastRecoveryOutput",
        QStandardPaths::writableLocation(
            QStandardPaths::DocumentsLocation)).toString());

    videoSetPlanDebounceTimer = new QTimer(this);
    videoSetPlanDebounceTimer->setSingleShot(true);
    videoSetPlanDebounceTimer->setInterval(450);
    connect(videoSetPlanDebounceTimer, &QTimer::timeout,
            this, &DriveManagerUI::calculateVideoSetPlan);
    videoSetOperationTimer = new QTimer(this);
    videoSetOperationTimer->setInterval(1000);
    connect(videoSetOperationTimer, &QTimer::timeout, this, [this]() {
        if (videoSetOperationProgress.tick(
                QDateTime::currentMSecsSinceEpoch()))
            renderVideoSetActivity();
    });
    videoSetOperationTimer->start();

    connect(videoSetWelcomeCreateButton, &QPushButton::clicked, this, [this]() {
        showVideoSetCreate();
    });
    connect(videoSetWelcomeRecoverButton, &QPushButton::clicked, this, [this]() {
        showVideoSetRecover();
    });
    connect(videoSetRecentFullEmptyCreateButton, &QPushButton::clicked,
            this, &DriveManagerUI::showVideoSetCreate);
    connect(sourceBack, &QPushButton::clicked, this, [this]() {
        videoSetWorkflow.reset();
        videoSetAssistantStack->setCurrentIndex(0);
        updateVideoSetAssistant();
    });
    const auto updateSource = [this]() {
        const QFileInfo file(videoSetAssistantInputEdit->text());
        const bool readable = file.exists() && file.isFile() && file.isReadable();
        const bool outputReady = !videoSetAssistantOutputEdit->text().trimmed().isEmpty();
        if (readable) {
            videoSetSourceInfoLabel->setText(
                tr("Name: %1\nSize: %2\nType: %3\nPath: %4\nThe original file will remain unchanged.")
                    .arg(file.fileName(),
                         QLocale().formattedDataSize(file.size()),
                         file.suffix().isEmpty()
                            ? tr("File")
                            : file.suffix().toUpper(),
                         QDir::toNativeSeparators(file.absoluteFilePath())));
            videoSetSourceInfoLabel->setToolTip(
                QDir::toNativeSeparators(file.absoluteFilePath()));
            videoSetAssistantInputBrowseButton->setText(tr("Change"));
            const auto &view = videoSetWorkflow.view();
            if (view.source_filename != file.fileName().toStdString() ||
                view.source_size != static_cast<uint64_t>(file.size()))
                videoSetWorkflow.select_source(
                    file.fileName().toStdString(),
                    static_cast<uint64_t>(file.size()));
        } else {
            videoSetSourceInfoLabel->setText(
                videoSetAssistantInputEdit->text().isEmpty()
                    ? tr("No file selected.")
                    : tr("This source file is missing or cannot be read."));
            videoSetAssistantInputBrowseButton->setText(tr("Choose file"));
        }
        if (!videoSetPlannedInputKey.isEmpty() &&
            videoSetPlannedInputKey != currentVideoSetPlanInputKey()) {
            videoSetPlannedInputKey.clear();
            videoSetWorkflow.invalidate_plan();
        }
        videoSetSourceContinueButton->setEnabled(readable && outputReady);
        updateVideoSetAssistant();
    };
    connect(videoSetAssistantInputEdit, &QLineEdit::textChanged,
            this, updateSource);
    connect(videoSetAssistantOutputEdit, &QLineEdit::textChanged,
            this, updateSource);
    connect(videoSetAssistantInputBrowseButton, &QPushButton::clicked,
            this, [this]() {
        const auto file = QFileDialog::getOpenFileName(
            this, tr("Choose the file to turn into videos"),
            QFileInfo(videoSetAssistantInputEdit->text()).absolutePath());
        if (!file.isEmpty()) setPathText(videoSetAssistantInputEdit, file);
    });
    connect(videoSetAssistantOutputBrowseButton, &QPushButton::clicked,
            this, [this]() {
        const auto folder = QFileDialog::getExistingDirectory(
            this, tr("Choose Video Set output folder"),
            videoSetAssistantOutputEdit->text());
        if (!folder.isEmpty()) setPathText(videoSetAssistantOutputEdit, folder);
    });
    connect(videoSetSourceContinueButton, &QPushButton::clicked,
            this, [this]() {
        videoSetAssistantStack->setCurrentIndex(2);
        updateVideoSetAssistant();
    });
    connect(modeBack, &QPushButton::clicked, this, [this]() {
        videoSetAssistantStack->setCurrentIndex(1);
        updateVideoSetAssistant();
    });
    const auto profileChanged = [this]() {
        const bool high = videoSetHighCapacityRadio->isChecked();
        const std::string desiredProfile = high
            ? "high-capacity" : "resilient";
        const std::string desiredConfig = QString::fromStdString(
            reliability_profile_config_id(
                high ? ReliabilityProfile::HighCapacity
                     : ReliabilityProfile::Local)).toStdString();
        if (videoSetWorkflow.view().selected_profile != desiredProfile ||
            videoSetWorkflow.view().config_id != desiredConfig) {
            videoSetWorkflow.select_profile(desiredProfile, desiredConfig);
            videoSetPlannedInputKey.clear();
        }
        updateProfileCardVisuals();
        updateVideoSetAssistant();
    };
    connect(videoSetResilientRadio, &QRadioButton::toggled,
            this, profileChanged);
    connect(videoSetAdvancedSettingsButton, &QToolButton::toggled,
            this, [this](const bool checked) {
        videoSetAdvancedSettingsWidget->setVisible(checked);
        videoSetAdvancedSettingsButton->setArrowType(
            checked ? Qt::DownArrow : Qt::RightArrow);
        updateWorkflowScroll();
    });
    const auto invalidatePlan = [this]() {
        videoSetPlannedInputKey.clear();
        videoSetWorkflow.invalidate_plan();
        if (videoSetAssistantStack->currentIndex() == 3)
            videoSetPlanDebounceTimer->start();
        updateVideoSetAssistant();
    };
    connect(videoSetAssistantTargetSpin,
            QOverload<int>::of(&QSpinBox::valueChanged), this,
            [invalidatePlan](int) { invalidatePlan(); });
    connect(videoSetAssistantMaximumSizeSpin,
            QOverload<int>::of(&QSpinBox::valueChanged), this,
            [invalidatePlan](int) { invalidatePlan(); });
    connect(videoSetAssistantReserveSpin,
            QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [invalidatePlan](double) { invalidatePlan(); });
    connect(videoSetModeContinueButton, &QPushButton::clicked,
            this, [this]() {
        if (currentVideoSetPlanMatches()) {
            videoSetAssistantStack->setCurrentIndex(kCreatePlanPage);
            updateVideoSetAssistant();
        } else {
            calculateVideoSetPlan();
        }
    });
    connect(planBack, &QPushButton::clicked, this, [this]() {
        videoSetAssistantStack->setCurrentIndex(2);
        updateVideoSetAssistant();
    });
    connect(videoSetPartDetailsButton, &QToolButton::toggled,
            this, [this](const bool checked) {
        videoSetAssistantPlanTable->setVisible(checked);
        videoSetPartDetailsButton->setText(
            checked ? tr("Hide part details") : tr("Show part details"));
        videoSetPartDetailsButton->setArrowType(
            checked ? Qt::DownArrow : Qt::RightArrow);
        updateWorkflowScroll();
    });
    connect(videoSetCreateVideosButton, &QPushButton::clicked,
            this, [this]() { startVideoSetEncode(false); });
    connect(videoSetProgressResumeButton, &QPushButton::clicked,
            this, [this]() { startVideoSetEncode(true); });
    connect(videoSetProgressContinueButton, &QPushButton::clicked,
            this, [this]() {
        videoSetWorkflow.show_upload_guide();
        updateVideoSetAssistant();
    });
    connect(videoSetProgressOpenFolderButton, &QPushButton::clicked,
            this, [this]() {
        if (!videoSetCurrentSetRoot.isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(
                    QDir(videoSetCurrentSetRoot).filePath("videos")));
    });
    connect(videoSetCreateResultCardButton, &QPushButton::clicked,
            this, &DriveManagerUI::showCreateResultCard);
    connect(videoSetAssistantCancelButton, &QPushButton::clicked,
            this, [this]() {
        if (videoSetDownloadProcess &&
            videoSetDownloadProcess->state() != QProcess::NotRunning) {
            if (QMessageBox::question(
                    this, "Cancel playlist download",
                    "Stop the yt-dlp child process? Already downloaded files "
                    "will remain in the returned folder.",
                    QMessageBox::Yes | QMessageBox::No,
                    QMessageBox::No) != QMessageBox::Yes) return;
            (void) videoSetOperationProgress.request_cancel(
                QDateTime::currentMSecsSinceEpoch());
            renderVideoSetActivity();
            videoSetCancelRequested = true;
            videoSetDownloadProcess->terminate();
            QTimer::singleShot(3000, videoSetDownloadProcess, [this]() {
                if (videoSetDownloadProcess &&
                    videoSetDownloadProcess->state() != QProcess::NotRunning)
                    videoSetDownloadProcess->kill();
            });
            return;
        }
        if (!videoSetProcess ||
            videoSetProcess->state() == QProcess::NotRunning) return;
        if (QMessageBox::question(
                this, "Pause Video Set operation",
                "Stop the current operation safely? Completed verified parts "
                "will be kept so you can continue later.",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No) != QMessageBox::Yes) return;
        videoSetCancelRequested = true;
        (void) videoSetOperationProgress.request_cancel(
            QDateTime::currentMSecsSinceEpoch());
        renderVideoSetActivity();
        videoSetProcess->terminate();
        QTimer::singleShot(3000, videoSetProcess, [this]() {
            if (videoSetProcess &&
                videoSetProcess->state() != QProcess::NotRunning)
                videoSetProcess->kill();
        });
    });
    connect(videoSetActivityRetryButton, &QPushButton::clicked,
            this, [this]() {
        if (videoSetLastAssistantArguments.isEmpty()) return;
        const auto command = videoSetLastAssistantArguments.front();
        if (command == "set-inspect") startVideoSetScan();
        else if (command == "set-recover") startVideoSetRecovery(true);
        else if (command == "set-encode") startVideoSetEncode(true);
        else if (command == "set-plan") calculateVideoSetPlan();
        else if (command == "yt-dlp") startVideoSetDownload();
    });
    connect(videoSetOpenVideosButton, &QPushButton::clicked, this, [this]() {
        if (!videoSetCurrentSetRoot.isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(
                QDir(videoSetCurrentSetRoot).filePath("videos")));
    });
    connect(videoSetOpenYouTubeButton, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(QUrl(QStringLiteral(
            "https://www.youtube.com/upload")));
    });
    connect(videoSetOpenChecklistButton, &QPushButton::clicked,
            this, [this]() {
        if (!videoSetCurrentSetRoot.isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(
                QDir(videoSetCurrentSetRoot).filePath("upload_checklist.md")));
    });
    connect(videoSetUploadedButton, &QPushButton::clicked, this, [this]() {
        videoSetWorkflow.acknowledge_upload();
        updateVideoSetAssistant();
    });
    connect(videoSetYouTubeSyncButton, &QPushButton::clicked,
            this, &DriveManagerUI::startYouTubeSync);
    connect(videoSetYouTubeSyncPauseButton, &QPushButton::clicked,
            this, [this]() {
        youtubeSyncOperation.clear();
        youtubeProcessingStartedMs = 0;
        youtubeProcessingPollAttempt = 0;
        if (youtubeReadinessProcess &&
            youtubeReadinessProcess->state() != QProcess::NotRunning)
            youtubeReadinessProcess->terminate();
        videoSetYouTubeSyncPauseButton->setEnabled(false);
        videoSetYouTubeSyncButton->setEnabled(true);
        videoSetYouTubeSyncButton->setText(tr("Resume Upload"));
        videoSetYouTubeSyncStatus->setText(tr(
            "Upload paused. Already uploaded videos remain on YouTube."));
        for (auto &part : youtubeRuntimeSyncState.parts)
            if (part.upload_state == youtube_sync::UploadState::Uploading ||
                part.upload_state == youtube_sync::UploadState::SessionCreated)
                part.upload_state = youtube_sync::UploadState::Paused;
        try {
            youtube_sync::write_sync_state_atomic(
                std::filesystem::path(youtubeSyncStatePath.toStdWString()),
                youtubeRuntimeSyncState);
        } catch (...) {}
    });
    connect(videoSetPlaylistUrlEdit, &QLineEdit::textChanged,
            this, [this](const QString &value) {
        const bool valid = video_set_workflow::is_youtube_playlist_url(
            value.toStdString());
        videoSetDownloadButton->setEnabled(valid);
        videoSetDownloadStatusLabel->setText(valid
            ? tr("Ready to download into this set's returned folder.")
            : tr("Enter a valid YouTube playlist URL containing list=."));
    });
    connect(videoSetDownloadButton, &QPushButton::clicked,
            this, &DriveManagerUI::startVideoSetDownload);
    connect(videoSetSelectYtDlpButton, &QPushButton::clicked,
            this, [this]() {
        const auto executable = QFileDialog::getOpenFileName(
            this, tr("Select yt-dlp executable"), {},
#ifdef Q_OS_WIN
            tr("Executable (yt-dlp.exe);;All files (*)")
#else
            tr("yt-dlp executable (yt-dlp);;All files (*)")
#endif
        );
        if (!executable.isEmpty()) {
            QSettings().setValue("videoSet/ytdlpPath", executable);
            videoSetDownloadStatusLabel->setText(
                tr("yt-dlp selected. Paste a playlist URL to continue."));
        }
    });
    connect(videoSetManualReturnedButton, &QPushButton::clicked,
            this, [this]() {
        const auto folder = QFileDialog::getExistingDirectory(
            this, tr("Choose returned videos folder"),
            videoSetAssistantRecoveryInputEdit->text());
        if (!folder.isEmpty()) {
            setPathText(videoSetAssistantRecoveryInputEdit, folder);
            videoSetAssistantStack->setCurrentIndex(7);
            videoSetScanSummaryLabel->setText(tr(
                "Returned videos selected. Choose Check Videos when you are ready."));
            videoSetAssistantScanButton->setFocus();
        }
    });
    connect(scanBrowse, &QPushButton::clicked, this, [this]() {
        const auto folder = QFileDialog::getExistingDirectory(
            this, tr("Choose Video Set or returned videos folder"),
            videoSetAssistantRecoveryInputEdit->text());
        if (!folder.isEmpty()) setPathText(videoSetAssistantRecoveryInputEdit, folder);
    });
    connect(scanFileBrowse, &QPushButton::clicked, this, [this]() {
        const auto file = QFileDialog::getOpenFileName(
            this, tr("Choose set_manifest.json or a Video Set video"),
            QFileInfo(videoSetAssistantRecoveryInputEdit->text()).absolutePath(),
            tr("Video Set inputs (set_manifest.json *.mkv *.mp4 *.webm *.avi *.mov);;All files (*)"));
        if (!file.isEmpty()) setPathText(videoSetAssistantRecoveryInputEdit, file);
    });
    connect(scanOutputBrowse, &QPushButton::clicked, this, [this]() {
        const auto folder = QFileDialog::getExistingDirectory(
            this, tr("Choose recovered output folder"),
            videoSetAssistantRecoveryOutputEdit->text());
        if (!folder.isEmpty()) setPathText(videoSetAssistantRecoveryOutputEdit, folder);
    });
    connect(videoSetAssistantScanButton, &QPushButton::clicked,
            this, &DriveManagerUI::startVideoSetScan);
    connect(videoSetInstantPlaylistEdit, &QLineEdit::textChanged,
            this, [this](const QString &url) {
        const bool valid = video_set_workflow::is_youtube_playlist_url(
            url.toStdString());
        videoSetInstantRecoverButton->setEnabled(
            valid && !videoSetOperationProgress.view().is_busy);
        if (url.trimmed().isEmpty()) {
            setUiText(videoSetInstantRecoveryStatus,
                QT_TR_NOOP("Paste a playlist link to download, scan, and recover one complete set."));
        } else {
            setUiText(videoSetInstantRecoveryStatus, valid
                ? QT_TR_NOOP("Ready. Reliquary will download, identify one complete set, recover it, and verify the full-file SHA-256.")
                : QT_TR_NOOP("Paste a valid YouTube playlist link containing list=."));
        }
        updateWorkflowScroll();
    });
    connect(videoSetInstantRecoverButton, &QPushButton::clicked,
            this, [this]() {
        const QString url = videoSetInstantPlaylistEdit->text().trimmed();
        if (videoSetOperationProgress.view().is_busy ||
            !video_set_workflow::is_youtube_playlist_url(url.toStdString()))
            return;
        const QString output = videoSetAssistantRecoveryOutputEdit->text().trimmed();
        if (output.isEmpty() || !QDir().mkpath(output)) {
            videoSetInstantRecoveryStatus->setText(tr(
                "Choose a writable recovered-file folder before continuing."));
            return;
        }
        try {
            const auto root = instant_recovery::default_jobs_root() /
                path_from_utf8(instant_recovery::make_job_id());
            instant_recovery::initialize_job_directories(root);
            instant_recovery::JobState state;
            state.job_id = root.filename().string();
            state.playlist_url = url.toStdString();
            state.output_directory = output.toStdString();
            state.phase = instant_recovery::Phase::Downloading;
            state.updated_at_epoch_seconds = QDateTime::currentSecsSinceEpoch();
            instant_recovery::write_job_state_atomic(root / "job_state.json", state);
            videoSetInstantRecoveryJobRoot = QString::fromStdWString(root.wstring());
            videoSetCurrentSetRoot = videoSetInstantRecoveryJobRoot;
            videoSetPlaylistUrlEdit->setText(url);
            videoSetInstantRecoveryActive = true;
            videoSetRecoveryFromYouTube = true;
            videoSetInstantRecoveryStatus->setText(tr("Downloading playlist videos..."));
            startVideoSetDownload();
        } catch (const std::exception &error) {
            videoSetInstantRecoveryStatus->setText(
                tr("Recovery job could not be prepared: %1")
                    .arg(QString::fromUtf8(error.what())));
        }
    });
    connect(videoSetAssistantRecoverButton, &QPushButton::clicked,
            this, [this]() { startVideoSetRecovery(true); });
    connect(videoSetOpenReturnedButton, &QPushButton::clicked,
            this, [this]() {
        const QFileInfo input(videoSetAssistantRecoveryInputEdit->text());
        const auto folder = input.isDir() ? input.absoluteFilePath()
                                         : input.absolutePath();
        if (!folder.isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
    });
    connect(videoSetOpenRecoveredButton, &QPushButton::clicked,
            this, [this]() {
        const QFileInfo output(
            QString::fromStdString(videoSetWorkflow.view().final_output_path));
        if (!output.absolutePath().isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(
                    output.absolutePath()));
    });
    connect(videoSetOpenSetFolderButton, &QPushButton::clicked,
            this, [this]() {
        if (!videoSetCurrentSetRoot.isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(
                videoSetCurrentSetRoot));
    });
    connect(videoSetCopyShaButton, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(videoSetFinalSha);
    });
    connect(videoSetRecoveryResultCardButton, &QPushButton::clicked,
            this, &DriveManagerUI::showRecoveryResultCard);
    connect(videoSetReturnHomeButton, &QPushButton::clicked, this, [this]() {
        videoSetWorkflow.reset();
        videoSetAssistantStack->setCurrentIndex(0);
        refreshRecentVideoSets();
        updateVideoSetAssistant();
    });
    connect(videoSetTechnicalLogButton, &QToolButton::toggled,
            this, [this](const bool checked) {
        videoSetLog->setVisible(checked);
        videoSetTechnicalLogButton->setText(
            checked ? tr("Hide technical log") : tr("Show technical log"));
        videoSetTechnicalLogButton->setArrowType(
            checked ? Qt::DownArrow : Qt::RightArrow);
    });
    connect(videoSetActivityDetailsButton, &QToolButton::toggled,
            this, [this](const bool checked) {
        videoSetActivityDetails->setVisible(checked);
        videoSetActivityDetailsButton->setText(
            checked ? tr("Hide details") : tr("Details"));
        videoSetActivityDetailsButton->setArrowType(
            checked ? Qt::DownArrow : Qt::RightArrow);
        videoSetActivityPanel->setProperty("detailsExpanded", checked);
        renderVideoSetActivity();
        videoSetActivityPanel->updateGeometry();
    });
    connect(videoSetRecentContinueButton, &QPushButton::clicked,
            this, [this]() {
        if (auto *item = videoSetRecentList->currentItem())
            openRecentVideoSet(item->data(Qt::UserRole).toString());
    });
    connect(videoSetRecentOpenFolderButton, &QPushButton::clicked,
            this, [this]() {
        if (auto *item = videoSetRecentList->currentItem()) {
            const QFileInfo manifest(item->data(Qt::UserRole).toString());
            if (manifest.exists())
                QDesktopServices::openUrl(QUrl::fromLocalFile(
                    manifest.absolutePath()));
        }
    });
    connect(recentRemoveAction, &QAction::triggered,
            this, [this]() {
        auto *item = videoSetRecentList->currentItem();
        if (!item) return;
        QSettings settings;
        const QString path = item->data(Qt::UserRole).toString();
        auto paths = settings.value("videoSet/recentManifests").toStringList();
        paths.removeAll(path);
        settings.setValue("videoSet/recentManifests", paths);
        settings.remove(recent_opened_setting_key(path));
        refreshRecentVideoSets();
    });
    connect(recentShowManifestAction, &QAction::triggered,
            this, [this]() {
        if (const auto *item = videoSetRecentList->currentItem()) {
            const QString path = item->data(Qt::UserRole).toString();
            if (QFileInfo::exists(path))
                QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        }
    });
    connect(recentCopyManifestAction, &QAction::triggered,
            this, [this]() {
        if (const auto *item = videoSetRecentList->currentItem())
            QApplication::clipboard()->setText(
                item->data(Qt::UserRole).toString());
    });
    connect(recentOpenReportAction, &QAction::triggered,
            this, [this]() {
        if (const auto *item = videoSetRecentList->currentItem()) {
            const QFileInfo manifest(item->data(Qt::UserRole).toString());
            const QStringList candidates{
                QDir(manifest.absolutePath()).filePath("recovery_report.md"),
                QDir(manifest.absolutePath()).filePath("reports/report.md")};
            for (const auto &candidate : candidates) {
                if (QFileInfo::exists(candidate)) {
                    QDesktopServices::openUrl(QUrl::fromLocalFile(candidate));
                    return;
                }
            }
        }
    });
    connect(videoSetRecentList, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem *item) {
        openRecentVideoSet(item->data(Qt::UserRole).toString());
    });
    connect(videoSetRecentFullContinueButton, &QPushButton::clicked,
            this, [this]() {
        if (auto *item = videoSetRecentFullList->currentItem())
            openRecentVideoSet(item->data(Qt::UserRole).toString());
    });
    connect(videoSetRecentFullOpenFolderButton, &QPushButton::clicked,
            this, [this]() {
        if (auto *item = videoSetRecentFullList->currentItem()) {
            const QFileInfo manifest(item->data(Qt::UserRole).toString());
            if (manifest.exists())
                QDesktopServices::openUrl(QUrl::fromLocalFile(
                    manifest.absolutePath()));
        }
    });
    connect(recentFullRemoveAction, &QAction::triggered, this, [this]() {
        auto *item = videoSetRecentFullList->currentItem();
        if (!item) return;
        QSettings settings;
        const QString path = item->data(Qt::UserRole).toString();
        auto paths = settings.value(
            "videoSet/recentManifests").toStringList();
        paths.removeAll(path);
        settings.setValue("videoSet/recentManifests", paths);
        settings.remove(recent_opened_setting_key(path));
        refreshRecentVideoSets();
    });
    connect(recentFullShowManifestAction, &QAction::triggered,
            this, [this]() {
        if (const auto *item = videoSetRecentFullList->currentItem()) {
            const QString path = item->data(Qt::UserRole).toString();
            if (QFileInfo::exists(path))
                QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        }
    });
    connect(recentFullCopyManifestAction, &QAction::triggered,
            this, [this]() {
        if (const auto *item = videoSetRecentFullList->currentItem())
            QApplication::clipboard()->setText(
                item->data(Qt::UserRole).toString());
    });
    connect(recentFullOpenReportAction, &QAction::triggered,
            this, [this]() {
        if (const auto *item = videoSetRecentFullList->currentItem()) {
            const QFileInfo manifest(item->data(Qt::UserRole).toString());
            const QStringList candidates{
                QDir(manifest.absolutePath()).filePath("recovery_report.md"),
                QDir(manifest.absolutePath()).filePath("reports/report.md")};
            for (const auto &candidate : candidates) {
                if (QFileInfo::exists(candidate)) {
                    QDesktopServices::openUrl(QUrl::fromLocalFile(candidate));
                    return;
                }
            }
        }
    });
    connect(videoSetRecentFullList, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem *item) {
        openRecentVideoSet(item->data(Qt::UserRole).toString());
    });

    videoSetDownloadProcess = new QProcess(this);
    videoSetDownloadProcess->setProcessChannelMode(QProcess::MergedChannels);
    connect(videoSetDownloadProcess, &QProcess::readyReadStandardOutput,
            this, [this]() {
        const QString text = QString::fromLocal8Bit(
            videoSetDownloadProcess->readAllStandardOutput());
        videoSetLog->append("[yt-dlp] " + text.trimmed());
        const auto progress = video_set_workflow::parse_ytdlp_progress(
            text.toStdString());
        video_set_workflow::OperationEvent event;
        event.operation_id = videoSetOperationProgress.view().operation_id;
        event.operation_type = video_set_workflow::OperationType::Download;
        event.phase = video_set_workflow::OperationPhase::Preparing;
        event.primary_message = "Downloading processed videos";
        if (progress.percent.has_value()) {
            videoSetDownloadProgress->setRange(0, 100);
            videoSetDownloadProgress->setValue(
                static_cast<int>(*progress.percent));
            event.progress_is_determinate = true;
            event.progress_current = static_cast<uint64_t>((std::clamp)(
                *progress.percent, 0.0, 100.0) * 10.0);
            event.progress_total = 1000;
        }
        if (progress.current_item.has_value() &&
            progress.total_items.has_value())
            videoSetDownloadStatusLabel->setText(
                tr("Downloading playlist item %1 of %2...")
                    .arg(*progress.current_item)
                    .arg(*progress.total_items));
        if (progress.current_item) event.current_index = *progress.current_item;
        if (progress.total_items) event.total_items = *progress.total_items;
        if (!progress.destination_filename.empty())
            event.current_item_name = progress.destination_filename;
        if (progress.eta_seconds)
            event.estimated_remaining_seconds = *progress.eta_seconds;
        QStringList details;
        if (progress.downloaded_bytes && progress.total_bytes)
            details << QString("%1 of %2")
                .arg(QLocale().formattedDataSize(
                    static_cast<qint64>(*progress.downloaded_bytes)))
                .arg(QLocale().formattedDataSize(
                    static_cast<qint64>(*progress.total_bytes)));
        if (progress.speed_bytes_per_second)
            details << QString("%1/s").arg(QLocale().formattedDataSize(
                static_cast<qint64>(*progress.speed_bytes_per_second)));
        event.secondary_message = details.join("   ").toStdString();
        (void) videoSetOperationProgress.apply(
            event, QDateTime::currentMSecsSinceEpoch());
        renderVideoSetActivity();
    });
    connect(videoSetDownloadProcess,
            QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](const int code, const QProcess::ExitStatus status) {
        videoSetDownloadButton->setEnabled(true);
        videoSetAssistantCancelButton->setEnabled(false);
        if (status == QProcess::NormalExit && code == 0) {
            videoSetRecoveryFromYouTube = true;
            (void) videoSetOperationProgress.complete(
                videoSetOperationProgress.view().operation_id,
                QDateTime::currentMSecsSinceEpoch(),
                "Download complete");
            videoSetDownloadProgress->setRange(0, 100);
            videoSetDownloadProgress->setValue(100);
            videoSetDownloadStatusLabel->setText(
                tr("Download complete. Choose Check Videos to inspect the returned copies."));
            const auto returned = QDir(videoSetCurrentSetRoot).filePath(
                "returned");
            setPathText(videoSetAssistantRecoveryInputEdit, returned);
            videoSetAssistantStack->setCurrentIndex(7);
            videoSetWorkflow.cancel_download();
            updateVideoSetAssistant();
            if (videoSetInstantRecoveryActive) {
                videoSetInstantRecoveryStatus->setText(
                    tr("Download complete. Checking embedded Video Set information..."));
                try {
                    auto state = instant_recovery::read_job_state(
                        std::filesystem::path(
                            videoSetInstantRecoveryJobRoot.toStdWString()) /
                        "job_state.json");
                    state.phase = instant_recovery::Phase::Scanning;
                    state.updated_at_epoch_seconds = QDateTime::currentSecsSinceEpoch();
                    instant_recovery::write_job_state_atomic(
                        std::filesystem::path(
                            videoSetInstantRecoveryJobRoot.toStdWString()) /
                        "job_state.json", state);
                } catch (...) {}
                QTimer::singleShot(0, this,
                    &DriveManagerUI::startVideoSetScan);
            } else {
                videoSetAssistantScanButton->setFocus();
            }
        } else {
            if (videoSetInstantRecoveryActive)
                videoSetInstantRecoveryStatus->setText(tr(
                    "Playlist download failed. Retry or continue with the manual recovery controls."));
            if (videoSetCancelRequested)
                (void) videoSetOperationProgress.cancel(
                    videoSetOperationProgress.view().operation_id,
                    QDateTime::currentMSecsSinceEpoch());
            else
                (void) videoSetOperationProgress.fail(
                    videoSetOperationProgress.view().operation_id,
                    QDateTime::currentMSecsSinceEpoch(), code,
                    "The playlist download stopped.",
                    "Retry, choose yt-dlp again, or download the videos manually.");
            videoSetWorkflow.cancel_download();
            videoSetDownloadStatusLabel->setText(
                QString("Download stopped with exit code %1. Retry, choose yt-dlp, or download manually.")
                    .arg(code));
            updateVideoSetAssistant();
        }
    });
    connect(videoSetDownloadProcess, &QProcess::errorOccurred,
            this, [this](const QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return;
        videoSetWorkflow.cancel_download();
        (void) videoSetOperationProgress.fail(
            videoSetOperationProgress.view().operation_id,
            QDateTime::currentMSecsSinceEpoch(), -1,
            "yt-dlp could not be started.",
            "Select the executable again or download the videos manually.");
        videoSetDownloadButton->setEnabled(true);
        videoSetAssistantCancelButton->setEnabled(false);
        videoSetDownloadProgress->setRange(0, 100);
        videoSetDownloadProgress->setValue(0);
        videoSetDownloadStatusLabel->setText(
            "yt-dlp could not be started: " +
            videoSetDownloadProcess->errorString() +
            ". Select the executable again or download the videos manually.");
        updateVideoSetAssistant();
    });

    const QSet<QString> dynamicTextObjects{
        "videoSetAssistantStepIndicator",
        "videoSetAssistantPrimaryMessage",
        "videoSetActivityIcon",
        "videoSetActivityTitle",
        "videoSetElapsedTime",
        "videoSetEstimatedRemaining",
        "videoSetActivityDescription",
        "videoSetProgressCounter",
        "videoSetCurrentItem",
        "videoSetAssistantSourceInfo",
        "videoSetAssistantChooseFile",
        "videoSetAssistantPlanSummary",
        "videoSetAssistantPhase",
        "videoSetAssistantCurrentPart",
        "videoSetAssistantScanSummary",
        "videoSetScanIssues",
        "videoSetRecoveryAvailability",
        "videoSetAssistantRecoveryPhase",
        "videoSetAssistantExactSuccess",
        "videoSetAdvancedProfileDetails",
        "videoSetDownloadStatus",
        "videoSetAdvancedSettingsToggle",
        "videoSetPartDetailsToggle",
        "videoSetTechnicalLogToggle",
        "videoSetResilientChoice",
        "videoSetHighCapacityChoice"};
    for (auto *widget : videoSetPage->findChildren<QWidget *>())
        if (!dynamicTextObjects.contains(widget->objectName()))
            rememberUiText(widget);

    videoSetAssistantStack->setCurrentIndex(kHomePage);
    videoSetWizardActionStack->setCurrentIndex(kHomePage);
    updateWizardActionBarVisibility();
    updateSource();
    updateProfileCardVisuals();
    updateVideoSetAssistant();
    setTabOrder(videoSetWelcomeRecoverButton, videoSetWelcomeCreateButton);
    setTabOrder(videoSetWelcomeCreateButton, videoSetRecentList);
    setTabOrder(videoSetAssistantInputEdit, videoSetAssistantInputBrowseButton);
    setTabOrder(videoSetAssistantInputBrowseButton, videoSetAssistantOutputEdit);
    setTabOrder(videoSetAssistantOutputEdit, videoSetAssistantOutputBrowseButton);
    setTabOrder(videoSetAssistantOutputBrowseButton, sourceBack);
    setTabOrder(sourceBack, videoSetSourceContinueButton);
    setTabOrder(videoSetResilientRadio, modeBack);
    setTabOrder(modeBack, videoSetModeContinueButton);
    setTabOrder(videoSetPartDetailsButton, planBack);
    setTabOrder(planBack, videoSetCreateVideosButton);
    setTabOrder(videoSetInstantPlaylistEdit, videoSetInstantRecoverButton);
    setTabOrder(videoSetInstantRecoverButton, videoSetAssistantRecoveryInputEdit);
    setTabOrder(videoSetAssistantRecoveryInputEdit, scanBrowse);
    setTabOrder(scanBrowse, scanFileBrowse);
    setTabOrder(scanFileBrowse, videoSetAssistantRecoveryOutputEdit);
    setTabOrder(videoSetAssistantRecoveryOutputEdit, scanOutputBrowse);
    setTabOrder(scanOutputBrowse, videoSetAssistantScanButton);
}

QStringList DriveManagerUI::videoSetEncodeArguments(
    const QString &command) const {
    return {command,
            videoSetAssistantInputEdit->text(),
            videoSetAssistantOutputEdit->text(),
            "--reliability-profile",
            videoSetHighCapacityRadio->isChecked()
                ? "high-capacity" : "resilient",
            "--target-duration-seconds",
            QString::number(videoSetAssistantTargetSpin->value()),
            "--max-video-size-mib",
            QString::number(videoSetAssistantMaximumSizeSpin->value()),
            "--reserve-percent",
            QString::number(videoSetAssistantReserveSpin->value())};
}

void DriveManagerUI::startVideoSetProcess(
    const QStringList &arguments,
    const bool assistantOperation) {
    if (!videoSetProcess ||
        videoSetProcess->state() != QProcess::NotRunning ||
        !videoSetDownloadProcess ||
        videoSetDownloadProcess->state() != QProcess::NotRunning)
        return;
    if (arguments.isEmpty()) return;
    videoSetAssistantOperation = assistantOperation;
    videoSetActiveCommand = arguments.front();
    videoSetProcessBuffer.clear();
    videoSetProgressLineBuffer.clear();
    videoSetCancelRequested = false;
    videoSetLog->clear();
    videoSetAssistantCancelButton->setEnabled(true);
    videoSetProgressContinueButton->setEnabled(false);
    videoSetProgressResumeButton->setEnabled(false);
    videoSetAssistantScanButton->setEnabled(false);
    videoSetAssistantRecoverButton->setEnabled(false);
    QStringList launchArguments = arguments;
    if (assistantOperation) {
        videoSetLastAssistantArguments = arguments;
        using video_set_workflow::OperationPhase;
        using video_set_workflow::OperationType;
        OperationType type = OperationType::None;
        OperationPhase phase = OperationPhase::Preparing;
        QString title = "Preparing Video Set operation";
        QString description;
        if (videoSetActiveCommand == "set-plan") {
            type = OperationType::Plan;
            phase = OperationPhase::HashingSource;
            title = "Calculating the Video Set plan";
            description = "Reliquary is reading the source and calculating real part capacity.";
        } else if (videoSetActiveCommand == "set-encode") {
            type = OperationType::Encode;
            title = "Creating and verifying videos";
            description = "Each completed video is decoded and verified locally.";
        } else if (videoSetActiveCommand == "set-inspect") {
            type = OperationType::Scan;
            phase = OperationPhase::DiscoveringFiles;
            title = "Scanning downloaded videos";
            description = "Reliquary is checking the videos and reading their embedded Video Set information. The original file is not being rebuilt yet.";
        } else if (videoSetActiveCommand == "set-recover") {
            type = OperationType::Recover;
            title = "Recovering the original file";
            description = "Verified parts are being decoded and written back into the original file.";
        }
        const auto operationId = videoSetOperationProgress.begin(
            type, phase, QDateTime::currentMSecsSinceEpoch(),
            title.toStdString(), description.toStdString());
        launchArguments << "--progress-format" << "jsonl"
                        << "--operation-id"
                        << QString::number(operationId);
        renderVideoSetActivity();
    }
    // The password goes over standard input: another process can read a
    // child's command line, but not its stdin pipe.
    const QString password = videoSetPasswordForCommand(videoSetActiveCommand);
    if (!password.isEmpty()) launchArguments << "--password-stdin";
#ifdef Q_OS_WIN
    const QString executable =
        QCoreApplication::applicationDirPath() + "/media_storage.exe";
#else
    const QString executable =
        QCoreApplication::applicationDirPath() + "/media_storage";
#endif
    videoSetProcess->start(executable, launchArguments);
    if (!password.isEmpty()) {
        QByteArray secret = password.toUtf8();
        secret.append('\n');
        videoSetProcess->write(secret);
        secret.fill('\0');
    }
    videoSetProcess->closeWriteChannel();
}

QString DriveManagerUI::videoSetPasswordProblem() const {
    if (!videoSetEncryptCheckBox || !videoSetEncryptCheckBox->isChecked())
        return {};
    const QString password = videoSetPasswordEdit->text();
    if (password.isEmpty())
        return QStringLiteral("Enter a password for the encrypted Video Set.");
    if (password != videoSetPasswordConfirmEdit->text())
        return QStringLiteral("The two passwords do not match.");
    if (password.size() < 8)
        return QStringLiteral("Use a password of at least 8 characters.");
    return {};
}

QString DriveManagerUI::videoSetPasswordForCommand(const QString &command) const {
    if (command == QLatin1String("set-encode")) {
        return videoSetEncryptCheckBox && videoSetEncryptCheckBox->isChecked()
            ? videoSetPasswordEdit->text() : QString();
    }
    if (command == QLatin1String("set-inspect") ||
        command == QLatin1String("set-recover")) {
        return videoSetRecoveryPasswordEdit
            ? videoSetRecoveryPasswordEdit->text() : QString();
    }
    return {};
}

void DriveManagerUI::handleVideoSetProgressOutput(const QByteArray &bytes) {
    videoSetProgressLineBuffer += bytes;
    while (true) {
        const qsizetype newline = videoSetProgressLineBuffer.indexOf('\n');
        if (newline < 0) break;
        QByteArray line = videoSetProgressLineBuffer.left(newline);
        videoSetProgressLineBuffer.remove(0, newline + 1);
        if (line.endsWith('\r')) line.chop(1);
        const auto event = video_set_workflow::parse_progress_jsonl(
            line.toStdString());
        if (!event.has_value()) {
            if (!line.trimmed().isEmpty())
                videoSetLog->append(QString::fromUtf8(line).toHtmlEscaped());
            continue;
        }
        if (!videoSetOperationProgress.apply(
                *event, QDateTime::currentMSecsSinceEpoch()))
            continue;
        if (event->operation_type ==
            video_set_workflow::OperationType::Scan) {
            videoSetActivityPanel->setProperty("observedScan", true);
            if (event->phase == video_set_workflow::OperationPhase::Completed) {
                const auto result = QJsonDocument::fromJson(line).object();
                for (const auto &number : result.value("missing_part_numbers").toArray())
                    videoSetMissingPartNumbers << QLocale().toString(number.toInt());
                for (const auto &name : result.value("unreadable_videos").toArray())
                    videoSetUnreadableVideoNames << name.toString();
            }
        }
        if (event->operation_type ==
            video_set_workflow::OperationType::Recover)
            videoSetActivityPanel->setProperty("observedRecovery", true);
        if (event->phase ==
            video_set_workflow::OperationPhase::CheckingFullFile)
            videoSetActivityPanel->setProperty("observedFinalHash", true);
        renderVideoSetActivity();
    }
}

void DriveManagerUI::renderVideoSetActivity() {
    if (!videoSetActivityPanel) return;
    updateVideoSetStepper();
    const auto &operation = videoSetOperationProgress.view();
    videoSetInstantRecoverButton->setEnabled(!operation.is_busy &&
        video_set_workflow::is_youtube_playlist_url(
            videoSetInstantPlaylistEdit->text().toStdString()));
    const bool hasOperation = operation.state !=
        video_set_workflow::OperationState::Idle;
    const bool terminal = operation.state ==
            video_set_workflow::OperationState::Completed ||
        operation.state == video_set_workflow::OperationState::Failed ||
        operation.state == video_set_workflow::OperationState::Cancelled;
    const bool planMatches = operation.state ==
            video_set_workflow::OperationState::Completed
        ? currentVideoSetPlanMatches()
        : !videoSetPlanningInputKey.isEmpty() &&
          videoSetPlanningInputKey == currentVideoSetPlanInputKey();
    const bool visible = video_set_workflow::should_present_operation(
        currentOperationPresentationPage(), operation, planMatches);
    videoSetActivityPanel->setVisible(visible);
    updateWizardActionBarVisibility();
    renderVideoSetEncodeProgress();
    if (!hasOperation) return;
    videoSetActivityPanel->setProperty("terminalOperation", terminal);
    videoSetActivityPanel->setMinimumHeight(0);
    videoSetActivityPanel->setMaximumHeight(QWIDGETSIZE_MAX);
    const bool detailsExpanded = videoSetActivityDetailsButton &&
        videoSetActivityDetailsButton->isChecked();
    videoSetActivityPanel->setProperty("detailsExpanded", detailsExpanded);
    if (videoSetActivityDetails)
        videoSetActivityDetails->setVisible(detailsExpanded);
    if (operation.operation_type == video_set_workflow::OperationType::Download)
        videoSetActivityPanel->setProperty("observedDownload", true);

    const auto &workflow = videoSetWorkflow.view();
    QString title;
    QString description = translatedWorkflowText(
        operation.secondary_message);
    switch (operation.operation_type) {
        case video_set_workflow::OperationType::Plan:
            if (operation.state ==
                video_set_workflow::OperationState::Completed) {
                title = tr("Video Set plan is ready");
                description = tr(
                    "Reliquary read the source and calculated the real part capacity.");
            } else {
                title = tr("Calculating the Video Set plan");
                description = tr(
                    "Reliquary is reading the source and calculating real part capacity.");
            }
            break;
        case video_set_workflow::OperationType::Encode:
            if (operation.phase == video_set_workflow::OperationPhase::EncodingPart &&
                operation.total_items != 0)
                title = tr("Video %1 / %2 is being created")
                    .arg(operation.current_index).arg(operation.total_items);
            else if (operation.phase == video_set_workflow::OperationPhase::VerifyingPart &&
                     operation.total_items != 0)
                title = tr("Video %1 / %2 is being verified locally")
                    .arg(operation.current_index).arg(operation.total_items);
            else if (operation.phase == video_set_workflow::OperationPhase::Completed)
                title = tr("Video Set is ready");
            else
                title = tr("Creating and verifying videos");
            description = tr("Completed videos are decoded and verified locally before they are marked complete.");
            break;
        case video_set_workflow::OperationType::Download:
            title = operation.total_items != 0 && operation.current_index != 0
                ? tr("Downloading video %1 / %2")
                    .arg(operation.current_index).arg(operation.total_items)
                : tr("Discovering and downloading videos");
            break;
        case video_set_workflow::OperationType::Scan:
            title = terminal ? tr("Video check finished")
                             : tr("Scanning downloaded videos");
            if (terminal) description.clear();
            else description = tr("Reliquary is checking the videos and reading their embedded Video Set information. The original file is not being rebuilt yet.");
            break;
        case video_set_workflow::OperationType::Recover:
        case video_set_workflow::OperationType::FinalHash:
        case video_set_workflow::OperationType::Finalize:
            if (operation.state == video_set_workflow::OperationState::Completed) {
                title = tr("Your file was recovered exactly.");
                description.clear();
            } else if (operation.phase == video_set_workflow::OperationPhase::CheckingFullFile) {
                title = tr("Final verification is in progress");
                description = tr("Reliquary is checking that the recovered file is exactly identical to the original file.");
            } else {
                title = tr("Your file is being rebuilt");
                description = tr("Verified parts are being decoded and written back into the original file.");
            }
            break;
        default:
            title = translatedWorkflowText(operation.primary_message);
            break;
    }
    if (operation.state == video_set_workflow::OperationState::Cancelling)
        title = tr("Cancelling...");
    else if (operation.state == video_set_workflow::OperationState::Failed)
        title = tr("Operation failed");
    else if (operation.state == video_set_workflow::OperationState::Cancelled)
        title = tr("Operation cancelled");
    videoSetActivityTitle->setText(title);
    videoSetActivityDescription->setText(description);
    videoSetActivityDescription->setVisible(
        !description.isEmpty() && !operation.is_busy &&
        (!terminal || operation.state !=
            video_set_workflow::OperationState::Completed));
    const bool scanNeedsAttention = operation.operation_type ==
        video_set_workflow::OperationType::Scan &&
        (operation.status == "scan_needs_attention" ||
         operation.status == "no_video_set");
    videoSetActivityIcon->setText(scanNeedsAttention ? QStringLiteral("!")
        :
        operation.state == video_set_workflow::OperationState::Completed
            ? QString::fromUtf8("✓") : operation.state == video_set_workflow::OperationState::Failed
            ? QStringLiteral("!") : operation.state == video_set_workflow::OperationState::Cancelled
            ? QString::fromUtf8("■") : QString::fromUtf8("●"));

    uint64_t totalParts = operation.total_items != 0
        ? operation.total_items : workflow.part_count;
    if (operation.operation_type == video_set_workflow::OperationType::Scan)
        totalParts = (std::max)({totalParts,
            static_cast<uint64_t>(operation.scan.expected_parts),
            static_cast<uint64_t>(workflow.scan.expected_parts),
            static_cast<uint64_t>(workflow.part_count)});
    uint64_t completedParts = operation.completed_items;
    if (operation.operation_type == video_set_workflow::OperationType::Encode)
        completedParts = (std::max)(completedParts,
                                    static_cast<uint64_t>(workflow.local_verified_count));
    if (operation.operation_type == video_set_workflow::OperationType::Scan)
        completedParts = (std::max)(operation.scan.exact_parts,
                                    workflow.scan.exact_parts);

    QString sourceSummary;
    if (!workflow.source_filename.empty()) {
        const QString sourceName = QFileInfo(QString::fromStdString(
            workflow.source_filename)).fileName();
        QStringList summaryParts{sourceName};
        if (workflow.source_size != 0)
            summaryParts << QLocale().formattedDataSize(
                static_cast<qint64>(workflow.source_size));
        if (!workflow.selected_profile.empty()) {
            const QString profile = QString::fromStdString(
                workflow.selected_profile);
            summaryParts << (profile.contains("high", Qt::CaseInsensitive)
                ? tr("High Capacity") : tr("Resilient"));
        }
        if (totalParts != 0)
            summaryParts << tr("%1 videos").arg(totalParts);
        sourceSummary = summaryParts.join(QStringLiteral("   •   "));
    } else if (operation.operation_type == video_set_workflow::OperationType::Download) {
        sourceSummary = totalParts == 0 ? tr("Playlist count is not known yet")
                                       : tr("%1 playlist videos").arg(totalParts);
    } else if (operation.operation_type == video_set_workflow::OperationType::Scan ||
               operation.operation_type == video_set_workflow::OperationType::Recover) {
        const auto *selectedSet = videoSetDetectedSetsList
            ? videoSetDetectedSetsList->currentItem() : nullptr;
        if (!selectedSet && videoSetDetectedSetsList &&
            videoSetDetectedSetsList->count() > 0)
            selectedSet = videoSetDetectedSetsList->item(0);
        if (selectedSet) {
            sourceSummary = selectedSet->data(Qt::UserRole).toString();
            if (!sourceSummary.isEmpty() && totalParts != 0)
                sourceSummary += QStringLiteral("   •   ") +
                    tr("%1 videos").arg(totalParts);
        }
    }
    videoSetActivitySourceSummary->setText(sourceSummary);
    videoSetActivitySourceSummary->setVisible(!sourceSummary.isEmpty());

    if (operation.state == video_set_workflow::OperationState::Completed)
        videoSetActivityProgress->setState(VidStoreXBlockProgress::State::Success);
    else if (operation.state == video_set_workflow::OperationState::Failed)
        videoSetActivityProgress->setState(VidStoreXBlockProgress::State::Error);
    else if (operation.state == video_set_workflow::OperationState::Cancelled ||
             operation.state == video_set_workflow::OperationState::Cancelling)
        videoSetActivityProgress->setState(VidStoreXBlockProgress::State::Paused);
    else if (operation.progress_is_determinate && operation.progress_total != 0)
        videoSetActivityProgress->setState(VidStoreXBlockProgress::State::Determinate);
    else
        videoSetActivityProgress->setState(VidStoreXBlockProgress::State::Indeterminate);
    videoSetActivityProgress->setProgress(operation.progress_current,
                                           operation.progress_total);

    QString counter;
    if (operation.operation_type == video_set_workflow::OperationType::Plan &&
        operation.state == video_set_workflow::OperationState::Completed) {
        counter = tr("Plan completed");
    } else if (operation.operation_type ==
                   video_set_workflow::OperationType::Plan &&
               operation.state == video_set_workflow::OperationState::Running) {
        counter = tr("Reading and hashing the source file");
    } else if (operation.operation_type == video_set_workflow::OperationType::Scan) {
        if (operation.phase ==
            video_set_workflow::OperationPhase::DiscoveringFiles ||
            operation.total_items == 0) {
            counter = tr("Discovering videos...");
        } else {
            counter = operation.scan.expected_parts != 0
                ? tr("%1 / %2 parts verified")
                    .arg(operation.scan.exact_parts)
                    .arg(operation.scan.expected_parts)
                : tr("%1 videos checked; %2 verified")
                    .arg(operation.current_index)
                    .arg(operation.scan.exact_parts);
            const uint64_t issueCount = operation.scan.missing_parts.size() +
                operation.scan.corrupt_parts.size() +
                operation.scan.conflict_count;
            if (issueCount != 0)
                counter += tr("   %1 need attention").arg(issueCount);
        }
    } else if (operation.total_items != 0) {
        counter = tr("Part/item %1 of %2   Completed: %3")
            .arg(operation.current_index)
            .arg(operation.total_items)
            .arg(operation.completed_items);
    } else {
        counter = translatedWorkflowText(operation.primary_message);
    }
    if (operation.operation_type == video_set_workflow::OperationType::Recover &&
        operation.progress_is_determinate && operation.progress_total != 0)
        counter = tr("%1 of %2 written")
            .arg(QLocale().formattedDataSize(
                static_cast<qint64>(operation.progress_current)))
            .arg(QLocale().formattedDataSize(
                static_cast<qint64>(operation.progress_total)));
    else if (operation.operation_type == video_set_workflow::OperationType::Encode &&
             totalParts != 0)
        counter = tr("%1 / %2 videos complete")
            .arg(completedParts).arg(totalParts);
    else if (operation.operation_type == video_set_workflow::OperationType::Download &&
             operation.progress_percent.has_value())
        counter = tr("Current download: %1%").arg(
            QString::number(*operation.progress_percent, 'f', 0));
    videoSetActivityProgressLabel->setText(counter);
    videoSetActivityProgressLabel->setAccessibleName(counter);
    const bool compactCompleted = terminal &&
        operation.state == video_set_workflow::OperationState::Completed;
    videoSetActivityProgressLabel->setVisible(!compactCompleted);
    videoSetActivityProgress->setVisible(!compactCompleted);
    videoSetActivityProgress->setAccessibleName(title);
    videoSetActivityProgress->setAccessibleDescription(counter);
    videoSetActivityCounter->clear();
    const QString fullItem = QString::fromStdString(
        operation.current_item_name);
    const QString itemBaseName = QFileInfo(fullItem).fileName();
    videoSetActivityCurrentItem->setText(
        QFontMetrics(videoSetActivityCurrentItem->font()).elidedText(
            itemBaseName, Qt::ElideMiddle, 360));
    videoSetActivityCurrentItem->setToolTip(fullItem);
    videoSetActivityCurrentItem->setAccessibleName(itemBaseName);
    videoSetActivityCurrentItem->setVisible(false);
    videoSetActivityElapsed->setText(terminal
        ? tr("Duration: %1").arg(formatClockDuration(operation.elapsed_seconds))
        : tr("Elapsed: %1").arg(formatClockDuration(operation.elapsed_seconds)));
    videoSetActivityRemaining->setText(
        !terminal && operation.estimated_remaining_seconds.has_value()
            ? tr("Remaining: %1").arg(formatClockDuration(
                *operation.estimated_remaining_seconds))
            : QString());
    // The Create progress page shows remaining time in its own figures.
    videoSetActivityRemaining->setVisible(operation.operation_type !=
        video_set_workflow::OperationType::Encode);
    videoSetActivityWatchdog->setVisible(
        operation.taking_longer_than_usual);
    videoSetAssistantCancelButton->setEnabled(operation.can_cancel);
    videoSetAssistantCancelButton->setVisible(!terminal);
    videoSetActivityRetryButton->setVisible(operation.can_retry);
    videoSetActivityRetryButton->setEnabled(operation.can_retry);
    videoSetAssistantScanButton->setEnabled(!operation.is_busy);
    videoSetAssistantRecoverButton->setEnabled(
        !operation.is_busy && videoSetWorkflow.view().can_recover);
    videoSetDownloadButton->setEnabled(!operation.is_busy &&
        video_set_workflow::is_youtube_playlist_url(
            videoSetPlaylistUrlEdit->text().toStdString()));
}

void DriveManagerUI::renderVideoSetEncodeProgress() {
    if (!videoSetEncodeStages || videoSetEncodeStageMarkers.size() != 3 ||
        videoSetEncodeMetricValues.size() != 4)
        return;
    using video_set_workflow::StageStatus;
    const auto summary = video_set_workflow::summarize_encode_progress(
        videoSetOperationProgress.view(), videoSetWorkflow.view());
    const QLocale locale;
    const QString unknown = QString::fromUtf8("—");
    const quint64 total = summary.total_parts;
    const QString verifiedCount = tr("%1 / %2 verified")
        .arg(locale.toString(static_cast<qulonglong>(summary.verified_parts)),
             locale.toString(static_cast<qulonglong>(total)));
    const bool allVerified = total != 0 && summary.verified_parts == total;

    videoSetEncodeMetricTitles[0]->setText(tr("Verified videos"));
    videoSetEncodeMetricValues[0]->setText(total == 0 ? unknown
        : QStringLiteral("%1 / %2").arg(
              locale.toString(static_cast<qulonglong>(summary.verified_parts)),
              locale.toString(static_cast<qulonglong>(total))));
    videoSetEncodeMetricTitles[1]->setText(tr("Average speed"));
    videoSetEncodeMetricValues[1]->setText(summary.bytes_per_second
        ? tr("%1/s").arg(locale.formattedDataSize(
              qRound64(*summary.bytes_per_second)))
        : unknown);
    videoSetEncodeMetricTitles[2]->setText(tr("Per video"));
    // Small files finish a part in under a second; "0:00" would read as none.
    videoSetEncodeMetricValues[2]->setText(!summary.seconds_per_part ? unknown
        : *summary.seconds_per_part < 1.0 ? QStringLiteral("<0:01")
        : formatClockDuration(*summary.seconds_per_part));
    if (summary.running) {
        videoSetEncodeMetricTitles[3]->setText(tr("Time remaining"));
        videoSetEncodeMetricValues[3]->setText(summary.remaining_seconds
            ? formatClockDuration(*summary.remaining_seconds) : unknown);
    } else {
        videoSetEncodeMetricTitles[3]->setText(tr("Total time"));
        videoSetEncodeMetricValues[3]->setText(summary.elapsed_seconds > 0.0
            ? formatClockDuration(summary.elapsed_seconds) : unknown);
    }
    if (auto *verifiedCard = qobject_cast<QFrame *>(
            videoSetEncodeMetricValues[0]->parentWidget())) {
        const QString state = allVerified ? QStringLiteral("success")
                                          : QString();
        if (verifiedCard->property("vsxState").toString() != state) {
            verifiedCard->setProperty("vsxState", state);
            verifiedCard->style()->unpolish(verifiedCard);
            verifiedCard->style()->polish(verifiedCard);
        }
    }

    const quint64 sourceSize = videoSetWorkflow.view().source_size;
    const std::array<StageStatus, 3> statuses{
        summary.prepare, summary.build, summary.finalize};
    const QStringList titles{tr("Prepare the source"),
                             tr("Create and verify each video"),
                             tr("Finalize the Video Set")};
    const auto detailFor = [&](const int stage, const StageStatus status) {
        if (status == StageStatus::Stopped)
            return stage == 1 ? verifiedCount : tr("Stopped here");
        if (stage == 0) {
            if (status == StageStatus::Active)
                return tr("Reading the source file");
            return status == StageStatus::Done && sourceSize != 0
                ? locale.formattedDataSize(static_cast<qint64>(sourceSize))
                : QString();
        }
        if (stage == 1) {
            if (status == StageStatus::Active && summary.current_part != 0 &&
                total != 0)
                return (summary.verifying_current
                    ? tr("Video %1 / %2 · verifying locally")
                    : tr("Video %1 / %2 · creating"))
                    .arg(locale.toString(
                             static_cast<qulonglong>(summary.current_part)),
                         locale.toString(static_cast<qulonglong>(total)));
            if (status == StageStatus::Pending)
                return total != 0 ? tr("%1 videos").arg(total) : QString();
            return verifiedCount;
        }
        if (status == StageStatus::Active)
            return tr("Saving the verified Video Set");
        return status == StageStatus::Done ? tr("Ready for upload")
                                           : QString();
    };
    const qreal ratio = qMax<qreal>(2.0, devicePixelRatioF());
    for (int stage = 0; stage < 3; ++stage) {
        const StageStatus status = statuses[static_cast<std::size_t>(stage)];
        auto *marker = videoSetEncodeStageMarkers[stage];
        const int markerKey = static_cast<int>(status);
        if (marker->property("stageMarker").toInt() != markerKey) {
            vidstorex_ui::StageMarker kind = vidstorex_ui::StageMarker::Pending;
            if (status == StageStatus::Active)
                kind = vidstorex_ui::StageMarker::Active;
            else if (status == StageStatus::Done)
                kind = vidstorex_ui::StageMarker::Done;
            else if (status == StageStatus::Stopped)
                kind = vidstorex_ui::StageMarker::Stopped;
            marker->setPixmap(vidstorex_ui::stageMarker(
                kind, palette(), marker->width(), ratio));
            marker->setProperty("stageMarker", markerKey);
        }
        auto *title = videoSetEncodeStageTitles[stage];
        title->setText(titles[stage]);
        const char *stageName = status == StageStatus::Active ? "active"
            : status == StageStatus::Pending ? "pending"
            : status == StageStatus::Stopped ? "stopped" : "done";
        if (title->property("vsxStage").toString() !=
            QLatin1String(stageName)) {
            title->setProperty("vsxStage", stageName);
            title->style()->unpolish(title);
            title->style()->polish(title);
        }
        const QString detail = detailFor(stage, status);
        videoSetEncodeStageDetails[stage]->setText(detail);
        title->setAccessibleName(detail.isEmpty()
            ? titles[stage] : titles[stage] + QStringLiteral(": ") + detail);
    }

    // Notices are re-rendered from their kind so a language switch after
    // the operation still shows them in the current language.
    const QString notice =
        videoSetProgressPhaseLabel->property("notice").toString();
    videoSetProgressPhaseLabel->setText(notice == QLatin1String("stopped")
        ? tr("Stopped safely. You can continue this Video Set later.")
        : notice == QLatin1String("incomplete")
        ? tr("The videos were not completely created and verified. Use Resume to keep verified parts and continue later.")
        : QString());
    const uint publishedCount =
        videoSetProgressPartLabel->property("verifiedCount").toUInt();
    videoSetProgressPartLabel->setText(publishedCount != 0
        ? tr("All %1 videos were created and verified locally.")
              .arg(publishedCount)
        : QString());
    videoSetProgressPhaseLabel->setVisible(
        !videoSetProgressPhaseLabel->text().isEmpty());
    videoSetProgressPartLabel->setVisible(
        !videoSetProgressPartLabel->text().isEmpty());
}

void DriveManagerUI::calculateVideoSetPlan() {
    const QFileInfo source(videoSetAssistantInputEdit->text());
    if (!source.exists() || !source.isFile() || !source.isReadable() ||
        videoSetAssistantOutputEdit->text().trimmed().isEmpty()) {
        videoSetWorkflow.fail(
            "The source file or output folder is not ready.",
            "Choose a readable file and a writable output folder.");
        updateVideoSetAssistant();
        return;
    }
    if (const QString problem = videoSetPasswordProblem(); !problem.isEmpty()) {
        videoSetWorkflow.fail(problem.toStdString(),
                              "Check the password settings.");
        updateVideoSetAssistant();
        return;
    }
    videoSetPlanningInputKey = currentVideoSetPlanInputKey();
    videoSetPlannedInputKey.clear();
    videoSetWorkflow.begin_planning();
    videoSetAssistantStack->setCurrentIndex(kCreatePlanPage);
    videoSetAssistantPlanTable->setRowCount(0);
    videoSetPlanSummaryLabel->setText(tr("Calculating plan..."));
    videoSetPlanMetricsLabel->setText(
        tr("Reading source metadata and calculating packet capacity."));
    videoSetAssistantProgress->setRange(0, 0);
    updateVideoSetAssistant();
    startVideoSetProcess(videoSetEncodeArguments("set-plan"));
}

void DriveManagerUI::startVideoSetEncode(const bool resume) {
    if (const QString problem = videoSetPasswordProblem(); !problem.isEmpty()) {
        videoSetWorkflow.fail(problem.toStdString(),
                              "Check the password settings.");
        updateVideoSetAssistant();
        return;
    }
    if (!resume && !currentVideoSetPlanMatches()) {
        videoSetPlannedInputKey.clear();
        videoSetWorkflow.invalidate_plan();
        videoSetWorkflow.fail(
            "The current plan is no longer valid.",
            "Return to the mode step and calculate the plan again.");
        updateVideoSetAssistant();
        return;
    }
    try {
        videoSetWorkflow.begin_encoding();
    } catch (const std::exception &error) {
        videoSetWorkflow.fail(
            "The current plan is no longer valid.", error.what());
        updateVideoSetAssistant();
        return;
    }
    videoSetAssistantStack->setCurrentIndex(kCreateProgressPage);
    videoSetAssistantProgress->setRange(0, 100);
    videoSetAssistantProgress->setValue(0);
    // Live state comes from the stage list; these only carry the outcome.
    videoSetProgressPhaseLabel->setProperty("notice", QString());
    videoSetProgressPartLabel->setProperty("verifiedCount", 0);
    updateVideoSetAssistant();
    auto arguments = videoSetEncodeArguments("set-encode");
    if (resume) arguments << "--resume";
    startVideoSetProcess(arguments);
}

void DriveManagerUI::startVideoSetScan() {
    videoSetMissingPartNumbers.clear();
    videoSetUnreadableVideoNames.clear();
    videoSetDetectedSetsList->clear();
    if (videoSetWorkflow.view().path != video_set_workflow::Path::Recover) {
        videoSetWorkflow.reset();
        videoSetWorkflow.choose_recover();
    }
    videoSetWorkflow.begin_scan();
    const QString input = videoSetAssistantRecoveryInputEdit->text().trimmed();
    if (input.isEmpty() || !QFileInfo::exists(input)) {
        videoSetWorkflow.fail(
            "The selected Video Set location does not exist.",
            "Choose a set folder, manifest, video, or returned-video folder.");
        updateVideoSetAssistant();
        return;
    }
    QString scanTarget = input;
    const QFileInfo selected(input);
    if (selected.isFile() && selected.fileName() == "set_manifest.json") {
        const QDir setRoot(selected.absolutePath());
        const QString returned = setRoot.filePath("returned");
        scanTarget = QDir(returned).entryList(
            {"*.mkv", "*.mp4", "*.webm", "*.avi", "*.mov"},
            QDir::Files).isEmpty()
            ? setRoot.filePath("videos") : returned;
        videoSetCurrentManifest = selected.absoluteFilePath();
        videoSetCurrentSetRoot = selected.absolutePath();
    }
    videoSetAssistantStack->setCurrentIndex(7);
    videoSetScanSummaryLabel->setText(
        tr("Checking embedded Video Set information..."));
    updateVideoSetAssistant();
    startVideoSetProcess({"set-inspect", scanTarget});
}

void DriveManagerUI::startVideoSetRecovery(const bool resume) {
    if (!videoSetWorkflow.view().can_recover) return;
    const QString input = videoSetAssistantRecoveryInputEdit->text().trimmed();
    const QString output = videoSetAssistantRecoveryOutputEdit->text().trimmed();
    if (input.isEmpty() || output.isEmpty()) {
        videoSetWorkflow.fail(
            "A recovery location is missing.",
            "Choose the returned videos and a recovered output folder.");
        updateVideoSetAssistant();
        return;
    }
    videoSetWorkflow.begin_recovery();
    videoSetAssistantStack->setCurrentIndex(8);
    videoSetRecoveryProgressBar->setRange(0, 0);
    videoSetRecoveryProgressLabel->setText(tr("Reading returned video"));
    updateVideoSetAssistant();
    QStringList arguments{"set-recover", input, output};
    if (resume) arguments << "--resume";
    startVideoSetProcess(arguments);
}

void DriveManagerUI::handleVideoSetOutput(const QString &text) {
    videoSetProcessBuffer += text;
    if (!videoSetAssistantOperation) return;

    if (videoSetActiveCommand == "set-plan" ||
        videoSetActiveCommand == "set-encode") {
        videoSetAssistantPlanTable->setRowCount(0);
        const QRegularExpression partExpression(
            R"(P(\d+): offset=(\d+) bytes=(\d+) frames=(\d+) duration=([0-9.]+)s estimated-video=(\d+) bytes)");
        auto matches = partExpression.globalMatch(videoSetProcessBuffer);
        while (matches.hasNext()) {
            const auto match = matches.next();
            const int row = videoSetAssistantPlanTable->rowCount();
            videoSetAssistantPlanTable->insertRow(row);
            const QStringList values{
                match.captured(1), match.captured(3), match.captured(4),
                match.captured(5) + " s", match.captured(6), "Planned"};
            for (int column = 0; column < values.size(); ++column)
                videoSetAssistantPlanTable->setItem(
                    row, column, new QTableWidgetItem(values.at(column)));
        }
    }

    const QRegularExpression verified(
        R"(Part\s+(\d+)/(\d+)\s+locally verified exact)");
    auto verifiedMatches = verified.globalMatch(videoSetProcessBuffer);
    int completed = 0;
    int total = 0;
    while (verifiedMatches.hasNext()) {
        const auto match = verifiedMatches.next();
        completed = (std::max)(completed, match.captured(1).toInt());
        total = match.captured(2).toInt();
    }
    if (total > 0) {
        videoSetAssistantProgress->setRange(0, total);
        videoSetAssistantProgress->setValue(completed);
    }

    const QRegularExpression recoveryPart(
        R"((?:Resume:\s+)?part\s+(\d+)\s+already verified)",
        QRegularExpression::CaseInsensitiveOption);
    const auto recoveryMatch = recoveryPart.match(text);
    if (recoveryMatch.hasMatch())
        videoSetRecoveryProgressLabel->setText(
            tr("Verified part %1; writing recovered data")
                .arg(recoveryMatch.captured(1)));

    if (videoSetActiveCommand == "set-inspect") return;
    const QRegularExpression setLine(
        R"(Set\s+([0-9a-fA-F]{32}):\s+([^\r\n]+))");
    auto setMatches = setLine.globalMatch(text);
    while (setMatches.hasNext()) {
        const auto match = setMatches.next();
        videoSetRecoveredSetId = match.captured(1).toUpper();
        const QString display = match.captured(1).left(8) + " — " +
            match.captured(2).trimmed();
        if (videoSetDetectedSetsList->findItems(
                display, Qt::MatchExactly).isEmpty())
            videoSetDetectedSetsList->addItem(display);
    }
}

void DriveManagerUI::handleVideoSetFinished(
    const int exitCode,
    const QProcess::ExitStatus exitStatus) {
    if (!videoSetAssistantOperation) return;
    videoSetAssistantCancelButton->setEnabled(false);
    videoSetAssistantScanButton->setEnabled(true);
    videoSetDownloadButton->setEnabled(
        video_set_workflow::is_youtube_playlist_url(
            videoSetPlaylistUrlEdit->text().toStdString()));
    const bool success = exitStatus == QProcess::NormalExit && exitCode == 0;
    const auto operationId = videoSetOperationProgress.view().operation_id;
    if (videoSetCancelRequested) {
        (void) videoSetOperationProgress.cancel(
            operationId, QDateTime::currentMSecsSinceEpoch());
        if (videoSetActiveCommand == "set-encode")
            videoSetWorkflow.cancel_encoding();
        else if (videoSetActiveCommand == "set-recover")
            videoSetWorkflow.cancel_recovery();
        if (videoSetActiveCommand == "set-encode")
            videoSetProgressPhaseLabel->setProperty("notice", "stopped");
        updateVideoSetAssistant();
        renderVideoSetActivity();
        return;
    }
    if (exitStatus == QProcess::NormalExit &&
        exitCode == video_set_workflow::kUnsupportedVideoCodecExitCode &&
        (videoSetActiveCommand == "set-inspect" ||
         videoSetActiveCommand == "set-recover")) {
        // Not corruption: the download format is wrong, and "download the
        // affected videos again" would fetch the same AV1 stream.
        const std::string message = QT_TR_NOOP(
            "These videos use a video codec Reliquary cannot read (AV1).");
        const std::string action = QT_TR_NOOP(
            "Download the H.264 (avc1) versions of the videos, then scan again.");
        (void) videoSetOperationProgress.fail(
            operationId, QDateTime::currentMSecsSinceEpoch(), exitCode,
            message, action);
        videoSetWorkflow.fail(message, action);
        updateVideoSetAssistant();
        renderVideoSetActivity();
        if (videoSetInstantRecoveryActive) {
            videoSetInstantRecoveryStatus->setText(tr(
                "The downloaded videos use AV1, a codec Reliquary cannot read. Download the H.264 (avc1) versions and recover them manually."));
            try {
                auto state = instant_recovery::read_job_state(
                    std::filesystem::path(videoSetInstantRecoveryJobRoot.toStdWString()) /
                    "job_state.json");
                state.phase = instant_recovery::Phase::NeedsAttention;
                state.updated_at_epoch_seconds = QDateTime::currentSecsSinceEpoch();
                instant_recovery::write_job_state_atomic(
                    std::filesystem::path(videoSetInstantRecoveryJobRoot.toStdWString()) /
                    "job_state.json", state);
            } catch (...) {}
            videoSetInstantRecoveryActive = false;
        }
        return;
    }
    const bool hasFinalScanSummary =
        videoSetOperationProgress.view().has_scan_summary &&
        !videoSetOperationProgress.view().status.empty();
    if ((videoSetActiveCommand == "set-inspect" && hasFinalScanSummary) ||
        success) {
        (void) videoSetOperationProgress.complete(
            operationId, QDateTime::currentMSecsSinceEpoch());
    } else {
        (void) videoSetOperationProgress.fail(
            operationId, QDateTime::currentMSecsSinceEpoch(), exitCode,
            "The Video Set operation did not finish.",
            "Review the suggested action or technical log, then retry.");
    }

    if (videoSetActiveCommand == "set-plan") {
        if (!success) {
            videoSetPlanningInputKey.clear();
            videoSetPlannedInputKey.clear();
            videoSetWorkflow.fail(
                "The Video Set plan could not be calculated.",
                "Check the source, output folder, disk access, and technical details.");
            updateVideoSetAssistant();
            return;
        }
        if (videoSetPlanningInputKey.isEmpty() ||
            videoSetPlanningInputKey != currentVideoSetPlanInputKey()) {
            videoSetPlannedInputKey.clear();
            videoSetWorkflow.invalidate_plan();
            videoSetPlanSummaryLabel->setText(tr(
                "The planning inputs changed. Calculate a new plan."));
            videoSetPlanMetricsLabel->clear();
            updateVideoSetAssistant();
            return;
        }
        video_set::SetPlan plan;
        const QRegularExpression id(R"(Set ID:\s*([0-9a-fA-F]{32}))");
        const QRegularExpression source(
            R"(Source:\s*(.+)\s+\((\d+) bytes\))");
        const QRegularExpression profile(
            R"(Profile/config:\s*([^/\r\n]+)\s*/\s*([^\r\n]+))");
        const QRegularExpression parts(R"(Parts:\s*(\d+))");
        const auto idMatch = id.match(videoSetProcessBuffer);
        const auto sourceMatch = source.match(videoSetProcessBuffer);
        const auto profileMatch = profile.match(videoSetProcessBuffer);
        const auto partsMatch = parts.match(videoSetProcessBuffer);
        try {
            if (idMatch.hasMatch())
                plan.set_id = video_set::id_from_hex(
                    idMatch.captured(1).toStdString());
        } catch (...) {
        }
        if (sourceMatch.hasMatch()) {
            plan.original_filename = sourceMatch.captured(1).trimmed().toStdString();
            plan.original_file_size = sourceMatch.captured(2).toULongLong();
        }
        if (profileMatch.hasMatch()) {
            plan.profile_name = profileMatch.captured(1).trimmed().toStdString();
            plan.config_id = profileMatch.captured(2).trimmed().toStdString();
        }
        const int partCount = partsMatch.hasMatch()
            ? partsMatch.captured(1).toInt()
            : videoSetAssistantPlanTable->rowCount();
        plan.parts.resize(static_cast<std::size_t>((std::max)(0, partCount)));
        for (int row = 0; row < videoSetAssistantPlanTable->rowCount(); ++row) {
            auto &part = plan.parts[static_cast<std::size_t>(row)];
            part.part_index = static_cast<uint32_t>(row);
            part.chunk_size = videoSetAssistantPlanTable->item(row, 1)
                ->text().toULongLong();
            part.estimated_frames = videoSetAssistantPlanTable->item(row, 2)
                ->text().toULongLong();
            part.estimated_duration_seconds =
                videoSetAssistantPlanTable->item(row, 3)
                    ->text().section(' ', 0, 0).toDouble();
            part.estimated_output_bytes =
                videoSetAssistantPlanTable->item(row, 4)
                    ->text().toULongLong();
        }
        videoSetWorkflow.apply_plan(plan);
        videoSetPlannedInputKey = videoSetPlanningInputKey;
        const auto summary = video_set_workflow::summarize_plan(plan);
        videoSetPlanSummaryLabel->setProperty(
            "plannedPartCount", static_cast<int>(summary.part_count));
        videoSetPlanMetricsLabel->setProperty("planMaximumSeconds",
            summary.maximum_part_duration_seconds);
        videoSetPlanMetricsLabel->setProperty("planTotalSeconds",
            summary.total_duration_seconds);
        videoSetPlanMetricsLabel->setProperty("planTotalOutputBytes",
            QVariant::fromValue<qulonglong>(
                summary.total_estimated_output_bytes));
        videoSetPlanMetricsLabel->setProperty("planTemporaryBytes",
            QVariant::fromValue<qulonglong>(summary.temporary_disk_bytes));
        videoSetPlanMetricsLabel->setProperty("planRecoveryBytes",
            QVariant::fromValue<qulonglong>(summary.recovery_disk_bytes));
        videoSetPlanMetricsLabel->setProperty("planHighCapacity",
            videoSetHighCapacityRadio->isChecked());
        updateVideoSetPlanSummaryText();
        videoSetAssistantProgress->setRange(0, 100);
        videoSetAssistantProgress->setValue(100);
        updateVideoSetAssistant();
        return;
    }

    if (videoSetActiveCommand == "set-encode") {
        if (!success || !videoSetProcessBuffer.contains(
                "locally verified and atomically published")) {
            videoSetWorkflow.cancel_encoding();
            videoSetProgressPhaseLabel->setProperty("notice", "incomplete");
            videoSetProgressResumeButton->setEnabled(true);
            updateVideoSetAssistant();
            return;
        }
        const QRegularExpression published(
            R"(atomically published:\s*([^\r\n]+))");
        const auto match = published.match(videoSetProcessBuffer);
        if (match.hasMatch()) {
            videoSetCurrentSetRoot = match.captured(1).trimmed();
            videoSetCurrentManifest = QDir(videoSetCurrentSetRoot)
                .filePath("set_manifest.json");
            rememberRecentVideoSet(videoSetCurrentManifest);
        }
        const uint32_t count = videoSetWorkflow.view().part_count;
        videoSetWorkflow.apply_local_verification(count);
        videoSetCreateCompletedAt = QDateTime::currentDateTime();
        videoSetAssistantProgress->setRange(0, static_cast<int>(count));
        videoSetAssistantProgress->setValue(static_cast<int>(count));
        videoSetProgressPhaseLabel->setProperty("notice", QString());
        videoSetProgressPartLabel->setProperty("verifiedCount", count);
        videoSetProgressContinueButton->setEnabled(true);
        updateVideoSetAssistant();
        return;
    }

    if (videoSetActiveCommand == "set-inspect") {
        const QRegularExpression setSummary(QStringLiteral(
            R"(^Set ([0-9a-fA-F]{32}): ([^\r\n]+), available (\d+)/(\d+) parts, duplicates (\d+), conflicts (\d+), missing (\d+))"),
            QRegularExpression::MultilineOption);
        auto detected = setSummary.globalMatch(videoSetProcessBuffer);
        while (detected.hasNext()) {
            const auto set = detected.next();
            videoSetRecoveredSetId = set.captured(1).toUpper();
            auto *row = new QListWidgetItem(
                tr("%1 — %2 · %3/%4 parts found · %5 duplicate · %6 conflict · %7 missing")
                    .arg(set.captured(1).left(8), set.captured(2),
                         set.captured(3), set.captured(4), set.captured(5),
                         set.captured(6), set.captured(7)),
                videoSetDetectedSetsList);
            row->setData(Qt::UserRole, set.captured(2));
            row->setToolTip(row->text());
        }
        video_set_workflow::ScanSummary summary =
            hasFinalScanSummary
            ? videoSetOperationProgress.view().scan
            : video_set_workflow::ScanSummary{};
        const QRegularExpression available(
            R"(available\s+(\d+)/(\d+)\s+parts,\s+duplicates\s+(\d+))");
        const auto match = available.match(videoSetProcessBuffer);
        if (!hasFinalScanSummary &&
            match.hasMatch()) {
            summary.returned_parts = match.captured(1).toUInt();
            summary.exact_parts = summary.returned_parts;
            summary.expected_parts = match.captured(2).toUInt();
            summary.duplicate_count = match.captured(3).toUInt();
            for (uint32_t index = summary.returned_parts;
                 index < summary.expected_parts; ++index)
                summary.missing_parts.push_back(index);
        }
        const QRegularExpression conflicts(R"(conflicts\s+(\d+))");
        const auto conflictMatch = conflicts.match(videoSetProcessBuffer);
        if (!hasFinalScanSummary &&
            conflictMatch.hasMatch())
            summary.conflict_count = conflictMatch.captured(1).toUInt();
        const QRegularExpression corrupt(R"(Corrupt/unreadable videos:\s*(\d+))");
        const auto corruptMatch = corrupt.match(videoSetProcessBuffer);
        if (!hasFinalScanSummary &&
            corruptMatch.hasMatch()) {
            const uint32_t count = corruptMatch.captured(1).toUInt();
            for (uint32_t index = 0; index < count; ++index)
                summary.corrupt_parts.push_back(index);
        }
        if (!hasFinalScanSummary &&
            !match.hasMatch()) {
            videoSetWorkflow.fail(
                "No valid Video Set parts were found.",
                "Choose downloaded video files or a Video Set folder and scan again.");
        } else if (videoSetDetectedSetsList->count() > 1) {
            videoSetWorkflow.fail(
                "More than one Video Set was found in this folder.",
                "Choose a set-specific folder or manifest so recovery cannot mix sets.");
        } else {
            videoSetWorkflow.apply_scan(std::move(summary));
        }
        updateVideoSetAssistant();
        renderVideoSetActivity();
        if (videoSetInstantRecoveryActive) {
            if (videoSetDetectedSetsList->count() != 1 ||
                !videoSetWorkflow.view().can_recover) {
                videoSetInstantRecoveryStatus->setText(
                    videoSetDetectedSetsList->count() > 1
                    ? tr("Multiple Video Sets were found. Select a set-specific source; automatic recovery stopped safely.")
                    : tr("The playlist does not contain one complete recoverable set. Review missing, corrupt, duplicate, and conflict details."));
                try {
                    auto state = instant_recovery::read_job_state(
                        std::filesystem::path(videoSetInstantRecoveryJobRoot.toStdWString()) /
                        "job_state.json");
                    state.phase = instant_recovery::Phase::NeedsAttention;
                    state.updated_at_epoch_seconds = QDateTime::currentSecsSinceEpoch();
                    instant_recovery::write_job_state_atomic(
                        std::filesystem::path(videoSetInstantRecoveryJobRoot.toStdWString()) /
                        "job_state.json", state);
                } catch (...) {}
                return;
            }
            const QRegularExpression source(
                R"(Set\s+[0-9a-fA-F]{32}:\s+(.+),\s+available)");
            const auto sourceMatch = source.match(videoSetProcessBuffer);
            const QString filename = sourceMatch.hasMatch()
                ? sourceMatch.captured(1).trimmed() : QString();
            if (!filename.isEmpty() && QFileInfo::exists(
                    QDir(videoSetAssistantRecoveryOutputEdit->text())
                        .filePath(filename))) {
                videoSetInstantRecoveryStatus->setText(tr(
                    "The recovered file already exists. Choose a different folder or use the manual recovery controls to confirm overwrite."));
                return;
            }
            videoSetInstantRecoveryStatus->setText(tr(
                "One complete set was found. Recovering and checking the full-file SHA-256..."));
            try {
                auto state = instant_recovery::read_job_state(
                    std::filesystem::path(videoSetInstantRecoveryJobRoot.toStdWString()) /
                    "job_state.json");
                state.phase = instant_recovery::Phase::Recovering;
                state.updated_at_epoch_seconds = QDateTime::currentSecsSinceEpoch();
                instant_recovery::write_job_state_atomic(
                    std::filesystem::path(videoSetInstantRecoveryJobRoot.toStdWString()) /
                    "job_state.json", state);
            } catch (...) {}
            QTimer::singleShot(0, this, [this]() {
                startVideoSetRecovery(true);
            });
        }
        return;
    }

    if (videoSetActiveCommand == "set-recover") {
        const auto &operation = videoSetOperationProgress.view();
        const bool structuredExact = operation.status == "recovered_exact" &&
            !operation.sha256.empty() && !operation.output_path.empty();
        if (success && (structuredExact ||
                        videoSetProcessBuffer.contains("Recovered exact"))) {
            const QRegularExpression final(R"(Final:\s*([^\r\n]+))");
            const QRegularExpression sha(R"(SHA-256:\s*([0-9a-fA-F]{64}))");
            const QRegularExpression profile(R"(Profile:\s*([^\r\n]+))");
            const auto finalMatch = final.match(videoSetProcessBuffer);
            const auto shaMatch = sha.match(videoSetProcessBuffer);
            const auto profileMatch = profile.match(videoSetProcessBuffer);
            const QString output = structuredExact
                ? QString::fromStdString(operation.output_path)
                : (finalMatch.hasMatch()
                    ? finalMatch.captured(1).trimmed() : QString());
            videoSetFinalSha = structuredExact
                ? QString::fromStdString(operation.sha256).toUpper()
                : (shaMatch.hasMatch()
                    ? shaMatch.captured(1).toUpper() : QString());
            videoSetRecoveredProfileName = !operation.profile_name.empty()
                ? QString::fromStdString(operation.profile_name)
                : (profileMatch.hasMatch()
                    ? profileMatch.captured(1).trimmed() : QString());
            videoSetWorkflow.apply_recovery_result(
                output.toStdString(), true);
            videoSetRecoveryCompletedAt = QDateTime::currentDateTime();
            if (videoSetInstantRecoveryActive) {
                videoSetInstantRecoveryStatus->setText(tr(
                    "Your file was recovered exactly. Full-file SHA-256 matches."));
                try {
                    auto state = instant_recovery::read_job_state(
                        std::filesystem::path(videoSetInstantRecoveryJobRoot.toStdWString()) /
                        "job_state.json");
                    state.phase = instant_recovery::Phase::RecoveredExact;
                    state.final_output_path = output.toStdString();
                    state.final_sha256 = videoSetFinalSha.toStdString();
                    state.final_sha_exact = true;
                    state.updated_at_epoch_seconds = QDateTime::currentSecsSinceEpoch();
                    instant_recovery::write_job_state_atomic(
                        std::filesystem::path(videoSetInstantRecoveryJobRoot.toStdWString()) /
                        "job_state.json", state);
                } catch (...) {}
                videoSetInstantRecoveryActive = false;
            }
            videoSetRecoveryProgressBar->setRange(0, 100);
            videoSetRecoveryProgressBar->setValue(100);
            updateRecoverySummary();
        } else if (exitCode == 3) {
            video_set_workflow::ScanSummary summary;
            summary.expected_parts = videoSetWorkflow.view().part_count;
            summary.returned_parts = 0;
            summary.missing_parts = {0};
            videoSetWorkflow.apply_scan(std::move(summary));
        } else if (exitCode == 4) {
            video_set_workflow::ScanSummary summary;
            summary.expected_parts = videoSetWorkflow.view().part_count;
            summary.corrupt_parts = {0};
            videoSetWorkflow.apply_scan(std::move(summary));
        } else {
            videoSetWorkflow.apply_recovery_result({}, false);
        }
        updateVideoSetAssistant();
        renderVideoSetActivity();
    }
}

void DriveManagerUI::updateVideoSetAssistant() {
    const auto &view = videoSetWorkflow.view();
    const int presentedPage = videoSetAssistantStack->currentIndex();
    const bool createSurface = presentedPage >= kCreateSourcePage &&
        presentedPage <= kRecoverDownloadPage;
    const bool recoverSurface = presentedPage >= kRecoverSetupPage &&
        presentedPage <= kRecoverDonePage;
    const bool owningSurface =
        (view.path == video_set_workflow::Path::Create && createSurface) ||
        (view.path == video_set_workflow::Path::Recover && recoverSurface);
    QString primaryMessage = translatedWorkflowText(view.primary_message);
    if (view.state == video_set_workflow::State::Planned)
        primaryMessage = tr("Your file will be divided into %1 videos.")
            .arg(view.part_count);
    else if (view.state == video_set_workflow::State::LocallyVerified)
        primaryMessage = tr("All %1 videos were created and verified locally.")
            .arg(view.part_count);
    else if (view.state ==
             video_set_workflow::State::IncompleteMissingParts)
        primaryMessage = tr("%1 of %2 parts are missing.")
            .arg(view.scan.missing_parts.size())
            .arg(view.scan.expected_parts);
    else if (view.state == video_set_workflow::State::ReadyToRecover)
        primaryMessage = tr("All %1 of %2 parts were found and verified.")
            .arg(view.scan.returned_parts)
            .arg(view.scan.expected_parts);
    videoSetPrimaryMessage->setText(primaryMessage);
    const char *messageState = "info";
    if (view.state == video_set_workflow::State::RecoveredExact ||
        view.state == video_set_workflow::State::ReadyToRecover ||
        view.state == video_set_workflow::State::LocallyVerified)
        messageState = "success";
    else if (view.state == video_set_workflow::State::IncompleteMissingParts)
        messageState = "warning";
    else if (view.state == video_set_workflow::State::ConflictDetected ||
             view.state == video_set_workflow::State::CorruptPartsDetected ||
             view.state == video_set_workflow::State::Failed)
        messageState = "error";
    videoSetPrimaryMessage->setProperty("vsxState", messageState);
    videoSetPrimaryMessage->style()->unpolish(videoSetPrimaryMessage);
    videoSetPrimaryMessage->style()->polish(videoSetPrimaryMessage);
    const QString suggestedAction = translatedWorkflowText(view.suggested_action);
    videoSetPrimaryMessage->setAccessibleDescription(suggestedAction);

    const bool detachedPresentation = presentedPage == kHomePage ||
        presentedPage == kRecentPage ||
        (view.path == video_set_workflow::Path::Create && recoverSurface) ||
        (view.path == video_set_workflow::Path::Recover && createSurface);
    if (!detachedPresentation) switch (view.state) {
        case video_set_workflow::State::Welcome:
            videoSetAssistantStack->setCurrentIndex(0); break;
        case video_set_workflow::State::SourceRequired:
            if (view.path == video_set_workflow::Path::Create)
                videoSetAssistantStack->setCurrentIndex(1);
            break;
        case video_set_workflow::State::Planning:
            videoSetAssistantStack->setCurrentIndex(kCreatePlanPage); break;
        case video_set_workflow::State::Planned:
            if (presentedPage < kCreateSourcePage ||
                presentedPage > kCreatePlanPage)
                videoSetAssistantStack->setCurrentIndex(kCreatePlanPage);
            break;
        case video_set_workflow::State::Encoding:
        case video_set_workflow::State::EncodingPaused:
        case video_set_workflow::State::LocallyVerified:
            videoSetAssistantStack->setCurrentIndex(kCreateProgressPage); break;
        case video_set_workflow::State::AwaitingUpload:
            videoSetAssistantStack->setCurrentIndex(kCreateUploadPage); break;
        case video_set_workflow::State::AwaitingReturnedVideos:
        case video_set_workflow::State::DownloadingReturnedVideos:
            if (view.path == video_set_workflow::Path::Create)
                videoSetAssistantStack->setCurrentIndex(kRecoverDownloadPage);
            else
                videoSetAssistantStack->setCurrentIndex(kRecoverSetupPage);
            break;
        case video_set_workflow::State::ScanningReturnedVideos:
        case video_set_workflow::State::IncompleteMissingParts:
        case video_set_workflow::State::ConflictDetected:
        case video_set_workflow::State::CorruptPartsDetected:
        case video_set_workflow::State::ReadyToRecover:
            videoSetAssistantStack->setCurrentIndex(kRecoverSetupPage); break;
        case video_set_workflow::State::Recovering:
            videoSetAssistantStack->setCurrentIndex(kRecoverProgressPage); break;
        case video_set_workflow::State::RecoveredExact:
            videoSetAssistantStack->setCurrentIndex(kRecoverDonePage); break;
        case video_set_workflow::State::ReadyToPlan:
        case video_set_workflow::State::Failed:
            break;
    }
    const int currentPage = videoSetAssistantStack->currentIndex();
    videoSetPrimaryMessage->setVisible(owningSurface &&
        currentPage != kCreateSourcePage && currentPage != kCreateModePage &&
        currentPage != kRecoverSetupPage && currentPage != kRecoverDonePage &&
        view.state != video_set_workflow::State::LocallyVerified &&
        view.state != video_set_workflow::State::Planned &&
        !primaryMessage.isEmpty());
    videoSetCreateVideosButton->setEnabled(
        currentVideoSetPlanMatches());
    videoSetModeContinueButton->setText(currentVideoSetPlanMatches()
        ? tr("Review plan") : tr("Calculate plan"));
    videoSetProgressContinueButton->setVisible(
        view.state == video_set_workflow::State::LocallyVerified);
    videoSetProgressOpenFolderButton->setVisible(
        view.state == video_set_workflow::State::LocallyVerified);
    videoSetCreateResultCardButton->setVisible(
        view.state == video_set_workflow::State::LocallyVerified &&
        currentCreateResultCard().has_value());
    videoSetProgressResumeButton->setVisible(
        view.state == video_set_workflow::State::EncodingPaused);
    videoSetRecoveryResultCardButton->setVisible(
        view.state == video_set_workflow::State::RecoveredExact &&
        currentRecoveryResultCard().has_value());
    videoSetAssistantRecoverButton->setEnabled(
        view.can_recover && !videoSetOperationProgress.view().is_busy);
    const bool recovery = view.path == video_set_workflow::Path::Recover;
    const bool scanFailed = recovery && (view.state == video_set_workflow::State::Failed ||
        view.state == video_set_workflow::State::IncompleteMissingParts ||
        view.state == video_set_workflow::State::CorruptPartsDetected ||
        view.state == video_set_workflow::State::ConflictDetected);
    const bool hasScanCounts = recovery &&
        (view.scan.expected_parts != 0 || view.scan.returned_parts != 0 ||
         !view.scan.corrupt_parts.empty());
    const QString scanSummary = view.can_recover ? tr("Everything is ready.")
        : scanFailed ? primaryMessage : QString();
    videoSetScanSummaryLabel->setText(scanSummary);
    videoSetScanOutcome->setVisible(!scanSummary.isEmpty());
    videoSetScanMetrics->setVisible(hasScanCounts);
    videoSetDetectedSetsList->setVisible(hasScanCounts &&
                                        videoSetDetectedSetsList->count() != 0);
    QStringList issues;
    if (scanFailed && !videoSetMissingPartNumbers.isEmpty())
        issues << tr("Missing part numbers: %1").arg(
            videoSetMissingPartNumbers.join(tr(", ")));
    if (scanFailed && !videoSetUnreadableVideoNames.isEmpty())
        issues << tr("Unreadable videos: %1").arg(
            videoSetUnreadableVideoNames.join(tr(", ")));
    videoSetScanIssuesLabel->setText(issues.join(QLatin1Char('\n')));
    videoSetScanIssuesLabel->setVisible(!issues.isEmpty());
    if (videoSetScanMetricValues.size() == 5) {
        videoSetScanMetricValues[0]->setText(QString::number(view.scan.exact_parts));
        videoSetScanMetricValues[1]->setText(QString::number(
            view.scan.missing_parts.size()));
        videoSetScanMetricValues[2]->setText(QString::number(
            view.scan.corrupt_parts.size()));
        videoSetScanMetricValues[3]->setText(QString::number(
            view.scan.duplicate_count));
        videoSetScanMetricValues[4]->setText(QString::number(
            view.scan.conflict_count));
        for (int index = 0; index < videoSetScanMetricValues.size(); ++index) {
            auto *metric = qobject_cast<QFrame *>(
                videoSetScanMetricValues[index]->parentWidget());
            if (!metric) continue;
            const int value = videoSetScanMetricValues[index]->text().toInt();
            const char *state = index == 0 ? "success" :
                (value > 0 ? (index == 1 ? "warning" : "error") : "muted");
            metric->setProperty("vsxState", state);
            metric->style()->unpolish(metric);
            metric->style()->polish(metric);
        }
    }
    videoSetRecoveryAvailabilityLabel->setText(view.can_recover
        ? tr("Scan complete. Select Recover Original File to rebuild the file.")
        : suggestedAction);
    videoSetRecoveryAvailabilityLabel->setVisible(
        !videoSetRecoveryAvailabilityLabel->text().isEmpty());
    renderVideoSetActivity();
    updateWizardActionBarVisibility();
    if (videoSetWizardActionStack) {
        for (auto *button :
             videoSetWizardActionStack->findChildren<QPushButton *>())
            button->setAccessibleName(button->text());
    }
    updateOnboardingAvailability();
}

void DriveManagerUI::updateVideoSetStepper() {
    using namespace video_set_workflow;
    const int page = videoSetAssistantStack->currentIndex();
    const bool create = page >= kCreateSourcePage && page <= kCreateUploadPage;
    const bool recover = page >= kRecoverDownloadPage && page <= kRecoverDonePage;
    videoSetStepIndicator->setVisible(create || recover);
    if (!create && !recover) return;

    const auto state = videoSetWorkflow.view().state;
    const auto &operation = videoSetOperationProgress.view();
    const QStringList steps = create
        ? QStringList{tr("File"), tr("Mode"), tr("Create Videos"), tr("YouTube")}
        : QStringList{tr("Choose"), tr("Check"), tr("Recover"), tr("Verify"), tr("Done")};
    int active = 0;
    switch (page) {
        case kCreateModePage: active = 1; break;
        case kCreatePlanPage:
        case kCreateProgressPage: active = 2; break;
        case kCreateUploadPage: active = 3; break;
        case kRecoverSetupPage:
            if (state == State::ScanningReturnedVideos ||
                state == State::ReadyToRecover ||
                state == State::IncompleteMissingParts ||
                state == State::CorruptPartsDetected ||
                state == State::ConflictDetected ||
                (state == State::Failed && operation.operation_type == OperationType::Scan))
                active = 1;
            break;
        case kRecoverProgressPage:
            active = operation.phase == OperationPhase::CheckingFullFile ? 3 : 2;
            break;
        case kRecoverDonePage: active = 4; break;
        default: break;
    }
    const bool failed = (page == kRecoverSetupPage &&
        (state == State::IncompleteMissingParts || state == State::CorruptPartsDetected ||
         state == State::ConflictDetected || (state == State::Failed && active == 1))) ||
        (operation.state == OperationState::Failed &&
         should_present_operation(currentOperationPresentationPage(), operation,
                                  currentVideoSetPlanMatches()));
    videoSetStepIndicator->setAccessibleName(tr("Workflow steps"));
    videoSetStepIndicator->setSteps(steps, active, failed ? active : -1);
    videoSetStepIndicator->setAccessibleDescription(failed
        ? tr("Step %1 of %2: %3. Needs attention.").arg(active + 1).arg(steps.size()).arg(steps.at(active))
        : tr("Step %1 of %2: %3").arg(active + 1).arg(steps.size()).arg(steps.at(active)));
}

void DriveManagerUI::updateRecoverySummary() {
    if (!videoSetSuccessDetailsLabel) return;
    const auto result = currentRecoveryResultCard();
    if (!result) return;
    const QFileInfo output(QString::fromStdString(videoSetWorkflow.view().final_output_path));
    const QString profile = result->profileName.contains("high", Qt::CaseInsensitive)
        ? tr("High Capacity") : tr("Resilient");
    const QStringList details{
        tr("File: %1").arg(result->fileName),
        tr("Folder: %1").arg(QDir::toNativeSeparators(output.absolutePath())),
        tr("Size: %1").arg(QLocale(uiLanguage).formattedDataSize(
            static_cast<qint64>(result->fileSizeBytes))),
        tr("Parts: %1").arg(result->partCount),
        tr("Profile: %1").arg(profile),
        tr("The full-file SHA-256 matches the original.")};
    videoSetSuccessDetailsLabel->setText(details.join(QLatin1Char('\n')));
    videoSetCopyShaButton->setToolTip(result->sha256);
}

QString DriveManagerUI::findYtDlpExecutable() const {
    const QString fromPath = QStandardPaths::findExecutable("yt-dlp");
#ifdef Q_OS_WIN
    const QString executableName = "yt-dlp.exe";
#else
    const QString executableName = "yt-dlp";
#endif
    const QString applicationDirectory =
        QCoreApplication::applicationDirPath();
    const QStringList candidates{
        QDir(applicationDirectory).filePath(executableName),
        QDir(applicationDirectory).filePath("tools/" + executableName),
        QDir(applicationDirectory).filePath("../tools/" + executableName)};
    const QString selected = QSettings().value(
        "videoSet/ytdlpPath").toString();
    std::vector<std::string> toolCandidates;
    for (const auto &candidate : candidates)
        toolCandidates.push_back(candidate.toStdString());
    const auto found = video_set_workflow::select_ytdlp_executable(
        fromPath.toStdString(), std::move(toolCandidates),
        selected.toStdString(), [](const std::string_view value) {
            return QFileInfo(QString::fromStdString(std::string(value)))
                .isExecutable();
        });
    return QString::fromStdString(found);
}

void DriveManagerUI::startYouTubeSync() {
    if (videoSetCurrentManifest.isEmpty() ||
        !QFileInfo::exists(videoSetCurrentManifest)) {
        videoSetYouTubeSyncStatus->setText(tr(
            "A locally verified Video Set is required before sync."));
        return;
    }
    const QSettings settings;
    if (!settings.value("youtube/connected", false).toBool()) {
        videoSetYouTubeSyncStatus->setText(tr(
            "YouTube is not connected. Connect it in Settings or upload manually."));
        return;
    }
    try {
        auto store = youtube_sync::make_platform_credential_store();
        const auto protectedToken = store->load("youtube-oauth");
        if (!protectedToken)
            throw std::runtime_error("secure OAuth credentials are unavailable");
        const auto token = youtube_sync::parse_token_record(*protectedToken);
        if (token.expires_at_epoch_seconds > 0 &&
            token.expires_at_epoch_seconds <=
                QDateTime::currentSecsSinceEpoch() + 30) {
            if (token.refresh_token.empty())
                throw std::runtime_error("OAuth refresh token is unavailable");
            const auto config = youtube_sync::read_oauth_client_config(
                std::filesystem::path(QSettings().value(
                    "youtube/oauthClientConfigPath").toString().toStdWString()));
            if (!config.configured())
                throw std::runtime_error("OAuth client configuration is unavailable");
            youtubePendingSyncAfterRefresh = true;
            videoSetYouTubeSyncStatus->setText(tr(
                "Refreshing YouTube authorization..."));
            youtubeNetworkService->refreshAccessToken(
                config, QString::fromStdString(token.refresh_token));
            return;
        }
        if (token.access_token.empty())
            throw std::runtime_error("OAuth access token needs refresh");
        youtubeSyncAccessToken = QString::fromStdString(token.access_token);
        const auto plan = video_set::read_manifest(
            std::filesystem::path(videoSetCurrentManifest.toStdWString()));
        const std::string setId = video_set::id_hex(plan.set_id);
        youtubeSyncStatePath = QDir(videoSetCurrentSetRoot).filePath(
            "youtube_sync_state.json");
        if (QFileInfo::exists(youtubeSyncStatePath)) {
            youtubeRuntimeSyncState = youtube_sync::read_sync_state(
                std::filesystem::path(youtubeSyncStatePath.toStdWString()),
                setId);
        } else {
            youtubeRuntimeSyncState = {};
            youtubeRuntimeSyncState.set_id = setId;
            youtubeRuntimeSyncState.requested_privacy =
                youtube_sync::parse_privacy(settings.value(
                    "youtube/defaultPrivacy", "unlisted").toString().toStdString());
            youtubeRuntimeSyncState.actual_privacy =
                youtubeRuntimeSyncState.requested_privacy;
            for (const auto &part : plan.parts) {
                youtube_sync::PartState remote;
                remote.part_index = part.part_index;
                remote.part_id = video_set::id_hex(part.part_id);
                remote.video_path = (std::filesystem::path(
                    videoSetCurrentSetRoot.toStdWString()) / "videos" /
                    path_from_utf8(part.expected_video_filename)).string();
                remote.requested_privacy =
                    youtubeRuntimeSyncState.requested_privacy;
                remote.actual_privacy = remote.requested_privacy;
                youtubeRuntimeSyncState.parts.push_back(std::move(remote));
            }
            youtube_sync::write_sync_state_atomic(
                std::filesystem::path(youtubeSyncStatePath.toStdWString()),
                youtubeRuntimeSyncState);
        }
        videoSetYouTubeSyncButton->setEnabled(false);
        videoSetYouTubeSyncPauseButton->setEnabled(true);
        videoSetYouTubeSyncProgress->setRange(0, 100);
        if (!youtubeRuntimeSyncState.playlist_created) {
            youtubeSyncOperation = "playlist_create";
            videoSetYouTubeSyncStatus->setText(tr("Creating playlist..."));
            youtubeSyncRequestId = youtubeNetworkService->execute(
                youtube_sync::create_playlist_request(
                    youtube_endpoint_set(), youtubeSyncAccessToken.toStdString(),
                    "Reliquary - Set " + setId.substr(0, 8),
                    youtubeRuntimeSyncState.requested_privacy));
        } else {
            continueYouTubeUpload();
        }
    } catch (const std::exception &error) {
        videoSetYouTubeSyncStatus->setText(tr(
            "YouTube Sync needs attention: %1. Manual upload remains available.")
            .arg(QString::fromUtf8(error.what())));
        videoSetYouTubeSyncButton->setEnabled(true);
        videoSetYouTubeSyncPauseButton->setEnabled(false);
    }
}

void DriveManagerUI::continueYouTubeUpload() {
    const auto persist = [this]() {
        youtubeRuntimeSyncState.last_updated =
            QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString();
        youtube_sync::write_sync_state_atomic(
            std::filesystem::path(youtubeSyncStatePath.toStdWString()),
            youtubeRuntimeSyncState);
    };
    // Uploading a part and adding it to the playlist are separate requests.
    // If the playlist insert failed (or the app stopped in between), the part
    // is Uploaded but not in the playlist, and a playlist-based recovery would
    // report it missing. Finish those inserts before uploading anything else.
    if (!youtubeRuntimeSyncState.playlist_id.empty()) {
        const auto unlisted = std::find_if(youtubeRuntimeSyncState.parts.begin(),
            youtubeRuntimeSyncState.parts.end(), [](const youtube_sync::PartState &part) {
                return part.upload_state == youtube_sync::UploadState::Uploaded &&
                    !part.youtube_video_id.empty() && part.playlist_item_id.empty();
            });
        if (unlisted != youtubeRuntimeSyncState.parts.end()) {
            youtubeSyncPartIndex = static_cast<uint32_t>(
                std::distance(youtubeRuntimeSyncState.parts.begin(), unlisted));
            youtubeSyncOperation = "playlist_insert";
            videoSetYouTubeSyncStatus->setText(tr(
                "Adding Part %1 to the YouTube playlist...").arg(unlisted->part_index + 1));
            youtubeSyncRequestId = youtubeNetworkService->execute(
                youtube_sync::add_playlist_item_request(
                    youtube_endpoint_set(), youtubeSyncAccessToken.toStdString(),
                    youtubeRuntimeSyncState.playlist_id,
                    unlisted->youtube_video_id, unlisted->part_index));
            return;
        }
    }
    auto next = std::find_if(youtubeRuntimeSyncState.parts.begin(),
        youtubeRuntimeSyncState.parts.end(), [](const youtube_sync::PartState &part) {
            return part.upload_state != youtube_sync::UploadState::Uploaded;
        });
    if (next == youtubeRuntimeSyncState.parts.end()) {
        std::vector<std::string> ids;
        for (const auto &part : youtubeRuntimeSyncState.parts)
            ids.push_back(part.youtube_video_id);
        youtubeSyncOperation = "processing";
        if (youtubeProcessingStartedMs == 0)
            youtubeProcessingStartedMs = QDateTime::currentMSecsSinceEpoch();
        videoSetYouTubeSyncStatus->setText(tr(
            "All parts were uploaded. Checking YouTube processing..."));
        youtubeSyncRequestId = youtubeNetworkService->execute(
            youtube_sync::processing_status_request(
                youtube_endpoint_set(), youtubeSyncAccessToken.toStdString(), ids));
        return;
    }
    youtubeSyncPartIndex = static_cast<uint32_t>(
        std::distance(youtubeRuntimeSyncState.parts.begin(), next));
    auto &part = *next;
    if (part.upload_state == youtube_sync::UploadState::Paused)
        part.upload_state = part.upload_session_uri.empty()
            ? youtube_sync::UploadState::Pending
            : youtube_sync::UploadState::SessionCreated;
    const QFileInfo file(QString::fromStdString(part.video_path));
    if (!file.exists() || !file.isFile()) {
        videoSetYouTubeSyncStatus->setText(tr(
            "Video Set part %1 is missing locally. Manual upload remains available.")
            .arg(part.part_index + 1));
        youtubeSyncOperation.clear();
        return;
    }
    if (part.upload_session_uri.empty()) {
        youtubeSyncOperation = "upload_session";
        videoSetYouTubeSyncStatus->setText(tr("Uploading Part %1 of %2")
            .arg(part.part_index + 1).arg(youtubeRuntimeSyncState.parts.size()));
        youtube_sync::VideoMetadata metadata;
        metadata.set_id = youtubeRuntimeSyncState.set_id;
        metadata.part_index = part.part_index;
        metadata.part_count = static_cast<uint32_t>(
            youtubeRuntimeSyncState.parts.size());
        metadata.privacy = part.requested_privacy;
        metadata.privacy_friendly_titles = QSettings().value(
            "youtube/privacyFriendlyTitles", true).toBool();
        part.upload_state = youtube_sync::UploadState::SessionCreated;
        persist();
        youtubeSyncRequestId = youtubeNetworkService->execute(
            youtube_sync::resumable_session_request(
                youtube_endpoint_set(), youtubeSyncAccessToken.toStdString(), metadata,
                static_cast<uint64_t>(file.size())));
        return;
    }
    QFile input(file.absoluteFilePath());
    if (!input.open(QIODevice::ReadOnly) ||
        !input.seek(static_cast<qint64>(part.uploaded_bytes))) {
        videoSetYouTubeSyncStatus->setText(tr(
            "The current upload part could not be read."));
        youtubeSyncOperation.clear();
        return;
    }
    const auto chunk = youtube_sync::next_upload_chunk(
        part.uploaded_bytes, static_cast<uint64_t>(file.size()));
    const QByteArray bytes = input.read(static_cast<qint64>(chunk.size()));
    youtube_sync::HttpRequest request;
    request.method = "PUT";
    request.url = part.upload_session_uri;
    request.headers = {
        {"Authorization", "Bearer " + youtubeSyncAccessToken.toStdString()},
        {"Content-Type", "video/*"},
        {"Content-Length", std::to_string(bytes.size())},
        {"Content-Range", "bytes " + std::to_string(chunk.first) + "-" +
            std::to_string(chunk.last) + "/" + std::to_string(chunk.total)}};
    request.body.assign(bytes.constData(), static_cast<std::size_t>(bytes.size()));
    part.upload_state = youtube_sync::UploadState::Uploading;
    persist();
    youtubeSyncOperation = "upload_chunk";
    const uint64_t totalBytes = std::accumulate(
        youtubeRuntimeSyncState.parts.begin(), youtubeRuntimeSyncState.parts.end(),
        uint64_t{0}, [](const uint64_t sum, const youtube_sync::PartState &p) {
            return sum + static_cast<uint64_t>(QFileInfo(
                QString::fromStdString(p.video_path)).size());
        });
    const uint64_t doneBytes = std::accumulate(
        youtubeRuntimeSyncState.parts.begin(), youtubeRuntimeSyncState.parts.end(),
        uint64_t{0}, [](const uint64_t sum, const youtube_sync::PartState &p) {
            return sum + p.uploaded_bytes;
        });
    videoSetYouTubeSyncProgress->setValue(totalBytes == 0 ? 0 :
        static_cast<int>(doneBytes * 100 / totalBytes));
    youtubeSyncRequestId = youtubeNetworkService->execute(request);
}

void DriveManagerUI::handleYouTubeSyncResponse(
    const int status, const QByteArray &body,
    const QList<QPair<QByteArray, QByteArray>> &headers) {
    const auto header = [&headers](const QByteArray &name) {
        for (const auto &item : headers)
            if (item.first.compare(name, Qt::CaseInsensitive) == 0)
                return item.second;
        return QByteArray{};
    };
    const auto persist = [this]() {
        youtubeRuntimeSyncState.last_updated =
            QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString();
        youtube_sync::write_sync_state_atomic(
            std::filesystem::path(youtubeSyncStatePath.toStdWString()),
            youtubeRuntimeSyncState);
    };
    try {
        if (youtubeSyncOperation == "playlist_create") {
            if (status < 200 || status >= 300) throw std::runtime_error(
                youtube_sync::classify_api_error(status, body.toStdString(),
                    "playlist_create").user_message);
            const auto object = QJsonDocument::fromJson(body).object();
            youtubeRuntimeSyncState.playlist_id = object.value("id").toString().toStdString();
            if (youtubeRuntimeSyncState.playlist_id.empty())
                throw std::runtime_error("playlist response did not contain an ID");
            youtubeRuntimeSyncState.playlist_url =
                "https://www.youtube.com/playlist?list=" +
                youtubeRuntimeSyncState.playlist_id;
            youtubeRuntimeSyncState.playlist_created = true;
            const auto privacy = object.value("status").toObject()
                .value("privacyStatus").toString();
            if (!privacy.isEmpty())
                youtubeRuntimeSyncState.actual_privacy =
                    youtube_sync::parse_privacy(privacy.toStdString());
            persist();
            youtubeSyncOperation.clear();
            continueYouTubeUpload();
            return;
        }
        auto &part = youtubeRuntimeSyncState.parts.at(youtubeSyncPartIndex);
        if (youtubeSyncOperation == "upload_session") {
            if (status < 200 || status >= 300 || header("Location").isEmpty())
                throw std::runtime_error("YouTube did not create a resumable upload session");
            part.upload_session_uri = header("Location").toStdString();
            part.upload_state = youtube_sync::UploadState::SessionCreated;
            persist();
            youtubeSyncOperation.clear();
            continueYouTubeUpload();
            return;
        }
        if (youtubeSyncOperation == "upload_chunk" ||
            youtubeSyncOperation == "upload_status") {
            const auto decision = youtube_sync::decide_upload_response(
                status, header("Range").toStdString(), body.toStdString());
            if (decision.action == youtube_sync::UploadResponseDecision::Action::NextChunk) {
                youtubeSyncRetryAttempt = 0;
                part.uploaded_bytes = decision.next_offset;
                persist();
                youtubeSyncOperation.clear();
                continueYouTubeUpload();
                return;
            }
            if (decision.action == youtube_sync::UploadResponseDecision::Action::QueryStatus) {
                youtubeSyncOperation = "upload_status";
                uint32_t delay = youtube_sync::exponential_backoff_seconds(
                    youtubeSyncRetryAttempt++);
                bool ok = false;
                const uint32_t retryAfter = header("Retry-After").toUInt(&ok);
                if (ok) delay = retryAfter;
                const auto request = youtube_sync::upload_status_request(
                    part.upload_session_uri, youtubeSyncAccessToken.toStdString(),
                    static_cast<uint64_t>(QFileInfo(
                        QString::fromStdString(part.video_path)).size()));
                QTimer::singleShot(static_cast<int>(delay * 1000), this,
                    [this, request]() {
                    if (youtubeSyncOperation == "upload_status")
                        youtubeSyncRequestId = youtubeNetworkService->execute(request);
                });
                return;
            }
            if (decision.action == youtube_sync::UploadResponseDecision::Action::SessionExpired) {
                part.upload_state = youtube_sync::UploadState::SessionExpired;
                persist();
                throw std::runtime_error(
                    "The upload session expired. Review before retrying to avoid a duplicate.");
            }
            if (decision.action != youtube_sync::UploadResponseDecision::Action::Completed ||
                decision.video_id.empty())
                throw std::runtime_error("YouTube upload failed permanently");
            part.youtube_video_id = decision.video_id;
            youtubeSyncRetryAttempt = 0;
            part.upload_state = youtube_sync::UploadState::Uploaded;
            part.uploaded_bytes = static_cast<uint64_t>(QFileInfo(
                QString::fromStdString(part.video_path)).size());
            const auto object = QJsonDocument::fromJson(body).object();
            const auto actual = object.value("status").toObject()
                .value("privacyStatus").toString();
            if (!actual.isEmpty()) part.actual_privacy =
                youtube_sync::parse_privacy(actual.toStdString());
            persist();
            youtubeSyncOperation = "playlist_insert";
            youtubeSyncRequestId = youtubeNetworkService->execute(
                youtube_sync::add_playlist_item_request(
                    youtube_endpoint_set(), youtubeSyncAccessToken.toStdString(),
                    youtubeRuntimeSyncState.playlist_id,
                    part.youtube_video_id, part.part_index));
            return;
        }
        if (youtubeSyncOperation == "playlist_insert") {
            if (status < 200 || status >= 300)
                throw std::runtime_error(
                    youtube_sync::classify_api_error(status, body.toStdString(),
                        "playlist_insert").user_message);
            part.playlist_item_id = QJsonDocument::fromJson(body).object()
                .value("id").toString().toStdString();
            if (part.playlist_item_id.empty())
                throw std::runtime_error(
                    "YouTube did not confirm the playlist entry for this part");
            persist();
            youtubeSyncOperation.clear();
            continueYouTubeUpload();
            return;
        }
        if (youtubeSyncOperation == "processing") {
            if (status < 200 || status >= 300)
                throw std::runtime_error("YouTube processing status could not be read");
            const auto items = QJsonDocument::fromJson(body).object()
                .value("items").toArray();
            for (const auto &value : items) {
                const auto object = value.toObject();
                const std::string id = object.value("id").toString().toStdString();
                auto found = std::find_if(youtubeRuntimeSyncState.parts.begin(),
                    youtubeRuntimeSyncState.parts.end(), [&](const youtube_sync::PartState &p) {
                        return p.youtube_video_id == id;
                    });
                if (found == youtubeRuntimeSyncState.parts.end()) continue;
                const auto processing = object.value("processingDetails").toObject();
                const QString processingStatus = processing.value(
                    "processingStatus").toString();
                found->processing_state = processingStatus == "succeeded"
                    ? youtube_sync::ProcessingState::Succeeded
                    : processingStatus == "failed"
                    ? youtube_sync::ProcessingState::Failed
                    : youtube_sync::ProcessingState::Processing;
                const auto progress = processing.value("processingProgress").toObject();
                found->processing_parts_done = static_cast<uint64_t>(
                    progress.value("partsProcessed").toDouble());
                found->processing_parts_total = static_cast<uint64_t>(
                    progress.value("partsTotal").toDouble());
                const auto privacy = object.value("status").toObject()
                    .value("privacyStatus").toString();
                if (!privacy.isEmpty()) found->actual_privacy =
                    youtube_sync::parse_privacy(privacy.toStdString());
            }
            youtubeRuntimeSyncState.actual_privacy = std::any_of(
                youtubeRuntimeSyncState.parts.begin(), youtubeRuntimeSyncState.parts.end(),
                [](const youtube_sync::PartState &p) {
                    return p.actual_privacy == youtube_sync::Privacy::Private;
                }) ? youtube_sync::Privacy::Private
                   : youtubeRuntimeSyncState.requested_privacy;
            persist();
            youtubeSyncOperation.clear();
            const auto ready = std::count_if(youtubeRuntimeSyncState.parts.begin(),
                youtubeRuntimeSyncState.parts.end(), [](const youtube_sync::PartState &p) {
                    return p.processing_state == youtube_sync::ProcessingState::Succeeded;
                });
            videoSetYouTubeSyncProgress->setValue(
                youtubeRuntimeSyncState.parts.empty() ? 0 :
                static_cast<int>(ready * 100 / youtubeRuntimeSyncState.parts.size()));
            if (youtubeRuntimeSyncState.actual_privacy == youtube_sync::Privacy::Private) {
                youtubeProcessingStartedMs = 0;
                youtubeProcessingPollAttempt = 0;
                videoSetYouTubeSyncStatus->setText(tr(
                    "Videos were uploaded successfully, but they are Private. Automatic download of YouTube's processed copies is unavailable in this configuration."));
            } else if (ready == static_cast<int>(youtubeRuntimeSyncState.parts.size())) {
                videoSetYouTubeSyncStatus->setText(tr(
                    "All uploaded videos were processed. The playlist is ready for returned-copy verification."));
                videoSetPlaylistUrlEdit->setText(QString::fromStdString(
                    youtubeRuntimeSyncState.playlist_url));
                youtubeProcessingStartedMs = 0;
                youtubeProcessingPollAttempt = 0;
                if (QSettings().value("youtube/autoDownload", true).toBool())
                    QTimer::singleShot(0, this,
                        &DriveManagerUI::startYouTubeReadinessProbe);
            } else {
                if (youtube_sync::processing_poll_timed_out(
                        youtubeProcessingStartedMs,
                        QDateTime::currentMSecsSinceEpoch())) {
                    videoSetYouTubeSyncStatus->setText(tr(
                        "Processing is taking longer than expected. %1 of %2 videos are ready. Resume later to check again.")
                        .arg(ready).arg(youtubeRuntimeSyncState.parts.size()));
                    videoSetYouTubeSyncButton->setText(tr("Resume Upload"));
                    videoSetYouTubeSyncButton->setEnabled(true);
                    videoSetYouTubeSyncPauseButton->setEnabled(false);
                    return;
                }
                const uint32_t delay =
                    youtube_sync::processing_poll_delay_seconds(
                        youtubeProcessingPollAttempt++);
                videoSetYouTubeSyncStatus->setText(tr(
                    "%1 of %2 videos are processed. Checking again in %3 seconds.")
                    .arg(ready).arg(youtubeRuntimeSyncState.parts.size())
                    .arg(delay));
                std::vector<std::string> ids;
                for (const auto &item : youtubeRuntimeSyncState.parts)
                    ids.push_back(item.youtube_video_id);
                const auto request = youtube_sync::processing_status_request(
                    youtube_endpoint_set(), youtubeSyncAccessToken.toStdString(), ids);
                youtubeSyncOperation = "processing";
                QTimer::singleShot(static_cast<int>(delay * 1000), this,
                    [this, request]() {
                    if (youtubeSyncOperation == "processing")
                        youtubeSyncRequestId = youtubeNetworkService->execute(request);
                });
                return;
            }
            videoSetYouTubeSyncButton->setText(tr("Resume Upload"));
            videoSetYouTubeSyncButton->setEnabled(true);
            videoSetYouTubeSyncPauseButton->setEnabled(false);
        }
    } catch (const std::exception &error) {
        youtubeSyncOperation.clear();
        videoSetYouTubeSyncStatus->setText(tr(
            "YouTube Sync needs attention: %1 Manual upload remains available.")
            .arg(QString::fromUtf8(error.what())));
        videoSetYouTubeSyncButton->setText(tr("Resume Upload"));
        videoSetYouTubeSyncButton->setEnabled(true);
        videoSetYouTubeSyncPauseButton->setEnabled(false);
    }
}

void DriveManagerUI::startYouTubeReadinessProbe() {
    if (youtubeRuntimeSyncState.actual_privacy ==
            youtube_sync::Privacy::Private)
        return;
    const QString executable = findYtDlpExecutable();
    if (executable.isEmpty()) {
        videoSetYouTubeSyncStatus->setText(tr(
            "Videos are processed, but yt-dlp is unavailable. Select it or use the manual download controls."));
        videoSetYouTubeSyncButton->setEnabled(true);
        videoSetYouTubeSyncPauseButton->setEnabled(false);
        return;
    }
    if (youtubeProcessingStartedMs == 0)
        youtubeProcessingStartedMs = QDateTime::currentMSecsSinceEpoch();
    if (youtube_sync::processing_poll_timed_out(
            youtubeProcessingStartedMs, QDateTime::currentMSecsSinceEpoch())) {
        youtubeSyncOperation.clear();
        videoSetYouTubeSyncStatus->setText(tr(
            "Processing is taking longer than expected. The 1080p copies are not available yet; Resume later or download manually."));
        videoSetYouTubeSyncButton->setEnabled(true);
        videoSetYouTubeSyncPauseButton->setEnabled(false);
        return;
    }
    if (youtubeReadinessProcess &&
        youtubeReadinessProcess->state() != QProcess::NotRunning)
        return;
    youtubeSyncOperation = "readiness";
    videoSetYouTubeSyncStatus->setText(tr(
        "Waiting for processed 1080p copy..."));
    youtubeReadinessProcess = new QProcess(this);
    youtubeReadinessProcess->setProcessChannelMode(QProcess::MergedChannels);
    connect(youtubeReadinessProcess,
        QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
        [this](const int code, const QProcess::ExitStatus exitStatus) {
        auto *probe = youtubeReadinessProcess;
        youtubeReadinessProcess = nullptr;
        if (probe) probe->deleteLater();
        if (youtubeSyncOperation != "readiness") return;
        if (exitStatus == QProcess::NormalExit && code == 0) {
            for (auto &part : youtubeRuntimeSyncState.parts)
                part.returned_download_state = "ready";
            try {
                youtube_sync::write_sync_state_atomic(
                    std::filesystem::path(youtubeSyncStatePath.toStdWString()),
                    youtubeRuntimeSyncState);
            } catch (...) {}
            youtubeSyncOperation.clear();
            startVideoSetDownload();
            return;
        }
        const uint32_t delay = youtube_sync::processing_poll_delay_seconds(
            youtubeProcessingPollAttempt++);
        videoSetYouTubeSyncStatus->setText(tr(
            "Waiting for processed 1080p copy. Checking again in %1 seconds.")
            .arg(delay));
        QTimer::singleShot(static_cast<int>(delay * 1000), this, [this]() {
            if (youtubeSyncOperation == "readiness")
                startYouTubeReadinessProbe();
        });
    });
    connect(youtubeReadinessProcess, &QProcess::errorOccurred, this,
        [this](const QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return;
        auto *probe = youtubeReadinessProcess;
        youtubeReadinessProcess = nullptr;
        if (probe) probe->deleteLater();
        youtubeSyncOperation.clear();
        videoSetYouTubeSyncStatus->setText(tr(
            "yt-dlp could not check the processed 1080p copies. Manual download remains available."));
        videoSetYouTubeSyncButton->setEnabled(true);
        videoSetYouTubeSyncPauseButton->setEnabled(false);
    });
    youtubeReadinessProcess->start(executable, {
        "--simulate", "--quiet", "--no-warnings", "--format",
        QString::fromStdString(std::string(
            video_set_workflow::kYtDlpFormatSelector)),
        videoSetPlaylistUrlEdit->text()});
}

void DriveManagerUI::startVideoSetDownload() {
    if (videoSetCurrentSetRoot.isEmpty()) {
        videoSetDownloadStatusLabel->setText(
            tr("Open or create a Video Set before downloading its playlist."));
        return;
    }
    const QString executable = findYtDlpExecutable();
    if (executable.isEmpty()) {
        videoSetDownloadStatusLabel->setText(
            tr("yt-dlp was not found. Select the executable or download videos manually. Reliquary does not install it automatically."));
        videoSetSelectYtDlpButton->setFocus();
        return;
    }
    const QString returned = QDir(videoSetCurrentSetRoot).filePath("returned");
    if (!QDir().mkpath(returned)) {
        videoSetDownloadStatusLabel->setText(
            "The returned-videos folder could not be created. Choose a writable set location.");
        return;
    }
    std::vector<std::string> rawArguments;
    try {
        rawArguments = video_set_workflow::ytdlp_arguments(
            videoSetPlaylistUrlEdit->text().toStdString(),
#ifdef Q_OS_WIN
            std::filesystem::path(returned.toStdWString())
#else
            std::filesystem::path(returned.toStdString())
#endif
        );
    } catch (const std::exception &error) {
        videoSetDownloadStatusLabel->setText(error.what());
        return;
    }
    QStringList arguments;
    for (const auto &argument : rawArguments)
        arguments << QString::fromStdString(argument);
    videoSetWorkflow.begin_download();
    videoSetCancelRequested = false;
    videoSetLastAssistantArguments = {"yt-dlp"};
    (void) videoSetOperationProgress.begin(
        video_set_workflow::OperationType::Download,
        video_set_workflow::OperationPhase::Preparing,
        QDateTime::currentMSecsSinceEpoch(),
        "Downloading processed videos",
        "Reliquary is downloading YouTube's processed copies into this set's returned folder.");
    videoSetDownloadProgress->setRange(0, 0);
    videoSetDownloadButton->setEnabled(false);
    videoSetAssistantCancelButton->setEnabled(true);
    videoSetDownloadStatusLabel->setText(
        "Starting yt-dlp directly; PowerShell ExecutionPolicy is not involved.");
    QSettings().setValue(
        "videoSet/lastPlaylistUrl", videoSetPlaylistUrlEdit->text());
    updateVideoSetAssistant();
    videoSetDownloadProcess->start(executable, arguments);
}

std::optional<result_card::Model>
DriveManagerUI::currentCreateResultCard() const {
    const auto &view = videoSetWorkflow.view();
    result_card::CreateEvidence evidence;
    evidence.filePath = QString::fromStdString(view.source_filename);
    evidence.fileSizeBytes = view.source_size;
    evidence.profileName = QString::fromStdString(view.selected_profile);
    evidence.partCount = view.part_count;
    evidence.verifiedPartCount = view.local_verified_count;
    evidence.allPartsCreated =
        view.state == video_set_workflow::State::LocallyVerified;
    evidence.localVerificationPassed =
        view.part_count != 0 && view.local_verified_count == view.part_count;
    evidence.completedAt = videoSetCreateCompletedAt;
    evidence.appVersion = QString::fromLatin1(ms_version());
    return result_card::makeCreateModel(
        evidence, uiLanguage == QStringLiteral("tr")
            ? QStringLiteral("tr_TR") : QStringLiteral("en_US"));
}

std::optional<result_card::Model>
DriveManagerUI::currentRecoveryResultCard() const {
    const auto &view = videoSetWorkflow.view();
    const auto &operation = videoSetOperationProgress.view();
    const QFileInfo recovered(QString::fromStdString(view.final_output_path));
    const uint32_t expected = view.scan.expected_parts != 0
        ? view.scan.expected_parts
        : static_cast<uint32_t>(operation.part_count != 0
            ? operation.part_count : view.part_count);
    const uint32_t exact = view.scan.exact_parts != 0
        ? view.scan.exact_parts : expected;
    const bool returnedExact = expected != 0 && exact == expected &&
        view.scan.missing_parts.empty() && view.scan.corrupt_parts.empty() &&
        view.scan.conflict_count == 0;
    result_card::RecoveryEvidence evidence;
    evidence.status = view.state == video_set_workflow::State::RecoveredExact
        ? result_card::RecoveryStatus::RecoveredExact
        : result_card::RecoveryStatus::RecoveryFailed;
    evidence.recoveredFilePath = recovered.absoluteFilePath();
    evidence.fileSizeBytes = operation.file_size != 0
        ? operation.file_size : static_cast<quint64>(recovered.size());
    evidence.profileName = !videoSetRecoveredProfileName.isEmpty()
        ? videoSetRecoveredProfileName
        : !operation.profile_name.empty()
        ? QString::fromStdString(operation.profile_name)
        : QString::fromStdString(view.selected_profile);
    evidence.setId = !videoSetRecoveredSetId.isEmpty()
        ? videoSetRecoveredSetId
        : QString::fromStdString(view.set_id);
    evidence.partCount = expected;
    evidence.verifiedPartCount = exact;
    evidence.sourceKind = videoSetRecoveryFromYouTube
        ? result_card::SourceKind::YouTubePlaylist
        : result_card::SourceKind::Local;
    evidence.sha256 = videoSetFinalSha;
    evidence.returnedPartsExact = returnedExact;
    evidence.finalShaExact = view.final_sha_exact;
    evidence.completedAt = videoSetRecoveryCompletedAt;
    evidence.appVersion = QString::fromLatin1(ms_version());
    return result_card::makeRecoveryModel(
        evidence, uiLanguage == QStringLiteral("tr")
            ? QStringLiteral("tr_TR") : QStringLiteral("en_US"));
}

void DriveManagerUI::showCreateResultCard() {
    const auto model = currentCreateResultCard();
    if (!model) return;
    result_card::PreviewDialog dialog(*model, this);
    dialog.exec();
}

void DriveManagerUI::showRecoveryResultCard() {
    const auto model = currentRecoveryResultCard();
    if (!model) return;
    result_card::PreviewDialog dialog(*model, this);
    dialog.exec();
}

void DriveManagerUI::updateVideoSetArchivePreview() {
    if (!videoSetArchiveName || !videoSetArchiveRelic) return;
    const auto *item = videoSetRecentList->currentItem();
    videoSetArchiveName->setText(item ? item->data(Qt::UserRole + 2).toString()
                                    : tr("Create a Video Set"));
    videoSetArchiveName->setToolTip(videoSetArchiveName->text());
    videoSetArchiveMetadata->setText(item ? item->data(Qt::UserRole + 3).toString()
        : tr("Turn one file into one or more videos."));
    videoSetArchiveStatus->setText(item ? item->data(Qt::UserRole + 1).toString()
                                      : QString());
    videoSetArchiveStatus->setProperty("vsxState", item
        ? item->data(Qt::UserRole + 4).toString() : QStringLiteral("info"));
    videoSetArchiveStatus->setVisible(item != nullptr);
    videoSetArchiveStatus->style()->unpolish(videoSetArchiveStatus);
    videoSetArchiveStatus->style()->polish(videoSetArchiveStatus);
    videoSetArchiveRelic->setArchive(item ? item->data(Qt::UserRole).toString() : QString(),
                                   item ? item->data(Qt::UserRole + 5).toInt() : 0);
}

void DriveManagerUI::refreshRecentVideoSets() {
    if (!videoSetRecentList || !videoSetRecentFullList) return;
    videoSetRecentList->clear();
    videoSetRecentFullList->clear();
    QSettings settings;
    const bool recentEnabled = settings.value(
        "ui/rememberRecentSets", true).toBool();
    const auto paths = settings.value(
        "videoSet/recentManifests").toStringList();
    const auto friendlyStatus = [this](const std::string &status) {
        if (status == "Locally verified") return tr("Ready for YouTube");
        if (status == "Returned verified") return tr("Ready to recover");
        if (status == "Recovered exact") return tr("Recovered exactly");
        if (status == "Encoding") return tr("Creating videos");
        if (status == "Planned") return tr("Ready to create");
        if (status == "Incomplete") return tr("Needs attention");
        return translatedWorkflowText(status);
    };
    struct RecentPresentation {
        QString path;
        QString accessibleText;
        QString title;
        QString metadata;
        QString status;
        QString state;
        QString archiveMetadata;
        int partCount = 0;
    };
    QVector<RecentPresentation> recent;
    if (recentEnabled) for (const auto &path : paths) {
        const QFileInfo manifest(path);
        QString display;
        QString statusText;
        QString titleText;
        QString metadataText;
        QString archiveMetadata;
        int partCount = 0;
        const char *statusState = "info";
        if (!manifest.exists()) {
            statusText = tr("Location no longer exists");
            titleText = tr("Unavailable Video Set");
            metadataText = statusText;
            statusState = "warning";
            display = tr("Unavailable Video Set — %1").arg(statusText);
        } else {
            try {
                const auto plan = video_set::read_manifest(
#ifdef Q_OS_WIN
                    std::filesystem::path(path.toStdWString())
#else
                    std::filesystem::path(path.toStdString())
#endif
                );
                statusText = friendlyStatus(plan.aggregate_state);
                titleText = QString::fromStdString(plan.original_filename);
                metadataText = tr("%1 parts").arg(plan.parts.size());
                partCount = static_cast<int>(plan.parts.size());
                const QString profileId =
                    QString::fromStdString(plan.profile_name);
                const QString profileLabel =
                    profileId == QStringLiteral("high-capacity")
                        ? tr("High Capacity")
                        : profileId == QStringLiteral("resilient")
                        ? tr("Resilient") : profileId;
                archiveMetadata = QLocale().formattedDataSize(
                    static_cast<qint64>(plan.original_file_size)) +
                    QStringLiteral("  ·  ") + metadataText +
                    QStringLiteral("  ·  ") + profileLabel;
                statusState = plan.aggregate_state == "Recovered exact"
                    ? "success" : plan.aggregate_state == "Incomplete"
                    ? "warning" : "info";
                display = tr("%1\n%2  ·  %3 parts")
                    .arg(QString::fromStdString(plan.original_filename),
                         statusText)
                    .arg(plan.parts.size());
            } catch (const std::exception &) {
                statusText = tr("Manifest could not be read");
                titleText = tr("Unreadable Video Set");
                metadataText = statusText;
                statusState = "error";
                display = tr("Unreadable Video Set — %1").arg(statusText);
            }
        }
        const qint64 openedSeconds = settings.value(
            recent_opened_setting_key(path)).toLongLong();
        const QString openedText = openedSeconds > 0
            ? tr("Last opened: ") + QLocale().toString(
                QDateTime::fromSecsSinceEpoch(openedSeconds),
                QLocale::ShortFormat)
            : tr("Last opened: Not recorded");
        display += "\n" + openedText;
        const auto folder = manifest.dir().dirName();
        display += "\n" + folder;
        recent.push_back({path, display, titleText,
            folder + "  ·  " + metadataText + "  ·  " + openedText, statusText,
            QString::fromLatin1(statusState),
            archiveMetadata.isEmpty() ? statusText : archiveMetadata, partCount});
    }

    const auto populate = [this, &recent](QListWidget *list,
                                          const int maximum,
                                          const QString &prefix) {
        const int count = maximum < 0
            ? recent.size() : qMin(maximum, recent.size());
        for (int index = 0; index < count; ++index) {
            const auto &model = recent[index];
            auto *item = new QListWidgetItem(list);
            item->setData(Qt::UserRole, model.path);
            item->setData(Qt::UserRole + 1, model.status);
            item->setData(Qt::UserRole + 2, model.title);
            item->setData(Qt::UserRole + 3, model.archiveMetadata);
            item->setData(Qt::UserRole + 4, model.state);
            item->setData(Qt::UserRole + 5, model.partCount);
            item->setData(Qt::AccessibleTextRole, model.accessibleText);
            item->setToolTip(QDir::toNativeSeparators(model.path));
            auto *entry = new VidStoreXRecentEntry(
                model.title, model.metadata, model.status,
                model.state.toLatin1().constData());
            entry->setObjectName(QString("%1Entry%2").arg(prefix)
                .arg(index));
            entry->titleLabel()->setObjectName(
                QString("%1EntryTitle%2").arg(prefix).arg(index));
            entry->metadataLabel()->setObjectName(
                QString("%1EntryMetadata%2").arg(prefix).arg(index));
            entry->statusLabel()->setObjectName(
                QString("%1EntryStatus%2").arg(prefix).arg(index));
            entry->statusLabel()->setAccessibleName(
                tr("Status: %1").arg(model.status));
            list->setItemWidget(item, entry);
            entry->ensurePolished();
            for (auto *label : {entry->titleLabel(), entry->metadataLabel(),
                                entry->statusLabel()})
                label->ensurePolished();
            entry->layout()->invalidate();
            entry->layout()->activate();
            // The item border and bottom margin sit outside the embedded
            // widget. Match the Recent ::item box in applicationStyleSheet.
            constexpr int itemBorder = 1;
            constexpr int itemBottomMargin = 6;
            item->setSizeHint(entry->sizeHint() + QSize(
                2 * itemBorder, 2 * itemBorder + itemBottomMargin));
        }
    };
    populate(videoSetRecentList, 3, QStringLiteral("videoSetRecent"));
    populate(videoSetRecentFullList, -1,
             QStringLiteral("videoSetRecentFull"));

    const auto configure = [](QListWidget *list, QFrame *empty,
                              const QList<QPushButton *> &buttons) {
        const bool hasItems = list->count() != 0;
        list->setVisible(hasItems);
        empty->setVisible(!hasItems);
        for (auto *button : buttons) {
            button->setEnabled(hasItems);
            button->setVisible(hasItems);
        }
        if (hasItems) list->setCurrentRow(0);
        return hasItems;
    };
    const bool homeHasItems = configure(
        videoSetRecentList, videoSetRecentEmptyState,
        {videoSetRecentContinueButton, videoSetRecentOpenFolderButton,
         videoSetRecentRemoveButton});
    configure(videoSetRecentFullList, videoSetRecentFullEmptyState,
        {videoSetRecentFullContinueButton,
         videoSetRecentFullOpenFolderButton,
         videoSetRecentFullRemoveButton});
    if (homeHasItems) {
        int listHeight = 2 * videoSetRecentList->frameWidth();
        for (int row = 0; row < videoSetRecentList->count(); ++row)
            listHeight += videoSetRecentList->sizeHintForRow(row);
        videoSetRecentList->setFixedHeight(listHeight);
    } else {
        videoSetRecentList->setFixedHeight(0);
    }
    if (!recentEnabled) {
        videoSetRecentEmptyLabel->setText(tr(
            "Recent Video Sets are disabled in Settings."));
        videoSetRecentFullEmptyLabel->setText(tr(
            "Recent Video Sets are disabled in Settings."));
    } else if (recent.isEmpty()) {
        videoSetRecentEmptyLabel->setText(tr("No recent Video Sets yet."));
        videoSetRecentFullEmptyLabel->setText(tr(
            "No recent Video Sets yet.\nWhen you create or recover a Video Set, it will appear here."));
    }
    updateVideoSetArchivePreview();
    updateWorkflowScroll();
}

void DriveManagerUI::rememberRecentVideoSet(const QString &manifestPath) {
    if (manifestPath.isEmpty()) return;
    QSettings settings;
    if (!settings.value("ui/rememberRecentSets", true).toBool()) return;
    auto paths = settings.value("videoSet/recentManifests").toStringList();
    paths.removeAll(manifestPath);
    paths.prepend(manifestPath);
    while (paths.size() > 5) paths.removeLast();
    settings.setValue("videoSet/recentManifests", paths);
    settings.setValue(
        recent_opened_setting_key(manifestPath),
        QDateTime::currentSecsSinceEpoch());
    refreshRecentVideoSets();
}

void DriveManagerUI::openRecentVideoSet(const QString &manifestPath) {
    if (!QFileInfo::exists(manifestPath)) {
        videoSetWorkflow.fail(
            "This Video Set location no longer exists.",
            "Remove it from Recent Video Sets or locate the set manually.");
        updateVideoSetAssistant();
        return;
    }
    try {
        const auto plan = video_set::read_manifest(
#ifdef Q_OS_WIN
            std::filesystem::path(manifestPath.toStdWString())
#else
            std::filesystem::path(manifestPath.toStdString())
#endif
        );
        videoSetCurrentManifest = manifestPath;
        videoSetCurrentSetRoot = QFileInfo(manifestPath).absolutePath();
        videoSetWorkflow.resume_from_manifest(plan);
        const bool highCapacity = QString::fromStdString(
            plan.profile_name).contains("high", Qt::CaseInsensitive) ||
            QString::fromStdString(plan.config_id) ==
                QStringLiteral("538F2B009FAB");
        {
            const QSignalBlocker resilientBlocker(videoSetResilientRadio);
            const QSignalBlocker capacityBlocker(videoSetHighCapacityRadio);
            videoSetHighCapacityRadio->setChecked(highCapacity);
            videoSetResilientRadio->setChecked(!highCapacity);
        }
        updateProfileCardVisuals();
        {
            const QSignalBlocker blocker(videoSetAssistantInputEdit);
            videoSetAssistantInputEdit->setText(
                QString::fromStdString(plan.original_filename));
        }
        setPathText(videoSetAssistantRecoveryInputEdit, manifestPath);
        if (videoSetWorkflow.view().state ==
                video_set_workflow::State::AwaitingUpload)
            videoSetAssistantStack->setCurrentIndex(5);
        else if (videoSetWorkflow.view().state ==
                     video_set_workflow::State::RecoveredExact)
            videoSetAssistantStack->setCurrentIndex(9);
        else if (videoSetWorkflow.view().state ==
                     video_set_workflow::State::EncodingPaused)
            videoSetAssistantStack->setCurrentIndex(4);
        else
            videoSetAssistantStack->setCurrentIndex(7);
        rememberRecentVideoSet(manifestPath);
        updateVideoSetAssistant();
    } catch (const std::exception &error) {
        videoSetWorkflow.fail(
            "This Video Set manifest could not be opened.", error.what());
        updateVideoSetAssistant();
    }
}

bool DriveManagerUI::eventFilter(QObject *object, QEvent *event) {
    if (event->type() == QEvent::Resize && videoSetAssistantScrollArea &&
        object == videoSetAssistantScrollArea->viewport())
        updateWorkflowScroll();
    if (event->type() == QEvent::LayoutRequest && videoSetAssistantStack &&
        object == videoSetAssistantStack->currentWidget())
        updateWorkflowScroll();
    if (object == videoSetSourceDropLabel) {
        if (event->type() == QEvent::DragEnter) {
            auto *drag = static_cast<QDragEnterEvent *>(event);
            if (drag->mimeData()->hasUrls() &&
                drag->mimeData()->urls().size() == 1 &&
                QFileInfo(drag->mimeData()->urls().front().toLocalFile()).isFile()) {
                drag->acceptProposedAction();
                return true;
            }
        } else if (event->type() == QEvent::Drop) {
            auto *drop = static_cast<QDropEvent *>(event);
            const auto urls = drop->mimeData()->urls();
            if (urls.size() == 1) {
                setPathText(videoSetAssistantInputEdit,
                    urls.front().toLocalFile());
                drop->acceptProposedAction();
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(object, event);
}

void DriveManagerUI::updateResponsiveLayout(const QSize &viewport) {
    if (!centralWidget || viewport.isEmpty()) return;
    const auto mode = vidstorex_ui::responsiveModeForViewport(
        viewport.width(), viewport.height());
    const auto heightDensity = vidstorex_ui::heightDensityForViewport(
        viewport.width(), viewport.height());
    const bool shortHeight = heightDensity ==
        vidstorex_ui::HeightDensity::Short;
    const auto density = vidstorex_ui::densityMetrics(mode);
    const QString modeName = vidstorex_ui::responsiveModeName(mode);
    centralWidget->setProperty("densityMode", modeName);
    if (centralWidget->layout()) {
        centralWidget->layout()->setContentsMargins(0, 0, 0, 0);
        centralWidget->layout()->setSpacing(0);
    }

    const auto applyPage = [&](QWidget *page) {
        if (!page || !page->layout()) return;
        const bool technical = page->property("technicalPage").toBool();
        const bool workflow = page->property("workflowPage").toBool();
        const int maximum = technical ? 1680
            : workflow ? vidstorex_ui::Layout::WorkflowTaskMaxWidth
                       : density.pageMaxWidth;
        const int available = page->parentWidget() == videoSetAssistantStack
            ? videoSetWorkflowMain->width() : viewport.width();
        const int minimumSide = workflow
            ? (shortHeight ? vidstorex_ui::Spacing::Sm
                           : vidstorex_ui::Spacing::Md)
            : density.pageMargin;
        const int side = qMax(minimumSide, (available - maximum) / 2);
        const int left = workflow ? minimumSide : side;
        const int right = workflow
            ? qMax(minimumSide, available - maximum - left) : side;
        const int vertical = workflow
            ? (shortHeight ? vidstorex_ui::Spacing::Sm
                           : vidstorex_ui::Spacing::Md)
            : shortHeight ? density.compactCardPadding : density.pageMargin;
        page->layout()->setContentsMargins(left, vertical, right, vertical);
        page->layout()->setSpacing(shortHeight
            ? vidstorex_ui::Spacing::Sm : density.sectionGap);
        page->setProperty("densityMode", modeName);
        page->setProperty("heightDensity",
            shortHeight ? "short" : "regular");
    };

    if (videoSetPage && videoSetPage->layout()) {
        const int side = qMax(shortHeight ? vidstorex_ui::Spacing::Sm
                                         : vidstorex_ui::Spacing::Md,
            (videoSetPage->width() - density.workflowMaxWidth) / 2);
        videoSetPage->layout()->setContentsMargins(
            side, shortHeight ? vidstorex_ui::Spacing::Xs
                              : vidstorex_ui::Spacing::Sm,
            side, shortHeight ? vidstorex_ui::Spacing::Xs
                              : vidstorex_ui::Spacing::Sm);
        videoSetPage->layout()->setSpacing(
            shortHeight ? vidstorex_ui::Spacing::Xs
                        : vidstorex_ui::Spacing::Sm);
        videoSetPage->setProperty("densityMode", modeName);
    }
    for (auto *page : centralWidget->findChildren<QWidget *>())
        if (page->property("responsivePage").toBool()) applyPage(page);

    if (applicationHeader && applicationHeader->layout()) {
        applicationHeader->layout()->setContentsMargins(
            shortHeight ? vidstorex_ui::Spacing::Md : 16,
            vidstorex_ui::Spacing::Xs,
            shortHeight ? vidstorex_ui::Spacing::Md : 16,
            vidstorex_ui::Spacing::Xs);
        applicationHeader->layout()->setSpacing(vidstorex_ui::Spacing::Sm);
        applicationHeader->setProperty("densityMode", modeName);
        applicationHeader->setMaximumHeight(qMax(
            54, QFontMetrics(brandLabel->font()).height() + 20));
    }
    if (brandSubtitleLabel)
        brandSubtitleLabel->setVisible(viewport.width() >= 1500);
    if (auto *rail = applicationHeader
            ? applicationHeader->findChild<QWidget *>("brandSignalRail")
            : nullptr)
        rail->setVisible(viewport.width() >= 1100);

    const int fontControlHeight = qMax(
        density.controlHeight, QFontMetrics(font()).height() + 12);
    const int fontButtonHeight = qMax(
        density.buttonHeight, QFontMetrics(font()).height() + 14);
    for (auto *button : centralWidget->findChildren<QPushButton *>()) {
        const int semanticHeight = button->property("nav").toBool()
            ? qMax(density.navigationHeight, fontButtonHeight)
            : fontButtonHeight;
        button->setMinimumHeight(qMax(semanticHeight,
                                      button->sizeHint().height()));
    }
    for (auto *button : centralWidget->findChildren<QToolButton *>()) {
        const int semanticHeight = button->property("nav").toBool()
            ? qMax(density.navigationHeight, fontButtonHeight)
            : fontButtonHeight;
        button->setMinimumHeight(qMax(semanticHeight,
                                      button->sizeHint().height()));
    }
    for (auto *editor : centralWidget->findChildren<QLineEdit *>())
        editor->setMinimumHeight(fontControlHeight);
    for (auto *combo : centralWidget->findChildren<QComboBox *>())
        combo->setMinimumHeight(fontControlHeight);
    for (auto *spin : centralWidget->findChildren<QSpinBox *>())
        spin->setMinimumHeight(fontControlHeight);
    for (auto *spin : centralWidget->findChildren<QDoubleSpinBox *>())
        spin->setMinimumHeight(fontControlHeight);

    for (auto *table : centralWidget->findChildren<QTableWidget *>()) {
        if (table->property("responsiveTable").toBool() ||
            table == videoSetAssistantPlanTable || table == videoSetPlanTable)
            table->setMinimumHeight(density.tableMinHeight);
    }

    const QStringList paddedCards{
        "settingsCard", "settingsAboutCard", "onboardingCard",
        "videoSetRecentGroup",
        "videoSetRecentFullGroup", "videoSetActivityPanel",
        "experimentalYouTubeSyncSettingsCard"};
    for (const auto &name : paddedCards) {
        auto *card = centralWidget->findChild<QWidget *>(name);
        if (!card || !card->layout()) continue;
        const bool activity = name == QStringLiteral("videoSetActivityPanel");
        const int padding = activity
            ? vidstorex_ui::Spacing::Sm : density.cardPadding;
        card->layout()->setContentsMargins(
            padding, activity ? 6 : padding,
            padding, activity ? 6 : padding);
        card->layout()->setSpacing(activity ? 2 : density.formRowGap);
    }

    if (videoSetWizardActionBar) {
        if (videoSetWizardActionBar->layout())
            videoSetWizardActionBar->layout()->setContentsMargins(
                density.compactCardPadding, vidstorex_ui::Spacing::Sm,
                density.compactCardPadding, vidstorex_ui::Spacing::Sm);
        const int actionHeight = qMax(density.wizardActionHeight,
            videoSetWizardActionBar->minimumSizeHint().height());
        videoSetWizardActionBar->setMinimumHeight(actionHeight);
        videoSetWizardActionBar->setMaximumHeight(actionHeight + 14);
    }
    if (videoSetAssistantScrollArea)
        videoSetAssistantScrollArea->setMinimumHeight(
            shortHeight ? 120 : 160);
    if (videoSetStepIndicator) {
        videoSetStepIndicator->setProperty("densityMode", modeName);
        videoSetStepIndicator->setProperty("heightDensity",
            shortHeight ? "short" : "regular");
        videoSetStepIndicator->setMaximumHeight(shortHeight ? 40 : 44);
        videoSetStepIndicator->updateGeometry();
    }

    const auto updateBoxDirection = [&](const char *name,
                                         const int breakpoint) {
        auto *layout = videoSetPage
            ? videoSetPage->findChild<QBoxLayout *>(name) : nullptr;
        if (!layout) return;
        // Child geometry is still provisional during the first window resize.
        // Use the bounded task width so Home does not stay in its initial stack.
        const int availableWidth = qMin(viewport.width(),
            vidstorex_ui::Layout::WorkflowTaskMaxWidth) - 4 * density.pageMargin;
        layout->setDirection(availableWidth < breakpoint
            ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
        layout->setSpacing(density.sectionGap);
    };
    updateBoxDirection("videoSetHomeCollectionLayout", 1050);
    updateBoxDirection("videoSetProfileCardsLayout", 900);

    if (currentVideoSetPlanMatches())
        updateVideoSetPlanSummaryText();

    updateWorkflowScroll();
    if (videoSetActivityPanel && videoSetActivityPanel->isVisible())
        renderVideoSetActivity();
}

void DriveManagerUI::closeEvent(QCloseEvent *event) {
    const bool videoSetRunning = videoSetProcess &&
        videoSetProcess->state() != QProcess::NotRunning;
    const bool downloadRunning = videoSetDownloadProcess &&
        videoSetDownloadProcess->state() != QProcess::NotRunning;
    if (videoSetRunning || downloadRunning) {
        const auto answer = QMessageBox::question(
            this, "Video Set operation is running",
            "Stop the child operation safely and close? Completed verified "
            "parts and recovery state will be kept for Resume.",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            event->ignore();
            return;
        }
        QProcess *process = videoSetRunning
            ? videoSetProcess : videoSetDownloadProcess;
        process->terminate();
        if (!process->waitForFinished(3000)) process->kill();
    }
    QMainWindow::closeEvent(event);
}

void DriveManagerUI::changeEvent(QEvent *event) {
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange && centralWidget)
        retranslateUserInterface();
    if ((event->type() == QEvent::PaletteChange ||
         event->type() == QEvent::ApplicationPaletteChange) && centralWidget) {
        vidstorex_ui::applyTheme(centralWidget);
        applyNativeTitleBar(this);
        const QList<std::pair<QPushButton *, vidstorex_ui::NavigationSymbol>> icons{
            {homeNavigationButton, vidstorex_ui::NavigationSymbol::Home},
            {createNavigationButton, vidstorex_ui::NavigationSymbol::Create},
            {recoverNavigationButton, vidstorex_ui::NavigationSymbol::Recover},
            {recentNavigationButton, vidstorex_ui::NavigationSymbol::Recent},
            {settingsNavigationButton, vidstorex_ui::NavigationSymbol::Settings},
            {videoSetWelcomeRecoverButton, vidstorex_ui::NavigationSymbol::Recover}};
        for (const auto &[button, symbol] : icons)
            if (button) button->setIcon(vidstorex_ui::navigationIcon(symbol, palette()));
        if (settingsOutputBrowseButton)
            settingsOutputBrowseButton->setIcon(vidstorex_ui::navigationIcon(
                vidstorex_ui::NavigationSymbol::Folder, palette()));
        if (videoSetProgressOpenFolderButton)
            videoSetProgressOpenFolderButton->setIcon(vidstorex_ui::navigationIcon(
                vidstorex_ui::NavigationSymbol::Folder,
                vidstorex_ui::themeTokens(palette()).onAccent));
        if (videoSetSuccessIcon)
            videoSetSuccessIcon->setPixmap(vidstorex_ui::verifiedBadge(
                palette(), 36, qMax<qreal>(2.0, devicePixelRatioF())));
        for (auto *marker : videoSetEncodeStageMarkers)
            marker->setProperty("stageMarker", -1);
        renderVideoSetEncodeProgress();
    }
}

void DriveManagerUI::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
    applyNativeTitleBar(this);
}

void DriveManagerUI::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    updateResponsiveLayout(event->size());
    if (brandIntroOverlay) {
        brandIntroOverlay->setGeometry(rect());
        brandIntroOverlay->raise();
    }
}

void DriveManagerUI::setupMenuBar() {
    // Menu setup - using QMainWindow's built-in menuBar
    QMenu *fileMenu = menuBar()->addMenu("&File");
    fileMenu->setObjectName("fileMenu");
    auto *exitAction = fileMenu->addAction("E&xit", this, &QWidget::close);
    exitAction->setObjectName("exitAction");

    QMenu *toolsMenu = menuBar()->addMenu("&Tools");
    toolsMenu->setObjectName("toolsMenu");
    auto *clearAction = toolsMenu->addAction(
        "&Clear Logs", this, &DriveManagerUI::clearLogs);
    clearAction->setObjectName("clearLogsAction");

    QMenu *helpMenu = menuBar()->addMenu("&Help");
    helpMenu->setObjectName("helpMenu");
    gettingStartedAction = helpMenu->addAction(
        "Getting Started", this, &DriveManagerUI::showOnboarding);
    gettingStartedAction->setObjectName("gettingStartedAction");
    helpMenu->addSeparator();
    auto *aboutAction = helpMenu->addAction("&About", [this]() {
        mainTabs->setCurrentWidget(settingsPage);
        settingsLinkedInButton->setFocus(Qt::OtherFocusReason);
    });
    aboutAction->setObjectName("aboutAction");
}

void DriveManagerUI::setupStatusBar() {
    // Status bar setup - using QMainWindow's built-in statusBar
    permanentStatus = new QLabel("Ready");
    statusBar()->addPermanentWidget(permanentStatus);
    statusBar()->setVisible(false);
}

void DriveManagerUI::connectSignals() {
    connect(selectInputButton, &QPushButton::clicked, this, &DriveManagerUI::selectInputFile);
    connect(selectOutputButton, &QPushButton::clicked, this, &DriveManagerUI::selectOutputFile);
    connect(encodeButton, &QPushButton::clicked, this, &DriveManagerUI::startEncode);
    connect(decodeButton, &QPushButton::clicked, this, &DriveManagerUI::startDecode);

    connect(addFilesButton, &QPushButton::clicked, this, &DriveManagerUI::selectInputDirectory);
    connect(removeFilesButton, &QPushButton::clicked, this, &DriveManagerUI::removeSelectedFiles);
    connect(clearFilesButton, &QPushButton::clicked, this, &DriveManagerUI::clearFileList);
    connect(batchOutputButton, &QPushButton::clicked, this, &DriveManagerUI::selectOutputDirectory);
    connect(batchEncodeButton, &QPushButton::clicked, this, &DriveManagerUI::startBatchEncode);

    connect(clearLogsButton, &QPushButton::clicked, this, &DriveManagerUI::clearLogs);
    connect(passwordVisibilityButton, &QPushButton::clicked, this, &DriveManagerUI::togglePasswordVisibility);

    connect(streamEncodeButton, &QPushButton::clicked, this, &DriveManagerUI::startStreamEncode);
    connect(streamDecodeButton, &QPushButton::clicked, this, &DriveManagerUI::startStreamDecode);
    connect(platformCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DriveManagerUI::onPlatformChanged);
    connect(resolutionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DriveManagerUI::onResolutionChanged);
    connect(reliabilityProfileCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DriveManagerUI::onReliabilityProfileChanged);
    connect(encodingModeCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DriveManagerUI::onEncodingModeChanged);
    connect(inputFileEdit, &QLineEdit::textChanged,
            this, &DriveManagerUI::onPreflightInputChanged);
    connect(outputFileEdit, &QLineEdit::textChanged,
            this, &DriveManagerUI::onPreflightInputChanged);
    connect(encryptCheckBox, &QCheckBox::toggled,
            this, &DriveManagerUI::onPreflightInputChanged);
    connect(passwordEdit, &QLineEdit::editingFinished,
            this, &DriveManagerUI::onPreflightInputChanged);
    connect(repairPercentSpinBox,
            QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &DriveManagerUI::onCustomRepairChanged);
    connect(preflightDetailsButton, &QToolButton::toggled,
            this, [this](const bool checked) {
                preflightDetailsButton->setArrowType(
                    checked ? Qt::DownArrow : Qt::RightArrow);
                preflightDetailsButton->setText(
                    checked ? "Hide details" : "Show details");
                preflightDetailsWidget->setVisible(checked);
            });
    connect(lowDiskOverrideCheckBox, &QCheckBox::toggled,
            this, &DriveManagerUI::onLowDiskOverrideToggled);
}

void DriveManagerUI::togglePasswordVisibility() const {
    if (passwordEdit->echoMode() == QLineEdit::Password) {
        passwordEdit->setEchoMode(QLineEdit::Normal);
        passwordVisibilityButton->setText("Hide");
    } else {
        passwordEdit->setEchoMode(QLineEdit::Password);
        passwordVisibilityButton->setText("Show");
    }
}

void DriveManagerUI::selectInputFile() {
    const QString fileName = QFileDialog::getOpenFileName(this, "Select Input File",
                                                          QStandardPaths::writableLocation(
                                                              QStandardPaths::DocumentsLocation));
    if (!fileName.isEmpty()) {
        inputFileEdit->setText(fileName);
        logMessage("Selected input file: " + fileName);
    }
}

void DriveManagerUI::selectOutputFile() {
    const QString fileName = QFileDialog::getSaveFileName(this, "Select Output File",
                                                          QStandardPaths::writableLocation(
                                                              QStandardPaths::DocumentsLocation),
                                                          "Video Files (*.mkv *.mp4);;All Files (*)");
    if (!fileName.isEmpty()) {
        outputFileEdit->setText(fileName);
        logMessage("Selected output file: " + fileName);
    }
}

void DriveManagerUI::selectInputDirectory() {
    QStringList fileNames = QFileDialog::getOpenFileNames(this, "Select Files to Encode",
                                                          QStandardPaths::writableLocation(
                                                              QStandardPaths::DocumentsLocation));

    for (const QString &fileName: fileNames) {
        if (!fileName.isEmpty() && !fileListWidget->findItems(fileName, Qt::MatchExactly).count()) {
            fileListWidget->addItem(fileName);
        }
    }

    if (!fileNames.isEmpty()) {
        logMessage(QString("Added %1 files to batch list").arg(fileNames.size()));
        updateFileList();
    }
}

void DriveManagerUI::selectOutputDirectory() {
    const QString dirName = QFileDialog::getExistingDirectory(this, "Select Output Directory",
                                                              QStandardPaths::writableLocation(
                                                                  QStandardPaths::DocumentsLocation));
    if (!dirName.isEmpty()) {
        batchOutputDirEdit->setText(dirName);
        logMessage("Selected output directory: " + dirName);
    }
}

void DriveManagerUI::startEncode() {
    if (videoSetCheckBox && videoSetCheckBox->isChecked()) {
        videoSetWorkflow.choose_create();
        videoSetAssistantInputEdit->setText(inputFileEdit->text());
        const QFileInfo outputInfo(outputFileEdit->text());
        videoSetAssistantOutputEdit->setText(outputInfo.absolutePath());
        mainTabs->setCurrentWidget(videoSetPage);
        videoSetAssistantStack->setCurrentIndex(1);
        updateVideoSetAssistant();
        return;
    }
    if (isOperationRunning) {
        QMessageBox::warning(this, "Warning", "An operation is already in progress");
        return;
    }

    if (!validatePaths()) {
        return;
    }

    const bool encrypt = encryptCheckBox->isChecked();
    if (encrypt && passwordEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Password required when encrypting");
        return;
    }

    const auto fingerprint = currentPreflightFingerprint();
    if (!fingerprint) {
        requestPreflight();
        return;
    }

    const bool estimateTooOld =
        acceptedPreflightCompletedAt.isValid() &&
        acceptedPreflightCompletedAt.secsTo(
            QDateTime::currentDateTimeUtc()) > 300;
    GuiEncodeEligibility eligibility =
        preflightModel.eligibility(*fingerprint);
    if (estimateTooOld) {
        eligibility = GuiEncodeEligibility::RefreshRequired;
    }

    if (eligibility == GuiEncodeEligibility::RefreshRequired) {
        pendingEncodeAfterPreflight = true;
        statusLabel->setText(
            "Status: Preflight is being refreshed");
        permanentStatus->setText("Preflight is being refreshed");
        requestPreflight(estimateTooOld);
        return;
    }
    if (eligibility ==
        GuiEncodeEligibility::BlockedInsufficientDisk) {
        QMessageBox::warning(
            this, "Insufficient disk space",
            "Encoding is blocked because the required disk space is "
            "not available. Review the Preflight Estimate panel.");
        return;
    }
    if (eligibility == GuiEncodeEligibility::Blocked) {
        QMessageBox::warning(
            this, "Preflight not ready",
            "Encoding cannot start until preflight succeeds.");
        return;
    }
    if (eligibility == GuiEncodeEligibility::ConfirmDiskUnknown &&
        QMessageBox::warning(
            this, "Disk space could not be verified",
            "Available disk space could not be verified. Encoding may "
            "fail or fill the target disk. Continue anyway?",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    if (eligibility ==
            GuiEncodeEligibility::ConfirmOutputSizeUnavailable &&
        QMessageBox::warning(
            this, "Output-size estimate unavailable",
            "The FFV1 output-size probe was unavailable. Packet and "
            "frame counts are valid, but disk requirements cannot be "
            "predicted. Continue anyway?",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    if (!confirmOverwrite()) return;
    launchEncode();
}

void DriveManagerUI::launchEncode() {
    EncodingReliabilityOptions reliability;
    try {
        reliability = selectedReliabilityOptions();
    } catch (const std::exception &error) {
        QMessageBox::warning(
            this, "Invalid repair percentage",
            QString::fromUtf8(error.what()));
        return;
    }

    isOperationRunning = true;
    pendingEncodeAfterPreflight = false;
    currentOperation = "Encoding";
    encodeButton->setEnabled(false);
    decodeButton->setEnabled(false);
    const bool encrypt = encryptCheckBox->isChecked();

    workerThread = std::make_unique<WorkerThread>(WorkerThread::Encode,
                                                  inputFileEdit->text(), outputFileEdit->text(), encrypt,
                                                   passwordEdit->text(), QString(), 35000,
                                                   0, 0, 0,
                                                   reliability.repair_ratio,
                                                   acceptedPreflightEstimate,
                                                   preflightModel.lowDiskOverride(),
                                                   this);

    connect(workerThread.get(), &WorkerThread::progressUpdated,
            this, &DriveManagerUI::onProgressUpdated);
    connect(workerThread.get(), &WorkerThread::statusUpdated,
            this, &DriveManagerUI::onStatusUpdated);
    connect(workerThread.get(), &WorkerThread::operationCompleted,
            this, &DriveManagerUI::onOperationCompleted);
    connect(workerThread.get(), &WorkerThread::logMessage,
            this, &DriveManagerUI::onLogMessage);

    workerThread->start();
}

void DriveManagerUI::startDecode() {
    if (isOperationRunning) {
        QMessageBox::warning(this, "Warning", "An operation is already in progress");
        return;
    }

    if (!validatePaths()) {
        return;
    }

    isOperationRunning = true;
    currentOperation = "Decoding";
    encodeButton->setEnabled(false);
    decodeButton->setEnabled(false);

    workerThread = std::make_unique<WorkerThread>(WorkerThread::Decode,
                                                  inputFileEdit->text(), outputFileEdit->text(), false,
                                                   passwordEdit->text(), QString(), 35000,
                                                   0, 0, 0,
                                                   DEFAULT_REPAIR_RATIO,
                                                   std::nullopt, false, this);

    connect(workerThread.get(), &WorkerThread::progressUpdated,
            this, &DriveManagerUI::onProgressUpdated);
    connect(workerThread.get(), &WorkerThread::statusUpdated,
            this, &DriveManagerUI::onStatusUpdated);
    connect(workerThread.get(), &WorkerThread::operationCompleted,
            this, &DriveManagerUI::onOperationCompleted);
    connect(workerThread.get(), &WorkerThread::logMessage,
            this, &DriveManagerUI::onLogMessage);

    workerThread->start();
}

void DriveManagerUI::startBatchEncode() {
    if (isOperationRunning) {
        QMessageBox::warning(this, "Warning", "An operation is already in progress");
        return;
    }

    if (fileListWidget->count() == 0) {
        QMessageBox::warning(this, "Warning", "No files in batch list");
        return;
    }

    if (batchOutputDirEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please select an output directory");
        return;
    }

    logMessage("Batch encoding not yet implemented - processing first file only");

    if (const QListWidgetItem *firstItem = fileListWidget->item(0)) {
        const QString inputPath = firstItem->text();
        const QFileInfo fileInfo(inputPath);
        const QString outputPath = batchOutputDirEdit->text() + "/" + fileInfo.baseName() + ".mkv";

        inputFileEdit->setText(inputPath);
        outputFileEdit->setText(outputPath);

        startEncode();
    }
}

void DriveManagerUI::onPlatformChanged(const int index) const {
    const QString baseUrl = platformCombo->itemData(index).toString();
    streamUrlEdit->setText(baseUrl);
    streamUrlEdit->setReadOnly(index != 2);
}

void DriveManagerUI::onResolutionChanged(const int index) const {
    if (const QSize res = resolutionCombo->itemData(index).toSize(); res.height() <= 1080)
        bitrateSpinBox->setValue(8000); // adaptive bitrate
    else if (res.height() <= 1440)
        bitrateSpinBox->setValue(16000);
    else
        bitrateSpinBox->setValue(35000);
}

void DriveManagerUI::onReliabilityProfileChanged(const int index) {
    const int profile_id =
        reliabilityProfileCombo->itemData(index).toInt();
    const bool fastLocal =
        encodingModeCombo->currentData().toInt() ==
        MS_ENCODING_MODE_FAST_LOCAL;
    const bool custom = profile_id < 0 && !fastLocal;
    repairPercentSpinBox->setEnabled(custom);
    if (!custom) {
        repairPercentSpinBox->setValue(
            reliability_profile_definition(
                reliability_profile_from_id(profile_id))
                .repair_percentage);
    }
    if (!fastLocal && profile_id ==
            static_cast<int>(ReliabilityProfile::HighCapacity)) {
        reliabilityHelpLabel->setText(
            "4x4 one-bit geometry with 5% repair. Provides approximately "
            "4x the useful capacity of the Resilient geometry and passed "
            "a six-case real YouTube stress validation. Geometry: 4x4; "
            "modulation: 1-bit; signal: 1.0; validation: 6/6 exact; "
            "intended use: shorter videos / higher capacity. Resilient "
            "remains the safest default.");
    } else if (!fastLocal) {
        reliabilityHelpLabel->setText(
            "Higher repair improves damage tolerance, but increases "
            "frames, time, and output size. Resilient remains the safest "
            "default profile.");
    }
    onPreflightInputChanged();
}

void DriveManagerUI::onEncodingModeChanged(const int) {
    const bool fastLocal =
        encodingModeCombo->currentData().toInt() ==
        MS_ENCODING_MODE_FAST_LOCAL;
    reliabilityProfileCombo->setEnabled(!fastLocal);
    repairPercentSpinBox->setEnabled(
        !fastLocal && isCustomReliabilityProfile());
    if (fastLocal) {
        reliabilityHelpLabel->setText(
            "Not applicable in Fast Local Mode. No repair/FEC packets "
            "are generated.");
    }
    encodingModeHelpLabel->setText(
        fastLocal
            ? "Fast Local is optimized for lossless local storage and "
              "requires an .mkv output. Re-encoding or uploading the "
              "video to lossy platforms may destroy the data."
            : "Resilient / Platform produces larger output, but is more "
              "tolerant of re-encoding and supports reliability/FEC "
              "profiles.");
    if (fastLocal) {
        onPreflightInputChanged();
    } else {
        onReliabilityProfileChanged(
            reliabilityProfileCombo->currentIndex());
    }
}

void DriveManagerUI::onPreflightInputChanged() {
    if (shuttingDown) return;
    if (preflightDebounceTimer) preflightDebounceTimer->stop();
    pendingEncodeAfterPreflight = false;
    requestPreflight();
}

void DriveManagerUI::onCustomRepairChanged() {
    if (shuttingDown ||
        encodingModeCombo->currentData().toInt() ==
            MS_ENCODING_MODE_FAST_LOCAL ||
        !isCustomReliabilityProfile()) {
        return;
    }

    pendingEncodeAfterPreflight = false;
    pendingPreflightJob.reset();
    acceptedPreflightEstimate.reset();
    acceptedPreflightCompletedAt = {};
    preflightModel.waitFor(GuiPreflightStatus::InputChanged);
    clearPreflightValues();
    updatePreflightPanel();
    preflightDebounceTimer->start();
}

void DriveManagerUI::runDebouncedPreflight() {
    requestPreflight();
}

std::optional<GuiPreflightFingerprint>
DriveManagerUI::currentPreflightFingerprint(
    GuiPreflightStatus *waitingStatus) const {
    if (inputFileEdit->text().trimmed().isEmpty()) {
        if (waitingStatus) {
            *waitingStatus = GuiPreflightStatus::WaitingForInput;
        }
        return std::nullopt;
    }
    if (outputFileEdit->text().trimmed().isEmpty()) {
        if (waitingStatus) {
            *waitingStatus =
                GuiPreflightStatus::WaitingForOutputPath;
        }
        return std::nullopt;
    }
    if (encryptCheckBox->isChecked() &&
        passwordEdit->text().isEmpty()) {
        if (waitingStatus) {
            *waitingStatus =
                GuiPreflightStatus::WaitingForValidSettings;
        }
        return std::nullopt;
    }

    const QFileInfo inputInfo(inputFileEdit->text());
    const QFileInfo outputInfo(outputFileEdit->text());
    const QString canonicalInput = inputInfo.canonicalFilePath();
    const QString normalizedInput =
        QDir::cleanPath(canonicalInput.isEmpty()
                            ? inputInfo.absoluteFilePath()
                            : canonicalInput);
    const QString normalizedOutput =
        QDir::cleanPath(outputInfo.absoluteFilePath());

    GuiPreflightFingerprint fingerprint;
    fingerprint.normalized_input_path =
        normalizedInput.toStdString();
    fingerprint.input_size =
        inputInfo.exists() && inputInfo.isFile()
            ? static_cast<uint64_t>(inputInfo.size())
            : 0;
    fingerprint.input_last_write_time =
        inputInfo.exists()
            ? inputInfo.lastModified().toMSecsSinceEpoch()
            : 0;
    fingerprint.normalized_output_path =
        normalizedOutput.toStdString();
    fingerprint.reliability_profile =
        encodingModeCombo->currentData().toInt() ==
                MS_ENCODING_MODE_FAST_LOCAL
            ? -1
            : reliabilityProfileCombo->currentData().toInt();
    fingerprint.repair_ratio =
        encodingModeCombo->currentData().toInt() ==
                MS_ENCODING_MODE_FAST_LOCAL
            ? 0.0
            : selectedReliabilityOptions().repair_ratio;
    fingerprint.encrypted = encryptCheckBox->isChecked();
    fingerprint.encoding_mode = selectedEncodingMode();
    return fingerprint;
}

void DriveManagerUI::requestPreflight(const bool force) {
    if (shuttingDown) return;

    GuiPreflightStatus waiting =
        GuiPreflightStatus::WaitingForValidSettings;
    std::optional<GuiPreflightFingerprint> fingerprint;
    try {
        fingerprint = currentPreflightFingerprint(&waiting);
    } catch (const std::exception &) {
        waiting = GuiPreflightStatus::WaitingForValidSettings;
    }
    if (!fingerprint) {
        pendingPreflightJob.reset();
        acceptedPreflightEstimate.reset();
        acceptedPreflightCompletedAt = {};
        preflightModel.waitFor(waiting);
        clearPreflightValues();
        updatePreflightPanel();
        return;
    }

    const auto generation = preflightModel.request(
        *fingerprint, force);
    if (!generation) {
        updateEncodeEligibility();
        return;
    }

    acceptedPreflightEstimate.reset();
    acceptedPreflightCompletedAt = {};
    GuiPreflightJob job;
    job.generation = *generation;
    job.fingerprint = *fingerprint;
    job.inputPath = inputFileEdit->text();
    job.outputPath = outputFileEdit->text();
    job.encrypted = encryptCheckBox->isChecked();
    job.password = passwordEdit->text();
    job.repairRatio = fingerprint->repair_ratio;
    job.encodingMode = static_cast<ms_encoding_mode_t>(
        fingerprint->encoding_mode);
    clearPreflightValues();
    updatePreflightPanel();

    if (preflightThread && preflightThread->isRunning()) {
        pendingPreflightJob = std::move(job);
        return;
    }
    startPreflightJob(job);
}

void DriveManagerUI::startPreflightJob(
    const GuiPreflightJob &job) {
    if (shuttingDown) return;
    preflightThread = new PreflightEstimateThread(job, this);
    connect(preflightThread,
            &PreflightEstimateThread::phaseChanged,
            this,
            [this](const uint64_t generation,
                   const QString &phase) {
                if (generation != preflightModel.generation() ||
                    shuttingDown) {
                    return;
                }
                statusLabel->setText("Status: " + phase);
                permanentStatus->setText(phase);
                preflightStatusValue->setToolTip(phase);
            });
    connect(preflightThread, &QThread::finished, this,
            [this, thread = preflightThread]() {
                onPreflightFinished(thread);
            });
    preflightThread->start();
}

GuiPreflightSnapshot DriveManagerUI::currentSnapshot() const {
    GuiPreflightSnapshot snapshot;
    if (!acceptedPreflightEstimate) return snapshot;
    const auto &estimate = *acceptedPreflightEstimate;
    snapshot.output_size_estimate_available =
        estimate.output_size_estimate_available != 0;
    snapshot.disk_space_known = estimate.disk_space_known != 0;
    snapshot.disk_space_sufficient =
        estimate.disk_space_sufficient;
    snapshot.can_start_encoding =
        estimate.can_start_encoding != 0;
    snapshot.low_disk_override_permitted =
        estimate.low_disk_override_permitted != 0;
    snapshot.warning =
        QString::fromUtf8(estimate.warning).toStdString();
    snapshot.error =
        QString::fromUtf8(estimate.error).toStdString();
    return snapshot;
}

void DriveManagerUI::onPreflightFinished(
    PreflightEstimateThread *thread) {
    if (!thread) return;
    const GuiPreflightJob job = thread->job();
    const ms_status_t status = thread->resultStatus();
    const ms_encoding_estimate_t estimate = thread->estimate();

    bool accepted = false;
    if (!shuttingDown) {
        if (status == MS_OK) {
            acceptedPreflightEstimate = estimate;
            accepted = preflightModel.accept(
                job.generation, job.fingerprint,
                currentSnapshot());
            if (!accepted) acceptedPreflightEstimate.reset();
        } else {
            accepted = preflightModel.fail(
                job.generation, job.fingerprint);
        }
    }

    if (accepted) {
        acceptedPreflightCompletedAt =
            QDateTime::currentDateTimeUtc();
        preflightStatusValue->setToolTip(
            status == MS_OK
                ? QString::fromUtf8(estimate.warning)
                : QString::fromUtf8(ms_status_string(status)));
        if (status == MS_OK) {
            logPreflightEstimate();
        } else {
            logMessage(
                QString("Preflight estimate failed: %1")
                    .arg(ms_status_string(status)));
        }
        const QString completedStatus =
            QString::fromLatin1(gui_preflight_status_text(
                preflightModel.status()));
        statusLabel->setText(
            "Status: Preflight " + completedStatus);
        permanentStatus->setText(
            "Preflight " + completedStatus);
    }

    const bool wasCurrentThread = preflightThread == thread;
    thread->deleteLater();
    if (wasCurrentThread) preflightThread = nullptr;
    updatePreflightPanel();

    if (wasCurrentThread && pendingPreflightJob) {
        const GuiPreflightJob pending = *pendingPreflightJob;
        pendingPreflightJob.reset();
        startPreflightJob(pending);
        return;
    }

    if (accepted && pendingEncodeAfterPreflight &&
        preflightModel.status() !=
            GuiPreflightStatus::EstimateFailed) {
        pendingEncodeAfterPreflight = false;
        QTimer::singleShot(0, this, &DriveManagerUI::startEncode);
    } else if (accepted &&
               preflightModel.status() ==
                   GuiPreflightStatus::EstimateFailed) {
        pendingEncodeAfterPreflight = false;
    }
}

void DriveManagerUI::clearPreflightValues() {
    const QList<QLabel *> values{
        preflightInputSizeValue,
        preflightReliabilityValue,
        preflightRepairValue,
        preflightLikelyOutputValue,
        preflightRangeValue,
        preflightAvailableDiskValue,
        preflightRequiredDiskValue,
        preflightMissingDiskValue,
        preflightSourcePacketsValue,
        preflightRepairPacketsValue,
        preflightTotalPacketsValue,
        preflightFramesValue,
        preflightVideoDurationValue,
        preflightSafetyMarginValue,
        preflightProbeFramesValue,
        preflightProbeDurationValue,
        preflightMethodValue,
        preflightHeaderValue,
        preflightFrameCapacityValue,
    };
    for (QLabel *label : values) label->setText("-");
}

void DriveManagerUI::updatePreflightPanel() {
    const GuiPreflightStatus status = preflightModel.status();
    preflightStatusValue->setText(
        QString::fromLatin1(gui_preflight_status_text(status)));
    const bool estimating =
        status == GuiPreflightStatus::Estimating ||
        status == GuiPreflightStatus::InputChanged;
    preflightProgress->setVisible(estimating);
    preflightProgress->setRange(0, estimating ? 0 : 100);

    QStyle::StandardPixmap icon = QStyle::SP_MessageBoxInformation;
    if (status == GuiPreflightStatus::InsufficientDiskSpace ||
        status == GuiPreflightStatus::EstimateFailed) {
        icon = QStyle::SP_MessageBoxCritical;
    } else if (
        status == GuiPreflightStatus::DiskSpaceUnknown ||
        status ==
            GuiPreflightStatus::OutputSizeEstimateUnavailable ||
        status == GuiPreflightStatus::WaitingForValidSettings) {
        icon = QStyle::SP_MessageBoxWarning;
    } else if (status == GuiPreflightStatus::Ready) {
        icon = QStyle::SP_DialogApplyButton;
    }
    preflightStatusIcon->setPixmap(
        style()->standardIcon(icon).pixmap(18, 18));

    if (acceptedPreflightEstimate) {
        const auto &e = *acceptedPreflightEstimate;
        preflightInputSizeValue->setText(
            format_bytes(e.input_size_bytes));
        const bool fastLocal =
            e.encoding_mode == MS_ENCODING_MODE_FAST_LOCAL;
        preflightReliabilityValue->setText(
            fastLocal ? "Not applicable"
                      : reliabilityProfileCombo->currentText());
        preflightRepairValue->setText(
            fastLocal ? "Not applicable"
                      : QString("%1%").arg(
                            e.repair_percentage, 0, 'f', 2));
        preflightSourcePacketsValue->setText(
            fastLocal ? "Not applicable"
                      : format_count(e.source_packet_count));
        preflightRepairPacketsValue->setText(
            fastLocal ? "Not applicable"
                      : format_count(e.repair_packet_count));
        preflightTotalPacketsValue->setText(
            fastLocal ? "Not applicable"
                      : format_count(e.total_packet_count));
        preflightFramesValue->setText(
            format_count(e.estimated_frame_count));
        preflightVideoDurationValue->setText(
            QString("%1 s").arg(
                e.estimated_video_duration_seconds, 0, 'f', 2));
        preflightLikelyOutputValue->setText(
            e.output_size_estimate_available
                ? format_bytes(e.estimated_output_bytes)
                : "Unavailable");
        preflightRangeValue->setText(
            e.output_size_estimate_available
                ? QString("%1 - %2")
                      .arg(format_bytes(e.estimated_output_min_bytes),
                           format_bytes(e.estimated_output_max_bytes))
                : "Unavailable");
        preflightAvailableDiskValue->setText(
            e.disk_space_known
                ? format_bytes(e.available_disk_bytes)
                : "Unknown");
        preflightRequiredDiskValue->setText(
            e.required_disk_space_known
                ? format_bytes(e.required_disk_bytes)
                : "Unknown");
        preflightSafetyMarginValue->setText(
            e.required_disk_space_known
                ? format_bytes(e.safety_margin_bytes)
                : "Unknown");
        if (e.disk_space_known &&
            e.required_disk_space_known &&
            e.available_disk_bytes < e.required_disk_bytes) {
            preflightMissingDiskValue->setText(
                format_bytes(
                    e.required_disk_bytes -
                    e.available_disk_bytes));
        } else {
            preflightMissingDiskValue->setText("None");
        }
        preflightProbeFramesValue->setText(
            format_count(e.probe_frame_count));
        preflightProbeDurationValue->setText(
            QString("%1 s").arg(
                e.probe_duration_seconds, 0, 'f', 3));
        preflightMethodValue->setText(
            QString::fromUtf8(e.estimation_method));
        preflightHeaderValue->setText(
            fastLocal ? format_bytes(e.header_bytes) : "Not applicable");
        preflightFrameCapacityValue->setText(
            fastLocal
                ? format_bytes(e.frame_payload_capacity)
                : "Not applicable");
    }

    const bool lowDisk =
        status == GuiPreflightStatus::InsufficientDiskSpace;
    {
        const QSignalBlocker blocker(lowDiskOverrideCheckBox);
        lowDiskOverrideCheckBox->setVisible(lowDisk);
        lowDiskOverrideCheckBox->setEnabled(lowDisk);
        lowDiskOverrideCheckBox->setChecked(
            lowDisk && preflightModel.lowDiskOverride());
    }
    updateEncodeEligibility();
}

void DriveManagerUI::updateEncodeEligibility() {
    if (isOperationRunning) {
        encodeButton->setEnabled(false);
        return;
    }
    const auto fingerprint = currentPreflightFingerprint();
    if (!fingerprint) {
        encodeButton->setEnabled(false);
        return;
    }
    const auto eligibility =
        preflightModel.eligibility(*fingerprint);
    encodeButton->setEnabled(
        eligibility == GuiEncodeEligibility::Ready ||
        eligibility == GuiEncodeEligibility::ConfirmDiskUnknown ||
        eligibility ==
            GuiEncodeEligibility::ConfirmOutputSizeUnavailable);
}

void DriveManagerUI::onLowDiskOverrideToggled(
    const bool checked) {
    if (!checked) {
        (void)preflightModel.setLowDiskOverride(false);
        updateEncodeEligibility();
        return;
    }
    const auto answer = QMessageBox::warning(
        this, "Proceed despite insufficient disk space",
        "The target disk does not have the required free space. "
        "Continuing may fail and may fill the disk. This override "
        "applies only to the disk-space blocker. Continue?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes ||
        !preflightModel.setLowDiskOverride(true)) {
        const QSignalBlocker blocker(lowDiskOverrideCheckBox);
        lowDiskOverrideCheckBox->setChecked(false);
    }
    updateEncodeEligibility();
}

bool DriveManagerUI::confirmOverwrite() const {
    if (!QFileInfo::exists(outputFileEdit->text())) return true;
    return QMessageBox::warning(
               const_cast<DriveManagerUI *>(this),
               "Overwrite existing output?",
               "The selected output already exists. It will only be "
               "replaced after encoding completes successfully. "
               "Continue?",
               QMessageBox::Yes | QMessageBox::No,
               QMessageBox::No) == QMessageBox::Yes;
}

void DriveManagerUI::logPreflightEstimate() const {
    if (!acceptedPreflightEstimate) return;
    const auto &e = *acceptedPreflightEstimate;
    QStringList lines;
    lines << "Preflight estimate:"
          << QString("  Input: %1")
                 .arg(format_bytes(e.input_size_bytes))
          << QString("  Mode: %1")
                 .arg(e.encoding_mode == MS_ENCODING_MODE_FAST_LOCAL
                          ? "Fast Local"
                          : e.encoding_mode ==
                                MS_ENCODING_MODE_HIGH_CAPACITY
                          ? "High Capacity"
                          : "Resilient / Platform")
          << QString("  Frames: %1")
                 .arg(format_count(e.estimated_frame_count))
          << QString("  Video duration: %1 s")
                 .arg(e.estimated_video_duration_seconds, 0, 'f', 2);
    if (e.encoding_mode == MS_ENCODING_MODE_FAST_LOCAL) {
        lines << QString("  Header: %1")
                     .arg(format_bytes(e.header_bytes))
              << QString("  Frame payload capacity: %1")
                     .arg(format_bytes(e.frame_payload_capacity));
    } else {
        lines << QString("  Reliability: %1 (%2%)")
                     .arg(reliabilityProfileCombo->currentText())
                     .arg(e.repair_percentage, 0, 'f', 2)
              << QString("  Packets: %1 source + %2 repair")
                     .arg(format_count(e.source_packet_count),
                          format_count(e.repair_packet_count));
        if (e.encoding_mode == MS_ENCODING_MODE_HIGH_CAPACITY) {
            lines << "  Geometry: 4x4"
                  << "  Modulation: 1-bit"
                  << "  Signal: 1.0"
                  << QString("  Config ID: %1")
                         .arg(QString::fromStdString(
                             reliability_profile_config_id(
                                 ReliabilityProfile::HighCapacity)))
                  << "  Validation: Real YouTube tested, 6/6 exact"
                  << "  Useful capacity: approximately 4x the "
                     "same-resolution Resilient geometry"
                  << "  Actual encoded file size may vary.";
        }
    }
    if (e.output_size_estimate_available) {
        lines << QString("  Estimated output: %1")
                     .arg(format_bytes(e.estimated_output_bytes))
              << QString("  Expected range: %1 - %2")
                     .arg(format_bytes(e.estimated_output_min_bytes),
                          format_bytes(e.estimated_output_max_bytes));
    } else {
        lines << "  Estimated output: unavailable";
    }
    lines << QString("  Available disk: %1")
                 .arg(e.disk_space_known
                          ? format_bytes(e.available_disk_bytes)
                          : "unknown")
          << QString("  Required disk: %1")
                 .arg(e.required_disk_space_known
                          ? format_bytes(e.required_disk_bytes)
                          : "unknown")
          << QString("  Probe: %1 frames in %2 s")
                 .arg(format_count(e.probe_frame_count))
                 .arg(e.probe_duration_seconds, 0, 'f', 3)
          << QString("  Status: %1")
                 .arg(gui_preflight_status_text(
                     preflightModel.status()));
    logMessage(lines.join('\n'));
}

void DriveManagerUI::startStreamEncode() {
    if (isOperationRunning) {
        QMessageBox::warning(this, "Warning", "An operation is already in progress");
        return;
    }

    if (inputFileEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please select an input file");
        return;
    }

    if (!QFile::exists(inputFileEdit->text())) {
        QMessageBox::warning(this, "Warning", "Input file does not exist");
        return;
    }

    if (streamKeyEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please enter your stream key");
        return;
    }

    const QString fullUrl = streamUrlEdit->text() + streamKeyEdit->text();

    const bool encrypt = encryptCheckBox->isChecked();
    if (encrypt && passwordEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Password required when encrypting");
        return;
    }

    if (selectedReliabilityProfile() ==
            ReliabilityProfile::HighCapacity) {
        QMessageBox::warning(
            this, "High Capacity file profile",
            "High Capacity is currently available for file encode. "
            "Streaming keeps its existing geometry; select Resilient, "
            "Balanced, Durable, or Custom for stream encode.");
        return;
    }

    EncodingReliabilityOptions reliability;
    try {
        reliability = selectedReliabilityOptions();
        const QSize estimate_res =
            resolutionCombo->currentData().toSize();
        const auto layout = compute_frame_layout(
            estimate_res.width(), estimate_res.height());
        const uint64_t packets_per_frame =
            static_cast<uint64_t>(layout.bytes_per_frame) / PACKET_SIZE;
        const auto estimate = estimate_encoding_reliability(
            static_cast<uint64_t>(QFileInfo(inputFileEdit->text()).size()),
            encrypt, reliability, packets_per_frame,
            static_cast<uint32_t>(fpsSpinBox->value()));
        logReliabilityEstimate(estimate, reliability);
    } catch (const std::exception &error) {
        QMessageBox::warning(
            this, "Invalid repair percentage",
            QString::fromUtf8(error.what()));
        return;
    }

    isOperationRunning = true;
    currentOperation = "Stream Encoding";
    encodeButton->setEnabled(false);
    decodeButton->setEnabled(false);
    streamEncodeButton->setEnabled(false);
    streamDecodeButton->setEnabled(false);

    const QSize res = resolutionCombo->currentData().toSize();
    workerThread = std::make_unique<WorkerThread>(WorkerThread::StreamEncode,
                                                  inputFileEdit->text(), QString(), encrypt,
                                                  passwordEdit->text(), fullUrl,
                                                  bitrateSpinBox->value(),
                                                   res.width(), res.height(),
                                                   fpsSpinBox->value(),
                                                   reliability.repair_ratio,
                                                   std::nullopt, false, this);

    connect(workerThread.get(), &WorkerThread::progressUpdated,
            this, &DriveManagerUI::onProgressUpdated);
    connect(workerThread.get(), &WorkerThread::statusUpdated,
            this, &DriveManagerUI::onStatusUpdated);
    connect(workerThread.get(), &WorkerThread::operationCompleted,
            this, &DriveManagerUI::onOperationCompleted);
    connect(workerThread.get(), &WorkerThread::logMessage,
            this, &DriveManagerUI::onLogMessage);

    workerThread->start();
}

void DriveManagerUI::startStreamDecode() {
    if (isOperationRunning) {
        QMessageBox::warning(this, "Warning", "An operation is already in progress");
        return;
    }

    if (outputFileEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please select an output file");
        return;
    }

    QString decodeUrl;
    if (!streamKeyEdit->text().isEmpty()) {
        decodeUrl = streamUrlEdit->text() + streamKeyEdit->text();
    } else if (!streamUrlEdit->text().isEmpty()) {
        decodeUrl = streamUrlEdit->text();
    } else {
        QMessageBox::warning(this, "Warning", "Please enter a stream URL to decode from");
        return;
    }

    isOperationRunning = true;
    currentOperation = "Stream Decoding";
    encodeButton->setEnabled(false);
    decodeButton->setEnabled(false);
    streamEncodeButton->setEnabled(false);
    streamDecodeButton->setEnabled(false);

    workerThread = std::make_unique<WorkerThread>(WorkerThread::StreamDecode,
                                                  QString(), outputFileEdit->text(), false,
                                                   passwordEdit->text(), decodeUrl,
                                                   0, 0, 0, 0,
                                                   DEFAULT_REPAIR_RATIO,
                                                   std::nullopt, false, this);

    connect(workerThread.get(), &WorkerThread::progressUpdated,
            this, &DriveManagerUI::onProgressUpdated);
    connect(workerThread.get(), &WorkerThread::statusUpdated,
            this, &DriveManagerUI::onStatusUpdated);
    connect(workerThread.get(), &WorkerThread::operationCompleted,
            this, &DriveManagerUI::onOperationCompleted);
    connect(workerThread.get(), &WorkerThread::logMessage,
            this, &DriveManagerUI::onLogMessage);

    workerThread->start();
}

void DriveManagerUI::clearLogs() const {
    logTextEdit->clear();
    logMessage("Logs cleared");
}

void DriveManagerUI::removeSelectedFiles() const {
    for (const QList<QListWidgetItem *> selectedItems = fileListWidget->selectedItems(); const QListWidgetItem *item:
         selectedItems) {
        delete fileListWidget->takeItem(fileListWidget->row(item));
    }
    updateFileList();
}

void DriveManagerUI::clearFileList() const {
    fileListWidget->clear();
    updateFileList();
}

void DriveManagerUI::updateFileList() const {
    permanentStatus->setText(QString("Files in queue: %1").arg(fileListWidget->count()));
}

void DriveManagerUI::onOperationCompleted(
    const bool success, const QString &message, const int status) {
    isOperationRunning = false;
    decodeButton->setEnabled(true);
    streamEncodeButton->setEnabled(true);
    streamDecodeButton->setEnabled(true);

    if (success) {
        logMessage("✓ " + message);
        QMessageBox::information(this, "Success", message);
        passwordEdit->clear();
    } else {
        logMessage("✗ " + message);
        QMessageBox::critical(this, "Error", message);
    }

    resetProgress();
    if (workerThread && workerThread->isRunning()) {
        workerThread->wait();
    }
    workerThread.reset();
    updateEncodeEligibility();

    if (status == MS_ERR_PREFLIGHT_STALE) {
        logMessage(
            "Preflight metadata became stale; refreshing estimate.");
        requestPreflight(true);
    }
}

void DriveManagerUI::onProgressUpdated(const int percentage) const {
    progressBar->setValue(percentage);
    progressLabel->setText(QString("%1% - %2").arg(percentage).arg(currentOperation));
}

void DriveManagerUI::onStatusUpdated(const QString &status) const {
    statusLabel->setText("Status: " + status);
    permanentStatus->setText(status);
}

void DriveManagerUI::onLogMessage(const QString &message) const {
    logMessage(message);
}

void DriveManagerUI::startTestLabProcess(
    const QStringList &arguments) {
    if (testLabProcess &&
        testLabProcess->state() != QProcess::NotRunning) {
        QMessageBox::information(
            this, "YouTube Test Lab",
            "A Test Lab operation is already running.");
        return;
    }
    if (!testLabProcess) {
        testLabProcess = new QProcess(this);
        testLabProcess->setProcessChannelMode(
            QProcess::MergedChannels);
        connect(testLabProcess, &QProcess::readyReadStandardOutput,
                this, [this] {
            testLabOutputBuffer += QString::fromLocal8Bit(
                testLabProcess->readAllStandardOutput());
            int newline = -1;
            while ((newline =
                        testLabOutputBuffer.indexOf('\n')) >= 0) {
                const QString line =
                    testLabOutputBuffer.left(newline);
                testLabOutputBuffer.remove(0, newline + 1);
                if (line.trimmed().isEmpty()) continue;
                logMessage("[Test Lab] " + line.trimmed());
                const QString marker = "Suite generated: ";
                const int position = line.indexOf(marker);
                if (position >= 0)
                    testLabManifestEdit->setText(
                        line.mid(position + marker.size()).trimmed());
                const QString capacityMarker =
                    "CAPACITY_MANIFEST ";
                const int capacityPosition =
                    line.indexOf(capacityMarker);
                if (capacityPosition >= 0)
                    capacityManifestEdit->setText(
                        line.mid(
                            capacityPosition +
                            capacityMarker.size()).trimmed());
                if (line.startsWith("CAPACITY_PROGRESS ")) {
                    const QString counts =
                        line.section(' ', 1, 1);
                    const int completed =
                        counts.section('/', 0, 0).toInt();
                    const int total =
                        counts.section('/', 1, 1).toInt();
                    if (total > 0) {
                        capacityProgress->setRange(0, total);
                        capacityProgress->setValue(completed);
                    }
                }
                if (capacityPresetCombo &&
                    capacityPresetCombo->currentIndex() == 2 &&
                    line.trimmed().startsWith(
                        "Required with safety margin:"))
                    capacityEstimateLabel->setText(
                        "Boundary: exactly 7 videos; " +
                        line.trimmed());
                if (line.contains(
                        "This video has already been analyzed for this case."))
                    testLabDuplicateWarning->setText(
                        "This video has already been analyzed for this case. "
                        "The existing observation details are in the log.");
                const auto previewColumns = line.trimmed().split('\t');
                if (previewColumns.size() == 7 &&
                    previewColumns.front() != "Filename") {
                    const int row = testLabBatchPreview->rowCount();
                    testLabBatchPreview->insertRow(row);
                    for (int column = 0;
                         column < previewColumns.size(); ++column)
                        testLabBatchPreview->setItem(
                            row, column,
                            new QTableWidgetItem(
                                previewColumns.at(column)));
                    QString userMapping;
                    for (const auto &mapping :
                         testLabMappingsEdit->text().split(
                             ';', Qt::SkipEmptyParts)) {
                        if (mapping.trimmed().startsWith(
                                previewColumns.front() + "=")) {
                            userMapping =
                                mapping.section('=', 1).trimmed();
                            break;
                        }
                    }
                    testLabBatchPreview->setItem(
                        row, 7,
                        new QTableWidgetItem(userMapping));
                }
            }
        });
        connect(
            testLabProcess,
            QOverload<int, QProcess::ExitStatus>::of(
                &QProcess::finished),
            this, [this](const int exitCode,
                         QProcess::ExitStatus status) {
                testLabProgress->setRange(0, 100);
                testLabProgress->setValue(
                    status == QProcess::NormalExit &&
                    exitCode == 0 ? 100 : 0);
                testLabCancelButton->setEnabled(false);
                QFile::remove(testLabCancelFile);
                testLabGenerateButton->setEnabled(true);
                testLabResumeButton->setEnabled(true);
                testLabSimulateButton->setEnabled(true);
                testLabAnalyzeButton->setEnabled(true);
                testLabPreviewFolderButton->setEnabled(true);
                testLabAnalyzeFolderButton->setEnabled(true);
                testLabNewSessionButton->setEnabled(true);
                testLabDeduplicateButton->setEnabled(true);
                testLabReportButton->setEnabled(true);
                refreshTestLabDashboard();
                capacityProgress->setRange(0, 100);
                capacityProgress->setValue(
                    status == QProcess::NormalExit &&
                    exitCode == 0 ? 100 : 0);
                capacityCancelButton->setEnabled(false);
                capacityEstimateButton->setEnabled(true);
                capacityStartButton->setEnabled(true);
                capacityResumeButton->setEnabled(true);
                capacityShortlistButton->setEnabled(true);
                capacityAnalyzeFolderButton->setEnabled(true);
                capacityReportButton->setEnabled(true);
                refreshCapacityLabDashboard();
            });
    }
    const QString executable =
        QCoreApplication::applicationDirPath() +
#if defined(_WIN32)
        "/media_storage.exe";
#else
        "/media_storage";
#endif
    testLabCancelFile =
        QDir::tempPath() + "/vidstorex-testlab-cancel-" +
        QString::number(QCoreApplication::applicationPid());
    QFile::remove(testLabCancelFile);
    testLabOutputBuffer.clear();
    QStringList processArguments = arguments;
    processArguments << "--cancel-file" << testLabCancelFile;
    testLabProgress->setRange(0, 0);
    testLabCancelButton->setEnabled(true);
    testLabGenerateButton->setEnabled(false);
    testLabResumeButton->setEnabled(false);
    testLabSimulateButton->setEnabled(false);
    testLabAnalyzeButton->setEnabled(false);
    testLabPreviewFolderButton->setEnabled(false);
    testLabAnalyzeFolderButton->setEnabled(false);
    testLabNewSessionButton->setEnabled(false);
    testLabDeduplicateButton->setEnabled(false);
    testLabReportButton->setEnabled(false);
    capacityProgress->setRange(0, 0);
    capacityCancelButton->setEnabled(true);
    capacityEstimateButton->setEnabled(false);
    capacityStartButton->setEnabled(false);
    capacityResumeButton->setEnabled(false);
    capacityShortlistButton->setEnabled(false);
    capacityAnalyzeFolderButton->setEnabled(false);
    capacityReportButton->setEnabled(false);
    logMessage(
        "[Test Lab] Starting: " + arguments.join(' '));
    testLabProcess->start(executable, processArguments);
}

void DriveManagerUI::refreshTestLabDashboard() {
    if (!testLabResults || !testLabManifestEdit ||
        testLabManifestEdit->text().isEmpty())
        return;
    QFile file(testLabManifestEdit->text());
    if (!file.open(QIODevice::ReadOnly)) return;
    QJsonParseError error;
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError ||
        !document.isObject())
        return;
    const QJsonObject manifestObject = document.object();
    const QJsonArray cases =
        manifestObject.value("cases").toArray();
    const QString activeSession =
        manifestObject.value("active_analysis_session_id").toString();
    testLabActiveSessionLabel->setText(
        "Active analysis session: " +
        (activeSession.isEmpty() ? QString("-") : activeSession));
    QSet<QString> observationKeys;
    int detectedDuplicates = 0;
    for (const auto &caseValue : cases) {
        const auto caseObject = caseValue.toObject();
        const auto caseName =
            caseObject.value("test_case_id").toString();
        for (const auto &resultValue :
             caseObject.value("results").toArray()) {
            const auto resultObject = resultValue.toObject();
            const QString key =
                caseName + "|" +
                resultObject.value("source_type").toString() + "|" +
                resultObject.value("source_file_sha256").toString() + "|" +
                resultObject.value("analysis_fingerprint").toString();
            if (!resultObject.value("source_file_sha256")
                     .toString().isEmpty() &&
                observationKeys.contains(key))
                ++detectedDuplicates;
            else
                observationKeys.insert(key);
        }
    }
    if (detectedDuplicates > 0)
        testLabDuplicateWarning->setText(
            QString("Duplicate observations detected: %1. "
                    "Use Deduplicate Results for a dry-run review.")
                .arg(detectedDuplicates));
    testLabResults->setRowCount(cases.size());
    for (int row = 0; row < cases.size(); ++row) {
        const QJsonObject item = cases.at(row).toObject();
        const QJsonObject video = item.value("video").toObject();
        const QJsonArray results = item.value("results").toArray();
        QJsonObject result;
        if (!results.isEmpty())
            result = results.last().toObject();
        const QJsonObject telemetry =
            result.value("telemetry").toObject();
        const QString resolution =
            QString("%1x%2")
                .arg(video.value("width").toInt())
                .arg(video.value("height").toInt());
        const QString packets = results.isEmpty()
            ? "-"
            : QString("%1 (%2%)")
                .arg(telemetry.value("valid_packets")
                         .toVariant().toULongLong())
                .arg(result.value("packet_recovery_percentage")
                         .toDouble(), 0, 'f', 2);
        const quint64 legacyInput =
            item.value("input_size").toVariant().toULongLong();
        const quint64 requested =
            item.contains("requested_input_size")
                ? item.value("requested_input_size")
                      .toVariant().toULongLong()
                : legacyInput;
        const quint64 effective =
            item.contains("effective_input_size")
                ? item.value("effective_input_size")
                      .toVariant().toULongLong()
                : legacyInput;
        const bool validationKnown =
            item.value(
                "candidate_duration_validation_known").toBool();
        const bool youtubeReady =
            validationKnown &&
            item.value("candidate_ready_for_youtube").toBool();
        const QString validation =
            validationKnown
                ? (item.value("candidate_validation_error")
                           .toString().isEmpty()
                       ? "Passed"
                       : item.value("candidate_validation_error")
                             .toString())
                : (item.value("candidate_validation_error")
                           .toString().isEmpty()
                       ? "Duration validation unknown"
                       : item.value("candidate_validation_error")
                             .toString());
        const QString status =
            results.isEmpty()
                ? item.value("processing_state").toString()
                : QString("%1 / %2")
                      .arg(result.value("sha256_match").toBool()
                               ? "SHA Yes" : "SHA No",
                           result.value("final_status").toString());
        const QStringList values{
            item.value("test_case_id").toString(),
            resolution,
            item.value("reliability_profile").toString(),
            QString::number(requested),
            QString::number(effective),
            QString("%1 s / %2 frames")
                .arg(item.value("minimum_duration_seconds")
                         .toDouble(2.0), 0, 'f', 2)
                .arg(item.value("minimum_required_frames")
                         .toVariant().toULongLong()),
            QString::number(
                item.value("expected_encoded_frames")
                    .toVariant().toULongLong()),
            QString::number(
                item.value("actual_candidate_frames")
                    .toVariant().toULongLong()),
            QString("%1 s")
                .arg(item.value("candidate_duration_seconds")
                         .toDouble(), 0, 'f', 3),
            validationKnown
                ? (youtubeReady ? "Yes" : "No")
                : "Unknown",
            validation,
            QString::number(
                item.value("upload_candidate_size")
                    .toVariant().toULongLong()),
            results.isEmpty()
                ? "-"
                : QString::number(
                    result.value("downloaded_video_size")
                        .toVariant().toULongLong()),
            packets,
            status
        };
        for (int column = 0; column < values.size(); ++column)
            testLabResults->setItem(
                row, column,
                new QTableWidgetItem(values.at(column)));
    }
}

void DriveManagerUI::refreshCapacityLabDashboard() {
    if (!capacityResults || !capacityManifestEdit ||
        capacityManifestEdit->text().isEmpty())
        return;
    QFile file(capacityManifestEdit->text());
    if (!file.open(QIODevice::ReadOnly)) return;
    QJsonParseError error;
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError ||
        !document.isObject())
        return;
    const QJsonObject manifest = document.object();
    if (manifest.value("manifest_type").toString() !=
        "youtube-capacity-lab")
        return;
    const QJsonArray cases = manifest.value("cases").toArray();
    capacityResults->setRowCount(cases.size());
    for (int row = 0; row < cases.size(); ++row) {
        const QJsonObject item = cases.at(row).toObject();
        const QJsonArray results = item.value("results").toArray();
        QJsonObject result;
        if (!results.isEmpty())
            result = results.last().toObject();
        const QString state = item.value("state").toString();
        const bool rejected =
            state == "Rejected" || state == "Failed";
        const bool eligible =
            item.value("eligible_for_shortlist").toBool();
        const bool selected =
            eligible && !rejected &&
            item.value("shortlisted").toBool();
        QString status;
        if (selected) {
            status = item.value("shortlist_reason").toString();
        } else {
            const QString failedProfile =
                item.value("failed_mandatory_profile").toString();
            const QString exclusion =
                item.value("shortlist_exclusion_reason").toString();
            const QString rejection =
                item.value("rejection_reason").toString();
            status = !exclusion.isEmpty()
                ? exclusion
                : !rejection.isEmpty() ? rejection : state;
            if (!failedProfile.isEmpty())
                status = failedProfile + ": " + status;
        }
        const QStringList values{
            item.value("boundary_case_id").toString().isEmpty()
                ? "-"
                : item.value("boundary_case_id").toString(),
            item.value("config_id").toString(),
            item.value("session_group").toString().isEmpty()
                ? "-" : item.value("session_group").toString(),
            item.value("payload_instance_id").toString().isEmpty()
                ? "-" : item.value("payload_instance_id").toString(),
            item.value("source_sha256").toString().left(8).isEmpty()
                ? "-" : item.value("source_sha256").toString().left(8),
            QString::number(item.value("stage").toInt()),
            QString::number(item.value("block_width").toInt()),
            QString::number(item.value("bits_per_block").toInt()),
            QString::number(
                item.value("signal_milli").toInt() / 1000.0,
                'f', 2),
            QString::number(
                item.value("repair_basis_points").toInt() / 100.0,
                'f', 0),
            QString("%1x%2")
                .arg(item.value("resolution_width").toInt())
                .arg(item.value("resolution_height").toInt()),
            QString::number(
                item.value("useful_payload_bytes_per_second")
                    .toDouble() / 1024.0,
                'f', 2),
            QString::number(
                item.value("boundary_density_gain").toDouble() > 0.0
                    ? item.value("boundary_density_gain").toDouble()
                    : item.value("useful_payload_gain").toDouble(),
                'f', 2),
            QString::number(
                item.value("candidate_size")
                    .toVariant().toULongLong()),
            results.isEmpty()
                ? "-"
                : QString::number(
                    result.value("packet_recovery_percent")
                        .toDouble(), 'f', 2),
            results.isEmpty()
                ? "-"
                : QString::number(
                    result.value("recovery_margin_percent")
                        .toDouble(), 'f', 2),
            results.isEmpty()
                ? "-"
                : QString("%1/%2")
                    .arg(result.value("raw_ber").toDouble(),
                         0, 'g', 3)
                    .arg(result.value("raw_ser").toDouble(),
                         0, 'g', 3),
            results.isEmpty()
                ? "-"
                : (result.value("sha256_match").toBool()
                       ? "Exact" : "Mismatch"),
            item.value("pareto").toBool()
                ? "Frontier"
                : (item.value("dominated").toBool()
                       ? "Dominated" : "-"),
            item.value("local_evidence_status").toString().isEmpty()
                ? item.value("local_gate_status").toString()
                : item.value("local_evidence_status").toString(),
            item.value("real_youtube_status").toString().isEmpty()
                ? "Not uploaded/tested"
                : item.value("real_youtube_status").toString(),
            item.value("overall_evidence_status").toString().isEmpty()
                ? status
                : item.value("overall_evidence_status").toString()
        };
        for (int column = 0; column < values.size(); ++column)
            capacityResults->setItem(
                row, column,
                new QTableWidgetItem(values.at(column)));
    }
}

void DriveManagerUI::resetProgress() {
    progressBar->setValue(0);
    progressLabel->setText("Ready");
    statusLabel->setText("Status: Idle");
    currentOperation = "Idle";
}

void DriveManagerUI::logMessage(const QString &message) const {
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    logTextEdit->append(QString("[%1] %2").arg(timestamp, message));
}

EncodingReliabilityOptions
DriveManagerUI::selectedReliabilityOptions() const {
    if (isCustomReliabilityProfile()) {
        return {repair_percentage_to_ratio(
            repairPercentSpinBox->value())};
    }
    return reliability_options_for_profile(
        selectedReliabilityProfile());
}

ReliabilityProfile DriveManagerUI::selectedReliabilityProfile() const {
    return reliability_profile_from_id(
        reliabilityProfileCombo->currentData().toInt());
}

ms_encoding_mode_t DriveManagerUI::selectedEncodingMode() const {
    if (encodingModeCombo->currentData().toInt() ==
            MS_ENCODING_MODE_FAST_LOCAL)
        return MS_ENCODING_MODE_FAST_LOCAL;
    return selectedReliabilityProfile() ==
            ReliabilityProfile::HighCapacity
        ? MS_ENCODING_MODE_HIGH_CAPACITY
        : MS_ENCODING_MODE_RESILIENT;
}

bool DriveManagerUI::isCustomReliabilityProfile() const {
    return reliabilityProfileCombo->currentData().toInt() < 0;
}

void DriveManagerUI::logReliabilityEstimate(
    const EncodingReliabilityEstimate &estimate,
    const EncodingReliabilityOptions &options) const {
    logMessage(QString("Reliability: %1% repair (ratio %2)")
        .arg(repair_ratio_to_percentage(options.repair_ratio), 0, 'f', 2)
        .arg(options.repair_ratio, 0, 'f', 4));
    logMessage(QString("Estimate: %1 source + %2 repair = %3 packets")
        .arg(estimate.source_packet_count)
        .arg(estimate.repair_packet_count)
        .arg(estimate.total_packet_count));
    logMessage(QString("Estimate: %1 frames, %2 seconds of video")
        .arg(estimate.frame_count)
        .arg(estimate.video_duration_seconds, 0, 'f', 2));
}

bool DriveManagerUI::validatePaths() {
    if (inputFileEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please select an input file");
        return false;
    }

    if (outputFileEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please select an output file");
        return false;
    }

    if (!QFile::exists(inputFileEdit->text())) {
        QMessageBox::warning(this, "Warning", "Input file does not exist");
        return false;
    }

    if (encodingModeCombo->currentData().toInt() ==
            MS_ENCODING_MODE_FAST_LOCAL &&
        QFileInfo(outputFileEdit->text()).suffix().compare(
            "mkv", Qt::CaseInsensitive) != 0) {
        QMessageBox::warning(
            this, "Fast Local requires MKV",
            "Fast Local uses FFV1/GRAY8 in Matroska. Choose an output "
            "file ending in .mkv; an MP4-named Matroska file will not "
            "be created.");
        return false;
    }

    return true;
}

void DriveManagerUI::loadSettings() {
    const QSettings settings;
    uiLanguage = vidstorex_ui::resolve_language(
        settings.value("ui/language").toString(),
        QLocale::system().name());
    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());
}

void DriveManagerUI::saveSettings() const {
    QSettings settings;
    settings.setValue("geometry", saveGeometry());
    settings.setValue("windowState", saveState());
    settings.setValue("ui/language", uiLanguage);
    const int profile_id =
        reliabilityProfileCombo->currentData().toInt();
    settings.setValue(
        "encoding/reliabilityProfileId",
        profile_id >= 0
            ? profile_id
            : static_cast<int>(ReliabilityProfile::Local));
    if (videoSetAssistantOutputEdit)
        settings.setValue(
            "videoSet/lastOutputRoot",
            videoSetAssistantOutputEdit->text());
    if (videoSetAssistantRecoveryOutputEdit)
        settings.setValue(
            "videoSet/lastRecoveryOutput",
            videoSetAssistantRecoveryOutputEdit->text());
    if (videoSetPlaylistUrlEdit)
        settings.setValue(
            "videoSet/lastPlaylistUrl",
            videoSetPlaylistUrlEdit->text());
    if (videoSetAdvancedSettingsButton)
        settings.setValue(
            "videoSet/advancedVisible",
            videoSetAdvancedSettingsButton->isChecked());
    if (settingsOutputEdit)
        settings.setValue(
            "ui/defaultVideoSetOutputFolder",
            settingsOutputEdit->text());
    if (rememberRecentCheckBox)
        settings.setValue(
            "ui/rememberRecentSets",
            rememberRecentCheckBox->isChecked());
    if (showAdvancedToolsCheckBox)
        settings.setValue(
            "ui/showAdvancedTools",
            showAdvancedToolsCheckBox->isChecked());
}
