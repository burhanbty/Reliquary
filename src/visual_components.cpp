#include "visual_components.h"

#include "ui_theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QBoxLayout>
#include <QCoreApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QResizeEvent>
#include <QVBoxLayout>

#include <algorithm>

namespace {

QColor partColor(const VidStoreXPartState state,
                 const vidstorex_ui::ThemeTokens &t) {
    switch (state) {
        case VidStoreXPartState::Active: return t.accent;
        case VidStoreXPartState::Complete:
        case VidStoreXPartState::Verified: return t.success;
        case VidStoreXPartState::Missing:
        case VidStoreXPartState::Corrupt:
        case VidStoreXPartState::Conflict:
        case VidStoreXPartState::Failed: return t.error;
        case VidStoreXPartState::Cancelled: return t.textMuted;
        case VidStoreXPartState::Pending: return t.borderStrong;
    }
    return t.borderStrong;
}

void drawPartMarker(QPainter &p, const QRectF &rect,
                    const VidStoreXPartState state,
                    const vidstorex_ui::ThemeTokens &t,
                    const bool compact) {
    const QColor color = partColor(state, t);
    p.setPen(QPen(color, state == VidStoreXPartState::Active ? 2.5 : 1.5));
    p.setBrush(state == VidStoreXPartState::Pending ? t.surfaceRaised
                                                    : color);
    p.drawRect(rect);
    if (compact) {
        if (state == VidStoreXPartState::Missing)
            p.fillRect(QRectF(rect.left(), rect.center().y() - 1,
                              rect.width(), 2), t.surfaceRaised);
        else if (state == VidStoreXPartState::Conflict) {
            p.setPen(QPen(t.onAccent, 1.5));
            p.drawLine(rect.topLeft() + QPointF(2, 2),
                       rect.bottomRight() - QPointF(2, 2));
            p.drawLine(rect.topRight() + QPointF(-2, 2),
                       rect.bottomLeft() + QPointF(2, -2));
        }
        return;
    }
    p.setPen(QPen(state == VidStoreXPartState::Pending ? t.textMuted
                                                       : t.onAccent,
                  2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (state == VidStoreXPartState::Complete ||
        state == VidStoreXPartState::Verified) {
        p.drawLine(rect.left() + 6, rect.center().y(),
                   rect.left() + 11, rect.bottom() - 7);
        p.drawLine(rect.left() + 11, rect.bottom() - 7,
                   rect.right() - 5, rect.top() + 7);
    } else if (state == VidStoreXPartState::Missing) {
        p.drawLine(rect.left() + 6, rect.center().y(),
                   rect.right() - 6, rect.center().y());
    } else if (state == VidStoreXPartState::Corrupt ||
               state == VidStoreXPartState::Conflict ||
               state == VidStoreXPartState::Failed) {
        p.drawLine(rect.left() + 7, rect.top() + 7,
                   rect.right() - 7, rect.bottom() - 7);
        p.drawLine(rect.right() - 7, rect.top() + 7,
                   rect.left() + 7, rect.bottom() - 7);
    } else if (state == VidStoreXPartState::Active) {
        p.setBrush(t.onAccent);
        p.setPen(Qt::NoPen);
        p.drawEllipse(rect.center(), 3.5, 3.5);
    } else if (state == VidStoreXPartState::Cancelled) {
        p.fillRect(QRectF(rect.left() + 6, rect.center().y() - 2,
                          rect.width() - 12, 4), t.onAccent);
    }
}

}

VidStoreXAmbientCanvas::VidStoreXAmbientCanvas(QWidget *parent)
    : QWidget(parent) {
    setAutoFillBackground(false);
}

void VidStoreXAmbientCanvas::paintEvent(QPaintEvent *) {
    const auto t = vidstorex_ui::themeTokens(palette());
    QPainter p(this);
    p.fillRect(rect(), t.surfaceBase);
    const auto glow = [&](const QPointF center, const qreal radius,
                           const int opacity) {
        QRadialGradient gradient(center, qMax<qreal>(1, radius));
        QColor color(t.accent);
        color.setAlpha(opacity);
        gradient.setColorAt(0, color);
        color.setAlpha(0);
        gradient.setColorAt(1, color);
        p.fillRect(rect(), gradient);
    };
    glow({width() * 0.78, height() * 1.18}, width() * 0.65,
         t.dark ? 38 : 17);
    glow({width() * 1.02, height() * 0.18}, width() * 0.44,
         t.dark ? 17 : 10);
}

VidStoreXGlassFrame::VidStoreXGlassFrame(QWidget *parent) : QFrame(parent) {
    setProperty("glassSurface", true);
    setAutoFillBackground(false);
}

void VidStoreXGlassFrame::setSurface(const Surface surface) {
    surface_ = surface;
    update();
}

void VidStoreXGlassFrame::paintEvent(QPaintEvent *) {
    // QSS can replace a child's Window brush with its own surface color.
    // The unstyled top-level window remains the authoritative appearance.
    const auto t = vidstorex_ui::themeTokens(window()->palette());
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF bounds = QRectF(rect()).adjusted(.75, .75, -.75, -.75);
    if (bounds.isEmpty()) return;
    const qreal radius = surface_ == Surface::Chrome ? 18.0 : 20.0;
    QPainterPath path;
    path.addRoundedRect(bounds, radius, radius);
    QColor backing(t.surfaceRaised);
    backing.setAlpha(t.dark ? (surface_ == Surface::Chrome ? 222 : 204) : 238);
    p.fillPath(path, backing);
    QLinearGradient sheen(bounds.topLeft(), bounds.bottomRight());
    sheen.setColorAt(0, QColor(225, 250, 255, t.dark ? 17 : 120));
    sheen.setColorAt(.42, QColor(225, 250, 255, 0));
    QColor reflected(t.accent);
    reflected.setAlpha(t.dark ? 11 : 7);
    sheen.setColorAt(1, reflected);
    p.fillPath(path, sheen);
    QLinearGradient edge(bounds.topLeft(), bounds.bottomRight());
    edge.setColorAt(0, t.dark ? QColor(213, 246, 255, 76) : t.border);
    edge.setColorAt(.35, t.dark ? QColor(155, 204, 218, 24) : t.border);
    edge.setColorAt(1, t.dark ? QColor(170, 225, 237, 46) : t.border);
    p.setPen(QPen(edge, 1));
    p.drawPath(path);
    // Inner top highlight provides thickness without an expensive blur pass.
    p.setClipPath(path);
    p.setPen(QPen(QColor(234, 255, 255, t.dark ? 24 : 110), 1));
    p.drawLine(QPointF(bounds.left() + radius, bounds.top() + 1.5),
               QPointF(bounds.right() - radius, bounds.top() + 1.5));
}

VidStoreXArchiveRelic::VidStoreXArchiveRelic(QWidget *parent)
    : QWidget(parent) {
    setObjectName(QStringLiteral("videoSetArchiveRelic"));
    setMouseTracking(true);
    setFocusPolicy(Qt::NoFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setMinimumHeight(112);
    setMaximumHeight(178);
}

QSize VidStoreXArchiveRelic::sizeHint() const { return {380, 164}; }

void VidStoreXArchiveRelic::setArchive(const QString &identity,
                                      const int partCount) {
    seed_ = static_cast<uint>(qHash(identity));
    partCount_ = qMax(0, partCount);
    update();
}

void VidStoreXArchiveRelic::mouseMoveEvent(QMouseEvent *event) {
    light_ = {qBound(0.0, event->position().x() / qMax(1, width()), 1.0),
              qBound(0.0, event->position().y() / qMax(1, height()), 1.0)};
    update();
}

void VidStoreXArchiveRelic::leaveEvent(QEvent *event) {
    light_ = {.66, .22};
    update();
    QWidget::leaveEvent(event);
}

void VidStoreXArchiveRelic::paintEvent(QPaintEvent *) {
    const auto t = vidstorex_ui::themeTokens(palette());
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal scale = qMin(width() / 340.0, height() / 180.0);
    if (scale <= 0) return;
    p.translate((width() - 340 * scale) / 2, (height() - 180 * scale) / 2);
    p.scale(scale, scale);
    QRadialGradient ground(QPointF(175, 154), 115);
    QColor glow(t.accent);
    glow.setAlpha(t.dark ? 53 : 26);
    ground.setColorAt(0, glow);
    glow.setAlpha(0);
    ground.setColorAt(1, glow);
    p.save();
    p.translate(0, 103);
    p.scale(1, .34);
    p.fillRect(QRectF(30, 0, 280, 180), ground);
    p.restore();
    const QPolygonF source{QPointF(0, 0), QPointF(118, 0),
                            QPointF(118, 146), QPointF(0, 146)};
    const QPolygonF target{QPointF(120, 32), QPointF(220, 14),
                            QPointF(234, 142), QPointF(133, 163)};
    QTransform projection;
    if (!QTransform::quadToQuad(source, target, projection)) return;
    for (int layer = 2; layer >= 0; --layer) {
        p.save();
        p.translate(-layer * 15, -layer * 5);
        p.setTransform(projection, true);
        QPainterPath pane;
        pane.addRoundedRect(QRectF(0, 0, 118, 146), 10, 10);
        QLinearGradient material(0, 0, 118, 146);
        material.setColorAt(0, t.dark ? QColor("#28434C") : QColor("#D6EEF2"));
        material.setColorAt(.42, t.dark ? QColor("#0B181E") : QColor("#F5FCFD"));
        material.setColorAt(1, t.dark ? QColor("#15313A") : QColor("#CCE9EE"));
        p.fillPath(pane, material);
        QColor rim(t.accent);
        rim.setAlpha(layer == 0 ? 180 : 95);
        p.setPen(QPen(rim, 1));
        p.drawPath(pane);
        if (layer == 0) {
            for (int row = 0; row < 9; ++row)
                for (int column = 0; column < 9; ++column) {
                    const uint bit = (row * 29 + column * 17 + seed_ % 83) % 23;
                    QColor color(t.accent);
                    color.setAlpha(bit < 13 ? 185 : 22);
                    p.fillRect(QRectF(15 + column * 10, 15 + row * 10, 6.5, 6.5), color);
                }
            p.setPen(QPen(t.borderStrong, .5));
            p.drawLine(QPointF(15, 117), QPointF(103, 117));
            QFont codeFont(QStringLiteral("Consolas"));
            codeFont.setPixelSize(8);
            p.setFont(codeFont);
            p.setPen(t.textSecondary);
            p.drawText(QRectF(15, 122, 90, 15), Qt::AlignLeft,
                partCount_ > 0 ? QStringLiteral("RQ / %1").arg(partCount_, 2, 10, QChar('0'))
                               : QStringLiteral("RQ / ARCHIVE"));
            QRadialGradient highlight(QPointF(light_.x() * 118, light_.y() * 146), 115);
            highlight.setColorAt(0, QColor(225, 255, 255, 44));
            highlight.setColorAt(1, QColor(225, 255, 255, 0));
            p.fillPath(pane, highlight);
        }
        p.restore();
    }
}

VidStoreXBlockProgress::VidStoreXBlockProgress(QWidget *parent)
    : QWidget(parent) {
    setObjectName(QStringLiteral("videoSetBlockProgress"));
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAccessibleName(QStringLiteral("Processing progress"));
}

void VidStoreXBlockProgress::setProgress(const quint64 value,
                                         const quint64 maximum) {
    value_ = maximum == 0 ? 0 : qMin(value, maximum);
    maximum_ = maximum;
    if (state_ == State::Determinate) {
        const int percent = maximum_ == 0 ? 0 : static_cast<int>(
            value_ * 100 / maximum_);
        setAccessibleDescription(QStringLiteral("%1 percent").arg(percent));
    }
    update();
}

void VidStoreXBlockProgress::setState(const State state) {
    if (state_ == state) return;
    state_ = state;
    const QString stateText = state == State::Indeterminate
        ? QStringLiteral("Progress is not measurable yet")
        : state == State::Success ? QStringLiteral("Completed")
        : state == State::Error ? QStringLiteral("Failed")
        : state == State::Paused ? QStringLiteral("Paused") : QString();
    if (!stateText.isEmpty()) setAccessibleDescription(stateText);
    update();
}

QSize VidStoreXBlockProgress::sizeHint() const { return {420, 10}; }

void VidStoreXBlockProgress::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto t = vidstorex_ui::themeTokens(palette());
    const qreal h = qBound<qreal>(4.0, height() - 2.0, 8.0);
    const QRectF track(0.5, (height() - h) / 2.0,
                       qMax(0, width() - 1), h);
    QPainterPath trackPath;
    trackPath.addRoundedRect(track, h / 2.0, h / 2.0);
    p.fillPath(trackPath, t.border);
    qreal ratio = 0.0;
    if (state_ == State::Success) ratio = 1.0;
    else if (state_ == State::Indeterminate) ratio = 0.18;
    else if (maximum_ != 0)
        ratio = qBound<qreal>(0.0,
            static_cast<qreal>(value_) / static_cast<qreal>(maximum_), 1.0);
    const QColor fill = state_ == State::Error ? t.error
        : state_ == State::Paused ? t.textMuted
        : state_ == State::Success ? t.success : t.accent;
    if (ratio > 0.0) {
        QRectF filled = track;
        filled.setWidth(qMax(h, track.width() * ratio));
        QPainterPath fillPath;
        fillPath.addRoundedRect(filled, h / 2.0, h / 2.0);
        p.fillPath(fillPath, fill);
    }
}

VidStoreXPartGrid::VidStoreXPartGrid(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("videoSetPartGrid"));
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumHeight(30);
    setAccessibleName(QStringLiteral("Video Set parts"));
}

void VidStoreXPartGrid::setParts(const QVector<VidStoreXPartState> &parts) {
    parts_ = parts;
    int complete = 0, active = 0, issues = 0;
    for (const auto state : parts_) {
        complete += state == VidStoreXPartState::Complete ||
                    state == VidStoreXPartState::Verified;
        active += state == VidStoreXPartState::Active;
        issues += state == VidStoreXPartState::Missing ||
                  state == VidStoreXPartState::Corrupt ||
                  state == VidStoreXPartState::Conflict ||
                  state == VidStoreXPartState::Failed;
    }
    setAccessibleDescription(QStringLiteral(
        "%1 parts; %2 complete; %3 active; %4 need attention")
        .arg(parts_.size()).arg(complete).arg(active).arg(issues));
    setMinimumHeight(displayMode() == DisplayMode::Individual ? 44 : 30);
    updateGeometry();
    update();
}

VidStoreXPartGrid::DisplayMode VidStoreXPartGrid::displayModeForCount(
    const int count) noexcept {
    return count <= 12 ? DisplayMode::Individual
                       : count <= 40 ? DisplayMode::Compact
                                     : DisplayMode::Aggregated;
}

VidStoreXPartGrid::DisplayMode VidStoreXPartGrid::displayMode() const noexcept {
    return displayModeForCount(parts_.size());
}

QSize VidStoreXPartGrid::sizeHint() const {
    return {540, displayMode() == DisplayMode::Individual ? 48 : 30};
}
QSize VidStoreXPartGrid::minimumSizeHint() const { return {260, 28}; }

void VidStoreXPartGrid::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto t = vidstorex_ui::themeTokens(palette());
    if (parts_.isEmpty()) {
        p.setPen(t.textMuted);
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("No parts yet"));
        return;
    }
    const auto mode = displayMode();
    const int gap = mode == DisplayMode::Individual ? 7 : 3;
    const int visible = mode == DisplayMode::Aggregated
        ? qMin(40, qMax(12, width() / 12)) : parts_.size();
    const qreal cell = qMin<qreal>(mode == DisplayMode::Individual ? 36 : 12,
        (width() - gap * (visible - 1)) / static_cast<qreal>(visible));
    const qreal total = visible * cell + (visible - 1) * gap;
    const qreal x0 = qMax<qreal>(0, (width() - total) / 2.0);
    const qreal y = (height() - cell) / 2.0;
    for (int slot = 0; slot < visible; ++slot) {
        int first = slot;
        int last = slot;
        if (mode == DisplayMode::Aggregated) {
            first = slot * parts_.size() / visible;
            last = qMax(first, (slot + 1) * parts_.size() / visible - 1);
        }
        VidStoreXPartState state = parts_[first];
        for (int i = first; i <= last; ++i) {
            if (parts_[i] == VidStoreXPartState::Active) { state = parts_[i]; break; }
            if (parts_[i] == VidStoreXPartState::Failed ||
                parts_[i] == VidStoreXPartState::Missing ||
                parts_[i] == VidStoreXPartState::Corrupt ||
                parts_[i] == VidStoreXPartState::Conflict) state = parts_[i];
            else if (state == VidStoreXPartState::Pending) state = parts_[i];
        }
        drawPartMarker(p, QRectF(x0 + slot * (cell + gap), y, cell, cell),
                       state, t, mode != DisplayMode::Individual);
        if (mode == DisplayMode::Individual) {
            QFont f = p.font(); f.setPointSizeF(qMax(7.0, f.pointSizeF() - 2));
            p.setFont(f); p.setPen(state == VidStoreXPartState::Pending
                                      ? t.textMuted : t.onAccent);
            p.drawText(QRectF(x0 + slot * (cell + gap) + 3, y + 1,
                              cell - 6, cell - 3),
                       Qt::AlignLeft | Qt::AlignTop,
                       QString::number(slot + 1));
        }
    }
}

VidStoreXProcessingFlow::VidStoreXProcessingFlow(QWidget *parent)
    : QWidget(parent) {
    setObjectName(QStringLiteral("videoSetLiveDataPath"));
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(190, 238);
    setAccessibleName(QStringLiteral("Data Path"));
}

void VidStoreXProcessingFlow::setMode(const Mode mode) {
    if (mode_ == mode) return;
    mode_ = mode;
    update();
}
void VidStoreXProcessingFlow::setPresentationMode(
    const PresentationMode mode) {
    if (presentationMode_ == mode) return;
    presentationMode_ = mode;
    setMinimumHeight(mode == PresentationMode::Compact ? 220 : 260);
    updateGeometry();
    update();
}
void VidStoreXProcessingFlow::setParts(
    const QVector<VidStoreXPartState> &parts) {
    parts_ = parts;
    update();
}
void VidStoreXProcessingFlow::setFileProgress(const quint64 value,
                                               const quint64 maximum,
                                               const bool determinate) {
    fileValue_ = maximum == 0 ? 0 : qMin(value, maximum);
    fileMaximum_ = maximum;
    fileDeterminate_ = determinate && maximum != 0;
    update();
}
QSize VidStoreXProcessingFlow::sizeHint() const {
    return presentationMode_ == PresentationMode::Compact
        ? QSize(210, 250) : QSize(230, 310);
}
QSize VidStoreXProcessingFlow::minimumSizeHint() const {
    return presentationMode_ == PresentationMode::Compact
        ? QSize(180, 220) : QSize(190, 250);
}

void VidStoreXProcessingFlow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto t = vidstorex_ui::themeTokens(palette());
    const bool compact = presentationMode_ == PresentationMode::Compact;
    const bool reverse = mode_ == Mode::Recover || mode_ == Mode::Verify;
    const qreal margin = compact ? 8.0 : 10.0;
    const qreal gap = compact ? 22.0 : 28.0;
    const qreal available = height() - margin * 2.0 - gap * 2.0;
    const qreal boxHeight = qMax<qreal>(54.0, available / 3.0);
    const QRectF first(margin, margin, width() - margin * 2.0, boxHeight);
    const QRectF middle(margin, first.bottom() + gap,
                        width() - margin * 2.0, boxHeight);
    const QRectF last(margin, middle.bottom() + gap,
                      width() - margin * 2.0, boxHeight);
    const auto box = [&](const QRectF &r, const QString &label,
                         const bool file, const bool partBox = false) {
        p.setPen(QPen(t.borderStrong, 2)); p.setBrush(t.surfaceRaised);
        p.drawRoundedRect(r, 6, 6);
        if (file && fileDeterminate_) {
            const qreal ratio = static_cast<qreal>(fileValue_) / fileMaximum_;
            const QRectF fill(r.left() + 4,
                r.bottom() - 4 - (r.height() - 8) * ratio,
                r.width() - 8, (r.height() - 8) * ratio);
            p.fillRect(fill, t.accent);
        }
        p.setPen(t.textPrimary); QFont f = p.font(); f.setBold(true); p.setFont(f);
        const int textHeight = QFontMetrics(f).height();
        const QRectF textCell = partBox
            ? QRectF(r.left() + 8, r.top() + 6, r.width() - 16, textHeight + 4)
            : r.adjusted(8, 5, -8, -5);
        p.drawText(textCell, Qt::AlignHCenter | Qt::AlignVCenter, label);
    };
    const auto translatedLabel = [](const char *source) {
        return QCoreApplication::translate("DriveManagerUI", source);
    };
    const QString leftLabel = reverse ? translatedLabel("VIDEOS")
                                      : translatedLabel("FILE");
    const QString midLabel = mode_ == Mode::Scan
        ? translatedLabel("CHECKED PARTS")
        : reverse ? translatedLabel("VERIFIED PARTS")
                  : translatedLabel("PARTS");
    const QString rightLabel = reverse ? translatedLabel("ORIGINAL FILE")
                                       : translatedLabel("VIDEOS");
    box(first, leftLabel, false);
    box(middle, midLabel, false, true);
    box(last, rightLabel, reverse);
    p.setPen(QPen(t.accent, 2.5, Qt::SolidLine, Qt::RoundCap));
    const auto arrow = [&](qreal y1, qreal y2) {
        const qreal x = width() / 2.0;
        p.drawLine(QPointF(x, y1), QPointF(x, y2));
        p.drawLine(QPointF(x, y2), QPointF(x - 6, y2 - 7));
        p.drawLine(QPointF(x, y2), QPointF(x + 6, y2 - 7));
    };
    arrow(first.bottom() + 4, middle.top() - 5);
    arrow(middle.bottom() + 4, last.top() - 5);
    if (!parts_.isEmpty()) {
        const bool aggregated = parts_.size() > 12;
        const int visible = aggregated ? 10 : parts_.size();
        const qreal gap = parts_.size() <= 12 ? 4.0 : 2.0;
        const qreal preferredCell = parts_.size() == 1 ? 24.0
            : parts_.size() <= 12 ? 14.0 : 7.0;
        const qreal cell = qMin(preferredCell,
            (middle.width() - 20.0 - gap * (visible - 1)) / visible);
        const qreal total = visible * cell + (visible - 1) * gap;
        const qreal x0 = middle.center().x() - total / 2.0;
        for (int slot = 0; slot < visible; ++slot) {
            const int first = slot * parts_.size() / visible;
            const int last = qMax(first,
                (slot + 1) * parts_.size() / visible - 1);
            VidStoreXPartState state = parts_[first];
            for (int index = first; index <= last; ++index) {
                const auto candidate = parts_[index];
                if (candidate == VidStoreXPartState::Active) {
                    state = candidate;
                    break;
                }
                if (candidate == VidStoreXPartState::Missing ||
                    candidate == VidStoreXPartState::Corrupt ||
                    candidate == VidStoreXPartState::Conflict ||
                    candidate == VidStoreXPartState::Failed)
                    state = candidate;
                else if (state == VidStoreXPartState::Pending)
                    state = candidate;
            }
            drawPartMarker(p,
                QRectF(x0 + slot * (cell + gap), middle.bottom() - cell - 7,
                       cell, cell), state, t, cell < 18.0);
        }
    }
}

VidStoreXSignalRail::VidStoreXSignalRail(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("vidStoreXSignalRail"));
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAccessibleName({});
    setAccessibleDescription({});
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumHeight(8);
}

QSize VidStoreXSignalRail::sizeHint() const { return {240, 8}; }

void VidStoreXSignalRail::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);
    const auto t = vidstorex_ui::themeTokens(palette());
    if (width() <= 0 || height() <= 0) return;
    constexpr int pattern[] = {3, 1, 2, 4, 1, 3, 2, 1, 4, 2, 3, 1};
    const int gap = qMax(2, qRound(devicePixelRatioF() * 2.0));
    const int unit = qMax(3, (width() - gap * 11) / 27);
    int x = 0;
    for (int i = 0; i < 12 && x < width(); ++i) {
        const int blockWidth = qMin(width() - x, pattern[i] * unit);
        QColor color = (i % 4 == 0 || i == 7) ? t.accent : t.borderStrong;
        if (i == 3 || i == 10) color = t.success;
        painter.fillRect(QRect(x, 1, blockWidth, qMax(2, height() - 2)), color);
        x += blockWidth + gap;
    }
}

VidStoreXDataGlyph::VidStoreXDataGlyph(const Mode mode, QWidget *parent)
    : QWidget(parent), mode_(mode) {
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAccessibleName({});
    setAccessibleDescription({});
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void VidStoreXDataGlyph::setMode(const Mode mode) {
    if (mode_ == mode) return;
    mode_ = mode;
    update();
}

QSize VidStoreXDataGlyph::sizeHint() const { return {68, 48}; }

void VidStoreXDataGlyph::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto t = vidstorex_ui::themeTokens(palette());
    const qreal scale = qMin(width() / 68.0, height() / 48.0);
    p.translate((width() - 68 * scale) / 2.0, (height() - 48 * scale) / 2.0);
    p.scale(scale, scale);
    QPen line(t.borderStrong, 2);
    line.setJoinStyle(Qt::MiterJoin);
    p.setPen(line);
    p.setBrush(Qt::NoBrush);

    const auto drawFile = [&]() {
        QPainterPath file;
        file.moveTo(4, 5); file.lineTo(23, 5); file.lineTo(32, 14);
        file.lineTo(32, 43); file.lineTo(4, 43); file.closeSubpath();
        file.moveTo(23, 5); file.lineTo(23, 14); file.lineTo(32, 14);
        p.drawPath(file);
        p.drawLine(10, 23, 25, 23);
        p.drawLine(10, 29, 25, 29);
    };
    const auto drawBlocks = [&](const QColor &highlight) {
        for (int row = 0; row < 3; ++row) {
            for (int column = 0; column < 3; ++column) {
                QRect block(43 + column * 8, 12 + row * 8, 6, 6);
                p.fillRect(block, (row + column) % 3 == 0
                                      ? highlight : t.borderStrong);
            }
        }
    };
    if (mode_ == Mode::FileToBlocks || mode_ == Mode::BlocksToFile) {
        drawFile();
        p.setPen(QPen(t.accent, 2));
        p.drawLine(35, 24, 40, 24);
        if (mode_ == Mode::FileToBlocks) {
            p.drawLine(38, 21, 41, 24); p.drawLine(38, 27, 41, 24);
        } else {
            p.drawLine(38, 21, 35, 24); p.drawLine(38, 27, 35, 24);
        }
        drawBlocks(t.accent);
        return;
    }
    if (mode_ == Mode::Empty) {
        drawBlocks(t.accent);
        p.setPen(QPen(t.borderStrong, 2));
        p.drawLine(7, 16, 29, 16);
        p.drawLine(7, 24, 24, 24);
        p.drawLine(7, 32, 19, 32);
        return;
    }
    drawBlocks(mode_ == Mode::Verified ? t.success : t.error);
    p.setPen(QPen(mode_ == Mode::Verified ? t.success : t.error, 3,
                  Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (mode_ == Mode::Verified) {
        p.drawLine(7, 26, 15, 34); p.drawLine(15, 34, 31, 13);
    } else {
        p.drawLine(10, 14, 29, 34); p.drawLine(29, 14, 10, 34);
    }
}

VidStoreXFlowIllustration::VidStoreXFlowIllustration(
    const Mode mode, QWidget *parent)
    : QWidget(parent), mode_(mode) {
    setObjectName(QStringLiteral("onboardingFlowIllustration"));
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAccessibleName({});
    setAccessibleDescription({});
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void VidStoreXFlowIllustration::setMode(const Mode mode) {
    if (mode_ == mode) return;
    mode_ = mode;
    update();
}

QSize VidStoreXFlowIllustration::sizeHint() const { return {680, 190}; }
QSize VidStoreXFlowIllustration::minimumSizeHint() const { return {420, 140}; }

void VidStoreXFlowIllustration::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto t = vidstorex_ui::themeTokens(palette());
    constexpr qreal logicalWidth = 680.0;
    constexpr qreal logicalHeight = 190.0;
    const qreal scale = qMin(width() / logicalWidth,
                             height() / logicalHeight);
    if (scale <= 0.0) return;
    p.translate((width() - logicalWidth * scale) / 2.0,
                (height() - logicalHeight * scale) / 2.0);
    p.scale(scale, scale);

    const QPen border(t.borderStrong, 2.0);
    const auto drawArrow = [&](const QPointF from, const QPointF to) {
        p.setPen(QPen(t.accent, 3.0, Qt::SolidLine,
                      Qt::SquareCap, Qt::MiterJoin));
        p.drawLine(from, to);
        const bool vertical = qAbs(to.y() - from.y()) >
                              qAbs(to.x() - from.x());
        if (vertical) {
            p.drawLine(to, to + QPointF(-6, -7));
            p.drawLine(to, to + QPointF(6, -7));
        } else {
            p.drawLine(to, to + QPointF(-7, -6));
            p.drawLine(to, to + QPointF(-7, 6));
        }
    };
    const auto drawFile = [&](const QRectF &rect, const bool verified) {
        QPainterPath file;
        const qreal fold = 15.0;
        file.moveTo(rect.left(), rect.top());
        file.lineTo(rect.right() - fold, rect.top());
        file.lineTo(rect.right(), rect.top() + fold);
        file.lineTo(rect.right(), rect.bottom());
        file.lineTo(rect.left(), rect.bottom());
        file.closeSubpath();
        file.moveTo(rect.right() - fold, rect.top());
        file.lineTo(rect.right() - fold, rect.top() + fold);
        file.lineTo(rect.right(), rect.top() + fold);
        p.setPen(border);
        p.setBrush(t.surfaceRaised);
        p.drawPath(file);
        p.drawLine(QPointF(rect.left() + 13, rect.top() + 31),
                   QPointF(rect.right() - 13, rect.top() + 31));
        p.drawLine(QPointF(rect.left() + 13, rect.top() + 43),
                   QPointF(rect.right() - 22, rect.top() + 43));
        if (verified) {
            p.setPen(QPen(t.success, 4.0, Qt::SolidLine,
                          Qt::RoundCap, Qt::RoundJoin));
            p.drawLine(QPointF(rect.left() + 17, rect.bottom() - 18),
                       QPointF(rect.left() + 25, rect.bottom() - 10));
            p.drawLine(QPointF(rect.left() + 25, rect.bottom() - 10),
                       QPointF(rect.left() + 42, rect.bottom() - 29));
        }
    };
    const auto drawVideo = [&](const QRectF &rect, const int seed) {
        p.setPen(border);
        p.setBrush(t.surfaceRaised);
        p.drawRect(rect);
        const qreal cell = 10.0;
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 4; ++column) {
                const QRectF block(rect.left() + 9 + column * cell,
                                   rect.top() + 9 + row * cell, 7, 7);
                p.fillRect(block, (row + column + seed) % 4 == 0
                                      ? t.accent : t.borderStrong);
            }
        p.fillRect(QRectF(rect.left() + 9, rect.bottom() - 14,
                          rect.width() - 18, 4), t.success);
    };
    const auto drawPlaylist = [&](const QRectF &rect) {
        p.setPen(border);
        p.setBrush(t.surfaceRaised);
        p.drawRect(rect);
        for (int row = 0; row < 3; ++row) {
            p.fillRect(QRectF(rect.left() + 13, rect.top() + 14 + row * 19,
                              12, 10), row == 1 ? t.accent : t.borderStrong);
            p.drawLine(QPointF(rect.left() + 34,
                               rect.top() + 19 + row * 19),
                       QPointF(rect.right() - 13,
                               rect.top() + 19 + row * 19));
        }
    };

    if (mode_ == Mode::Create) {
        drawFile({78, 55, 76, 82}, false);
        drawArrow({182, 96}, {250, 96});
        for (int i = 0; i < 3; ++i)
            drawVideo({292 + i * 104.0, 58, 82, 76}, i);
    } else if (mode_ == Mode::Store) {
        for (int i = 0; i < 3; ++i)
            drawVideo({84 + i * 100.0, 58, 78, 74}, i);
        drawArrow({408, 96}, {474, 96});
        drawPlaylist({518, 53, 92, 84});
    } else {
        drawPlaylist({54, 53, 92, 84});
        drawArrow({174, 96}, {230, 96});
        for (int i = 0; i < 3; ++i)
            drawVideo({262 + i * 74.0, 67, 60, 58}, i);
        drawArrow({500, 96}, {548, 96});
        drawFile({574, 55, 66, 82}, true);
    }
}

VidStoreXOnboardingProgress::VidStoreXOnboardingProgress(QWidget *parent)
    : QWidget(parent) {
    setObjectName(QStringLiteral("onboardingProgress"));
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAccessibleName(QStringLiteral("Getting started progress"));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setCurrentPage(0);
}

void VidStoreXOnboardingProgress::setCurrentPage(const int page) {
    currentPage_ = qBound(0, page, 2);
    setAccessibleDescription(QStringLiteral("Page %1 of 3")
                                 .arg(currentPage_ + 1));
    update();
}

QSize VidStoreXOnboardingProgress::sizeHint() const { return {104, 12}; }

void VidStoreXOnboardingProgress::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, false);
    const auto t = vidstorex_ui::themeTokens(palette());
    constexpr int blockWidth = 28;
    constexpr int gap = 8;
    const int top = qMax(0, (height() - 8) / 2);
    for (int index = 0; index < 3; ++index) {
        const QColor color = index < currentPage_
            ? t.success : index == currentPage_
            ? t.accent : t.borderStrong;
        p.fillRect(QRect(index * (blockWidth + gap), top, blockWidth, 8),
                   color);
    }
}

VidStoreXRecentEntry::VidStoreXRecentEntry(
    const QString &title, const QString &metadata, const QString &status,
    const char *statusState, QWidget *parent)
    : QFrame(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    // Lets the list stylesheet clear this frame without also matching the
    // status QLabel (a QFrame subclass) and erasing its badge background.
    setProperty("recentEntry", true);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 8, 10, 8);
    layout->setSpacing(12);
    auto *textLayout = new QVBoxLayout();
    textLayout->setSpacing(3);
    title_ = new QLabel(title);
    title_->setObjectName(QStringLiteral("videoSetRecentEntryTitle"));
    title_->setProperty("recentTitle", true);
    title_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    title_->setToolTip(title);
    metadata_ = new QLabel(metadata);
    metadata_->setObjectName(QStringLiteral("videoSetRecentEntryMetadata"));
    metadata_->setProperty("recentMeta", true);
    metadata_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    metadata_->setToolTip(metadata);
    textLayout->addWidget(title_);
    textLayout->addWidget(metadata_);
    status_ = new QLabel(status);
    status_->setObjectName(QStringLiteral("videoSetRecentEntryStatus"));
    status_->setProperty("vsxState", statusState);
    status_->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    status_->setWordWrap(false);
    layout->addLayout(textLayout, 1);
    layout->addWidget(status_, 0, Qt::AlignLeft);
}

QSize VidStoreXRecentEntry::sizeHint() const {
    const QSize natural = QFrame::sizeHint();
    return {natural.width(), qMax(58, natural.height())};
}

VidStoreXStepper::VidStoreXStepper(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("videoSetAssistantStepper"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAccessibleName(QStringLiteral("Video Set workflow steps"));
}

void VidStoreXStepper::setSteps(const QStringList &steps, const int active,
                                const int error) {
    steps_ = steps;
    active_ = qBound(0, active, qMax(0, steps.size() - 1));
    error_ = error;
    setAccessibleDescription(steps.isEmpty() ? QString() :
        QStringLiteral("%1: %2").arg(active_ + 1).arg(steps.value(active_)));
    update();
}

QSize VidStoreXStepper::sizeHint() const {
    const bool compactWidth = property("densityMode").toString() ==
        QStringLiteral("compact");
    const bool shortHeight = property("heightDensity").toString() ==
        QStringLiteral("short");
    return {compactWidth ? 640 : 720, shortHeight ? 40 : 44};
}
QSize VidStoreXStepper::minimumSizeHint() const {
    const bool compactWidth = property("densityMode").toString() ==
        QStringLiteral("compact");
    const bool shortHeight = property("heightDensity").toString() ==
        QStringLiteral("short");
    return {compactWidth ? 420 : 460, shortHeight ? 38 : 42};
}

void VidStoreXStepper::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto t = vidstorex_ui::themeTokens(palette());
    if (steps_.isEmpty() || width() <= 0 || height() <= 0) return;
    const int count = steps_.size();
    const int segment = width() / count;
    const bool shortHeight = property("heightDensity").toString() ==
        QStringLiteral("short");
    QFont labelFont = font();
    labelFont.setPointSizeF(qMax(8.0, labelFont.pointSizeF() - 1.0));
    // Reserve a full line (ascent + descent) for the label so descenders such
    // as g, y, ç and ş are never clipped; the number box yields instead.
    constexpr int boxY = 1;
    constexpr int labelGap = 2;
    const int labelHeight = QFontMetrics(labelFont).height();
    const int box = qBound(16, height() - boxY - labelGap - labelHeight,
                           shortHeight ? 24 : 26);
    for (int i = 0; i < count; ++i) {
        const int center = segment * i + segment / 2;
        const QRect numberRect(center - box / 2, boxY, box, box);
        const bool complete = i < active_;
        const bool current = i == active_;
        const bool failed = i == error_;
        QColor fill = t.surfaceRaised;
        QColor stroke = t.borderStrong;
        QColor text = t.textMuted;
        if (failed) { fill = t.error; stroke = t.error; text = t.onAccent; }
        else if (complete) { fill = t.success; stroke = t.success; text = t.onAccent; }
        else if (current) { fill = t.accent; stroke = t.accent; text = t.onAccent; }
        p.setPen(QPen(stroke, current ? 2 : 1));
        p.setBrush(fill);
        p.drawRoundedRect(numberRect, 5, 5);
        p.setPen(text);
        QFont numberFont = font();
        numberFont.setBold(true);
        p.setFont(numberFont);
        if (complete) {
            QPen check(text, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            p.setPen(check);
            p.drawLine(numberRect.left() + 6, numberRect.center().y(),
                       numberRect.left() + 11, numberRect.bottom() - 6);
            p.drawLine(numberRect.left() + 11, numberRect.bottom() - 6,
                       numberRect.right() - 5, numberRect.top() + 6);
        } else {
            p.drawText(numberRect, Qt::AlignCenter, QString::number(i + 1));
        }
        if (i + 1 < count) {
            p.setPen(QPen(i < active_ ? t.success : t.border, 2));
            p.drawLine(numberRect.right() + 5, numberRect.center().y(),
                       center + segment - box / 2 - 5, numberRect.center().y());
        }
        p.setFont(labelFont);
        p.setPen(current ? t.textPrimary : t.textSecondary);
        p.drawText(QRect(segment * i + 2, boxY + box + labelGap,
                         segment - 4, height() - boxY - box - labelGap),
                   Qt::AlignHCenter | Qt::AlignTop | Qt::TextSingleLine,
                   p.fontMetrics().elidedText(steps_[i], Qt::ElideRight,
                                              segment - 8));
    }
}

VidStoreXResponsiveColumns::VidStoreXResponsiveColumns(QWidget *parent)
    : QWidget(parent) {
    setObjectName(QStringLiteral("advancedResponsiveColumns"));
    layout_ = new QBoxLayout(QBoxLayout::TopToBottom, this);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(vidstorex_ui::Spacing::Md);
    setProperty("layoutMode", QStringLiteral("stacked"));
}

void VidStoreXResponsiveColumns::addWidget(QWidget *widget,
                                           const int stretch) {
    layout_->addWidget(widget, stretch);
}

void VidStoreXResponsiveColumns::setBreakpoint(const int logicalPixels) {
    breakpoint_ = qMax(480, logicalPixels);
    updateDirection(width());
}

void VidStoreXResponsiveColumns::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    updateDirection(event->size().width());
}

void VidStoreXResponsiveColumns::updateDirection(const int availableWidth) {
    const bool shouldStack = availableWidth < breakpoint_;
    if (shouldStack == stacked_ &&
        layout_->direction() == (shouldStack
            ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight))
        return;
    stacked_ = shouldStack;
    layout_->setDirection(stacked_
        ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    setProperty("layoutMode", stacked_
        ? QStringLiteral("stacked") : QStringLiteral("columns"));
    updateGeometry();
}
