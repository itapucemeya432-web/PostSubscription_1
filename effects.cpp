#include "effects.h"

#include <QApplication>
#include <QBrush>
#include <QDialog>
#include <QEasingCurve>
#include <QElapsedTimer>
#include <QEvent>
#include <QFont>
#include <QFontMetricsF>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QHeaderView>
#include <QImage>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QCursor>
#include <algorithm>
#include <cmath>

namespace {
qreal smooth(qreal x)
{
    x = qBound(0.0, x, 1.0);
    return x * x * (3.0 - 2.0 * x);
}

qreal outBack(qreal x)
{
    x = qBound(0.0, x, 1.0);
    const qreal c1 = 1.70158;
    const qreal c3 = c1 + 1.0;
    return 1.0 + c3 * std::pow(x - 1.0, 3) + c1 * std::pow(x - 1.0, 2);
}
}

// ---------------------------------------------------------------- Theme

QColor Theme::milk() { return QColor(0xF1, 0xE9, 0xD9); }
QColor Theme::wine() { return QColor(0x70, 0x1C, 0x32); }

void Theme::apply(QApplication &app)
{
    QPalette pal;
    pal.setColor(QPalette::Window, milk());
    pal.setColor(QPalette::WindowText, QColor("#2d0a17"));
    pal.setColor(QPalette::Base, QColor("#FAF5EA"));
    pal.setColor(QPalette::AlternateBase, QColor("#F1E9D9"));
    pal.setColor(QPalette::Text, QColor("#2d0a17"));
    pal.setColor(QPalette::Button, QColor("#EDE2CF"));
    pal.setColor(QPalette::ButtonText, QColor("#2d0a17"));
    pal.setColor(QPalette::Highlight, wine());
    pal.setColor(QPalette::HighlightedText, milk());
    pal.setColor(QPalette::ToolTipBase, QColor("#FAF5EA"));
    pal.setColor(QPalette::ToolTipText, QColor("#2d0a17"));
    app.setPalette(pal);

    app.setStyleSheet(R"CSS(
QWidget { font-family: "Segoe UI"; font-size: 11pt; color: #2d0a17; }
QMainWindow { background: #F1E9D9; }
QDialog, QMessageBox { background: #F5EEE0; border-radius: 16px; }
QTabWidget { background: transparent; }
QTabWidget::pane { border: none; background: transparent; }
QTabBar { background: transparent; }
QTabBar::tab { background: transparent; color: rgba(112,28,50,200); padding: 9px 26px;
               margin: 0 4px 8px 4px; border-radius: 18px; font-weight: 600; }
QTabBar::tab:hover:!selected { background: rgba(112,28,50,24); }
QTabBar::tab:selected { background: #701C32; color: #F1E9D9; }
QTableWidget { background: transparent; alternate-background-color: rgba(112,28,50,14);
               selection-background-color: rgba(112,28,50,225); selection-color: #F1E9D9;
               border: none; gridline-color: transparent; outline: 0; }
QTableWidget::item { padding-left: 12px; border: none; }
QHeaderView { background: transparent; }
QHeaderView::section { background: transparent; color: rgba(112,28,50,220); font-weight: 700;
                       padding: 10px 12px; border: none; border-bottom: 2px solid rgba(112,28,50,190); }
QTableCornerButton::section { background: transparent; border: none; }
QPushButton { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #8d2a45, stop:1 #701C32);
              color: #F1E9D9; border: 1px solid rgba(255,255,255,110);
              border-radius: 12px; padding: 9px 26px; font-weight: 600; }
QPushButton:hover { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #a8365a, stop:1 #84223c); }
QPushButton:pressed { background: #55122a; }
QLineEdit { background: rgba(255,255,255,185); border: 1px solid rgba(112,28,50,90);
            border-radius: 12px; padding: 9px 14px; selection-background-color: #701C32;
            selection-color: #F1E9D9; }
QLineEdit:focus { border: 2px solid #701C32; }
QComboBox { background: rgba(255,255,255,185); border: 1px solid rgba(112,28,50,90);
            border-radius: 10px; padding: 6px 12px; }
QComboBox:focus { border: 2px solid #701C32; }
QComboBox QAbstractItemView { background: #FAF5EA; selection-background-color: #701C32;
                              selection-color: #F1E9D9; border: 1px solid #701C32; outline: 0; }
QSpinBox, QDoubleSpinBox, QDateEdit { background: rgba(255,255,255,185);
            border: 1px solid rgba(112,28,50,90); border-radius: 10px; padding: 6px 10px; }
QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus { border: 2px solid #701C32; }
QLabel { background: transparent; }
QStatusBar { background: transparent; }
QStatusBar::item { border: none; }
QToolTip { background: #FAF5EA; color: #2d0a17; border: 1px solid #701C32; padding: 5px; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 4px 2px; }
QScrollBar::handle:vertical { background: rgba(112,28,50,140); border-radius: 5px; min-height: 32px; }
QScrollBar::handle:vertical:hover { background: rgba(112,28,50,210); }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px 4px; }
QScrollBar::handle:horizontal { background: rgba(112,28,50,140); border-radius: 5px; min-width: 32px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QCalendarWidget QToolButton { background: rgba(255,255,255,160); border-radius: 8px; padding: 4px; }
QCalendarWidget QWidget#qt_calendar_navigationbar { background: transparent; }
)CSS");
}

// ---------------------------------------------------------------- Envelope

void paintEnvelope(QPainter &p, const QRectF &r, qreal reveal,
                   const QColor &stroke, const QColor &seal,
                   qreal fillAmount, qreal sealScale)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);

    const QPointF tip(r.center().x(), r.top() + r.height() * 0.58);
    QPainterPath outline;
    outline.moveTo(r.topLeft());
    outline.lineTo(tip);
    outline.lineTo(r.topRight());
    outline.lineTo(r.bottomRight());
    outline.lineTo(r.bottomLeft());
    outline.closeSubpath();

    if (fillAmount > 0.0) {
        QPainterPath body;
        body.addRoundedRect(r, r.width() * 0.04, r.width() * 0.04);
        QLinearGradient g(r.topLeft(), r.bottomRight());
        QColor a = stroke;
        a.setAlphaF(0.30 * fillAmount);
        QColor b = stroke;
        b.setAlphaF(0.08 * fillAmount);
        g.setColorAt(0.0, a);
        g.setColorAt(1.0, b);
        p.fillPath(body, g);
        QLinearGradient sheen(r.topLeft(), QPointF(r.left(), r.center().y()));
        sheen.setColorAt(0.0, QColor(255, 255, 255, int(90 * fillAmount)));
        sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.fillPath(body, sheen);
    }

    const qreal pw = qMax(2.0, r.width() * 0.035);
    if (reveal > 0.002) {
        const qreal L = outline.length() / pw + 2.0;
        QPen pen(stroke, pw, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        pen.setDashPattern({L, L});
        pen.setDashOffset((1.0 - qBound(0.0, reveal, 1.0)) * L);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawPath(outline);

        QColor soft = stroke;
        soft.setAlphaF(0.55 * qBound(0.0, (reveal - 0.6) / 0.4, 1.0));
        p.setPen(QPen(soft, pw * 0.6, Qt::SolidLine, Qt::RoundCap));
        const qreal my = r.top() + r.height() * 0.52;
        p.drawLine(r.bottomLeft() + QPointF(pw, -pw), QPointF(r.left() + r.width() * 0.38, my));
        p.drawLine(r.bottomRight() + QPointF(-pw, -pw), QPointF(r.right() - r.width() * 0.38, my));
    }

    if (sealScale > 0.01) {
        const qreal rad = r.width() * 0.12 * sealScale;
        QRadialGradient sg(tip - QPointF(rad * 0.3, rad * 0.3), rad * 1.4);
        sg.setColorAt(0.0, seal.lighter(150));
        sg.setColorAt(1.0, seal.darker(150));
        p.setPen(QPen(QColor(255, 255, 255, 120), pw * 0.3));
        p.setBrush(sg);
        p.drawEllipse(tip, rad, rad);
        p.setPen(QPen(QColor(241, 233, 217, 230), qMax(1.5, rad * 0.14), Qt::SolidLine, Qt::RoundCap));
        for (int k = -1; k <= 1; ++k) {
            const qreal y = tip.y() + k * rad * 0.34;
            const qreal half = rad * (k == 0 ? 0.52 : 0.40);
            p.drawLine(QPointF(tip.x() - half, y), QPointF(tip.x() + half, y));
        }
    }
    p.restore();
}

QIcon makeEnvelopeIcon()
{
    QPixmap pm(256, 256);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient bg(0, 0, 256, 256);
    bg.setColorAt(0.0, QColor("#9a2f4d"));
    bg.setColorAt(1.0, QColor("#4a0f21"));
    p.setPen(Qt::NoPen);
    p.setBrush(bg);
    p.drawRoundedRect(QRectF(8, 8, 240, 240), 56, 56);
    QLinearGradient sheen(0, 8, 0, 130);
    sheen.setColorAt(0.0, QColor(255, 255, 255, 70));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.setBrush(sheen);
    p.drawRoundedRect(QRectF(8, 8, 240, 130), 56, 56);
    paintEnvelope(p, QRectF(48, 78, 160, 106), 1.0, Theme::milk(), QColor(178, 58, 90), 1.0, 1.0);
    p.end();
    return QIcon(pm);
}

// ---------------------------------------------------------------- GlassCanvas

GlassCanvas::GlassCanvas(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent);

    QImage img(128, 128, QImage::Format_ARGB32);
    auto *rng = QRandomGenerator::global();
    for (int y = 0; y < 128; ++y) {
        for (int x = 0; x < 128; ++x) {
            const int a = rng->bounded(10, 70);
            img.setPixel(x, y, (rng->bounded(2) == 0) ? qRgba(255, 255, 255, a) : qRgba(112, 28, 50, a));
        }
    }
    m_grain = QPixmap::fromImage(img);

    m_clock.start();
    m_timer = new QTimer(this);
    m_timer->setInterval(16);
    connect(m_timer, &QTimer::timeout, this, &GlassCanvas::tick);
    m_timer->start();

    qApp->installEventFilter(this);
}

void GlassCanvas::setContent(QWidget *content)
{
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(64, 48, 64, 28);
    lay->addWidget(content);
}

void GlassCanvas::setActivePage(QWidget *page)
{
    m_page = page;
    update();
}

QRectF GlassCanvas::railRect() const
{
    return QRectF(52, 36, width() - 104, 58);
}

void GlassCanvas::resizeEvent(QResizeEvent *)
{
    update();
}

void GlassCanvas::tick()
{
    const qreal now = m_clock.elapsed() / 1000.0;
    const qreal dt = qBound(0.001, now - m_time, 0.1);
    m_time = now;

    for (auto &r : m_ripples)
        r.age += dt / 1.1;
    m_ripples.erase(std::remove_if(m_ripples.begin(), m_ripples.end(),
                                   [](const Ripple &r) { return r.age >= 1.0; }),
                    m_ripples.end());

    const QPointF target = QPointF(mapFromGlobal(QCursor::pos()));
    if (m_cursor.x() < -1500.0)
        m_cursor = target;
    else
        m_cursor += (target - m_cursor) * qMin(1.0, dt * 9.0);
    update();
}

bool GlassCanvas::eventFilter(QObject *obj, QEvent *ev)
{
    if (ev->type() == QEvent::MouseButtonPress) {
        auto *w = qobject_cast<QWidget *>(obj);
        if (w && w->window() == window()) {
            auto *me = static_cast<QMouseEvent *>(ev);
            const QPointF pos = QPointF(mapFromGlobal(me->globalPosition().toPoint()));
            m_ripples.append(Ripple{pos, 0.0});
        }
    }
    return false;
}

void GlassCanvas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF R = rect();
    p.fillRect(R, Theme::milk());

    struct Blob { qreal fx, fy, sx, sy, ph, rad; QColor c; };
    static const Blob blobs[] = {
        {0.20, 0.30, 0.35, 0.28, 0.0, 0.42, QColor(112, 28, 50, 185)},
        {0.80, 0.25, 0.30, 0.35, 1.7, 0.36, QColor(150, 45, 75, 155)},
        {0.55, 0.80, 0.40, 0.25, 3.1, 0.46, QColor(112, 28, 50, 175)},
        {0.10, 0.85, 0.25, 0.30, 4.4, 0.30, QColor(190, 80, 105, 135)},
        {0.90, 0.80, 0.33, 0.27, 5.6, 0.34, QColor(90, 18, 40, 165)},
    };
    const qreal big = qMax(R.width(), R.height());
    p.setPen(Qt::NoPen);
    for (const Blob &b : blobs) {
        const QPointF c(R.width() * (b.fx + 0.12 * std::sin(m_time * b.sx + b.ph)),
                        R.height() * (b.fy + 0.12 * std::cos(m_time * b.sy + b.ph * 1.3)));
        const qreal rad = big * b.rad * (1.0 + 0.08 * std::sin(m_time * 0.7 + b.ph));
        QRadialGradient g(c, rad);
        QColor c1 = b.c;
        c1.setAlpha(0);
        g.setColorAt(0.0, b.c);
        g.setColorAt(1.0, c1);
        p.setBrush(g);
        p.drawEllipse(c, rad, rad);
    }

    auto glass = [&](QPainter &pp, const QRectF &G, qreal rad, int alpha, bool grain) {
        QPainterPath path;
        path.addRoundedRect(G, rad, rad);
        for (int i = 0; i < 5; ++i) {
            QPainterPath s;
            s.addRoundedRect(G.adjusted(-i * 2, -i * 2 + 6, i * 2, i * 2 + 6), rad + i * 2, rad + i * 2);
            pp.fillPath(s, QColor(60, 8, 25, 12));
        }
        pp.fillPath(path, QColor(245, 239, 226, alpha));
        QLinearGradient sh(G.topLeft(), G.bottomRight());
        sh.setColorAt(0.0, QColor(255, 255, 255, 95));
        sh.setColorAt(0.45, QColor(255, 255, 255, 8));
        sh.setColorAt(1.0, QColor(112, 28, 50, 22));
        pp.fillPath(path, sh);
        if (grain) {
            pp.save();
            pp.setClipPath(path);
            pp.setOpacity(0.18);
            pp.drawTiledPixmap(G.toRect(), m_grain);
            pp.restore();
        }
        QPainterPath inner;
        inner.addRoundedRect(G.adjusted(2.5, 2.5, -2.5, -2.5), rad - 2.5, rad - 2.5);
        const QPainterPath ring = path.subtracted(inner);
        QLinearGradient rim(G.topLeft(), G.bottomRight());
        rim.setColorAt(0.0, QColor(255, 255, 255, 210));
        rim.setColorAt(1.0, QColor(112, 28, 50, 130));
        pp.fillPath(ring, rim);
        QRadialGradient spec(m_cursor, 300);
        spec.setColorAt(0.0, QColor(255, 255, 255, 230));
        spec.setColorAt(0.4, QColor(255, 250, 240, 120));
        spec.setColorAt(1.0, QColor(255, 255, 255, 0));
        pp.fillPath(ring, spec);
    };

    glass(p, railRect(), 29.0, 200, false);

    if (m_page && m_page->isVisible()) {
        const QRectF pageRect(QPointF(m_page->mapTo(this, QPoint(0, 0))), QSizeF(m_page->size()));
        QRectF card = pageRect.adjusted(-16, -12, 16, 12);
        if (card.top() < railRect().bottom() - 6.0)
            card.setTop(railRect().bottom() - 6.0);
        if (card.bottom() > height() - 40.0)
            card.setBottom(height() - 40.0);

        glass(p, card, 28.0, 215, true);

        p.save();
        QPainterPath path;
        path.addRoundedRect(card, 28.0, 28.0);
        p.setClipPath(path);
        QRadialGradient spot(m_cursor, 300);
        spot.setColorAt(0.0, QColor(255, 255, 255, 55));
        spot.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.fillRect(card, spot);
        for (const Ripple &r : m_ripples) {
            const qreal a = 1.0 - r.age;
            const qreal rr = 20.0 + r.age * 420.0;
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(255, 255, 255, int(160 * a)), 1.0 + 3.0 * a));
            p.drawEllipse(r.center, rr, rr);
            p.setPen(QPen(QColor(112, 28, 50, int(60 * a)), 1.5));
            p.drawEllipse(r.center, rr * 0.72, rr * 0.72);
        }
        p.restore();
    }
}

// ---------------------------------------------------------------- SplashOverlay

SplashOverlay::SplashOverlay(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    parent->installEventFilter(this);

    m_anim = new QVariantAnimation(this);
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->setDuration(4200);
    m_anim->setEasingCurve(QEasingCurve::Linear);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_t = v.toReal();
        if (!m_revealSent && m_t >= 0.84) {
            m_revealSent = true;
            setAttribute(Qt::WA_TransparentForMouseEvents, true);
            emit revealStarted();
        }
        update();
    });
    connect(m_anim, &QVariantAnimation::finished, this, [this]() {
        emit finished();
        hide();
        deleteLater();
    });
}

void SplashOverlay::start()
{
    setGeometry(parentWidget()->rect());
    raise();
    show();
    setFocus();
    m_anim->start();
}

void SplashOverlay::skip()
{
    if (m_t < 0.84)
        m_anim->setCurrentTime(int(m_anim->duration() * 0.84));
}

void SplashOverlay::keyPressEvent(QKeyEvent *) { skip(); }
void SplashOverlay::mousePressEvent(QMouseEvent *) { skip(); }

bool SplashOverlay::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == parentWidget() && ev->type() == QEvent::Resize)
        setGeometry(parentWidget()->rect());
    return false;
}

void SplashOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    const qreal t = m_t;
    const QRectF R = rect();
    const qreal w = R.width();
    const qreal h = R.height();
    const QPointF mid(w / 2.0, h / 2.0);
    const QPointF c(w / 2.0, h * 0.42);
    const qreal s = qMin(w, h) * 0.30;
    const QRectF env(c.x() - s * 0.65, c.y() - s * 0.42, s * 1.3, s * 0.84);
    auto seg = [t](qreal a, qreal b) { return smooth((t - a) / (b - a)); };

    const qreal rv = seg(0.84, 1.0);
    if (rv > 0.0) {
        QPainterPath region;
        region.addRect(R);
        QPainterPath hole;
        const qreal rr = rv * std::hypot(w, h) / 2.0 * 1.05;
        hole.addEllipse(mid, rr, rr);
        p.setClipPath(region.subtracted(hole));
    }

    QRadialGradient bg(mid, std::hypot(w, h) / 2.0);
    bg.setColorAt(0.0, QColor("#8a2742"));
    bg.setColorAt(1.0, QColor("#3a0c1a"));
    p.fillRect(R, bg);

    const qreal ra = seg(0.0, 0.25);
    p.setBrush(Qt::NoBrush);
    QPen r1(QColor(241, 233, 217, int(80 * ra)), 2.0);
    r1.setDashPattern({1.5, 9.0});
    r1.setDashOffset(t * 120.0);
    p.setPen(r1);
    p.drawEllipse(c, s * 1.25, s * 1.25);
    QPen r2(QColor(241, 233, 217, int(50 * ra)), 2.0);
    r2.setDashPattern({6.0, 14.0});
    r2.setDashOffset(-t * 90.0);
    p.setPen(r2);
    p.drawEllipse(c, s * 1.5, s * 1.5);

    paintEnvelope(p, env, seg(0.06, 0.42), Theme::milk(), QColor(178, 58, 90),
                  seg(0.30, 0.50), outBack(seg(0.44, 0.58)));

    const qreal fl = seg(0.42, 0.70);
    if (fl > 0.0) {
        const qreal level = (h + 60.0) - fl * (h + 160.0);
        auto wave = [&](qreal lvl, qreal amp, qreal ph) {
            QPainterPath path;
            path.moveTo(-10, h + 10);
            for (qreal x = -10; x <= w + 10; x += 12)
                path.lineTo(x, lvl + amp * (std::sin(x / 120.0 + ph) + 0.5 * std::sin(x / 53.0 - ph * 1.3)));
            path.lineTo(w + 10, h + 10);
            path.closeSubpath();
            return path;
        };
        p.setPen(Qt::NoPen);
        p.fillPath(wave(level - 34.0, 22.0, t * 24.0 + 1.0), QColor(190, 80, 105));
        const QPainterPath front = wave(level, 20.0, t * 24.0);
        p.fillPath(front, Theme::milk());

        p.save();
        p.setClipPath(front, Qt::IntersectClip);
        paintEnvelope(p, env, 1.0, Theme::wine(), Theme::wine(), 1.0, 1.0);
        p.restore();
    }

    const QString title = QStringLiteral("Почтовое отделение");
    const qreal tp = seg(0.62, 0.80);
    if (tp > 0.0) {
        QFont f("Segoe UI");
        f.setPixelSize(int(h * 0.06));
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        const QFontMetricsF fm(f);
        const qreal total = fm.horizontalAdvance(title);
        const qreal x0 = w / 2.0 - total / 2.0;
        const qreal y = env.bottom() + h * 0.13;
        const int n = title.size();
        for (int i = 0; i < n; ++i) {
            const qreal lp = qBound(0.0, (tp * (n + 3) - i) / 3.0, 1.0);
            p.setPen(QColor(112, 28, 50, int(255 * lp)));
            p.drawText(QPointF(x0 + fm.horizontalAdvance(title.left(i)), y + (1.0 - lp) * h * 0.03),
                       QString(title[i]));
        }
        const qreal lw = total * seg(0.70, 0.84);
        p.setPen(QPen(QColor(112, 28, 50, 200), 2.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(w / 2.0 - lw / 2.0, y + h * 0.018), QPointF(w / 2.0 + lw / 2.0, y + h * 0.018));

        const qreal sp = seg(0.74, 0.86);
        QFont f2("Segoe UI");
        f2.setPixelSize(int(h * 0.024));
        f2.setLetterSpacing(QFont::AbsoluteSpacing, h * 0.004);
        p.setFont(f2);
        p.setPen(QColor(112, 28, 50, int(190 * sp)));
        p.drawText(QRectF(0, y + h * 0.03, w, h * 0.05), Qt::AlignHCenter | Qt::AlignTop,
                   QStringLiteral("управление подписками"));
    }

    if (rv > 0.0 && rv < 1.0) {
        p.setClipping(false);
        const qreal rr = rv * std::hypot(w, h) / 2.0 * 1.05;
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(112, 28, 50, int(255 * (1.0 - rv))), 1.0 + 7.0 * (1.0 - rv)));
        p.drawEllipse(mid, rr, rr);
    }
}

// ---------------------------------------------------------------- UiFx

UiFx::UiFx(QObject *parent)
    : QObject(parent)
{
}

void UiFx::cascade(QTableWidget *t)
{
    const int n = t->rowCount();
    if (n == 0)
        return;
    const int base = t->verticalHeader()->defaultSectionSize();
    const qreal stag = 0.65;
    auto *a = new QVariantAnimation(t);
    a->setStartValue(0.0);
    a->setEndValue(1.0);
    a->setDuration(qMin(1500, 350 + n * 60));
    QObject::connect(a, &QVariantAnimation::valueChanged, t, [=](const QVariant &v) {
        const qreal x = v.toReal();
        for (int r = 0; r < t->rowCount(); ++r) {
            const qreal lp = qBound(0.0, (x - stag * r / qMax(1, n)) / (1.0 - stag), 1.0);
            t->setRowHeight(r, qMax(0, int(base * outBack(lp))));
        }
    });
    QObject::connect(a, &QVariantAnimation::finished, t, [=]() {
        for (int r = 0; r < t->rowCount(); ++r)
            t->setRowHeight(r, base);
    });
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

void UiFx::cascadeCurrent(QTabWidget *tabs)
{
    if (QWidget *page = tabs->currentWidget()) {
        const auto tables = page->findChildren<QTableWidget *>();
        for (QTableWidget *t : tables)
            cascade(t);
    }
}

void UiFx::attachTabs(QTabWidget *tabs)
{
    connect(tabs, &QTabWidget::currentChanged, tabs, [tabs](int i) {
        QWidget *page = tabs->widget(i);
        if (!page)
            return;
        auto *eff = new QGraphicsOpacityEffect(page);
        eff->setOpacity(0.0);
        page->setGraphicsEffect(eff);
        QPointer<QGraphicsOpacityEffect> guard(eff);
        auto *a = new QVariantAnimation(page);
        a->setStartValue(0.0);
        a->setEndValue(1.0);
        a->setDuration(340);
        a->setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(a, &QVariantAnimation::valueChanged, page, [guard](const QVariant &v) {
            if (guard)
                guard->setOpacity(v.toReal());
        });
        QObject::connect(a, &QVariantAnimation::finished, page, [page]() {
            page->setGraphicsEffect(nullptr);
        });
        a->start(QAbstractAnimation::DeleteWhenStopped);

        auto *mw = qobject_cast<QMainWindow *>(page->window());
        auto *canvas = mw ? qobject_cast<GlassCanvas *>(mw->centralWidget()) : nullptr;
        if (canvas)
            canvas->setActivePage(page);

        const auto tables = page->findChildren<QTableWidget *>();
        for (QTableWidget *t : tables)
            UiFx::cascade(t);
    });
}

void UiFx::glow(QPushButton *b, bool on)
{
    auto *e = qobject_cast<QGraphicsDropShadowEffect *>(b->graphicsEffect());
    if (!e)
        return;
    const auto olds = e->findChildren<QVariantAnimation *>();
    for (auto *o : olds) {
        o->stop();
        o->deleteLater();
    }
    const qreal from = e->blurRadius() / 36.0;
    auto *a = new QVariantAnimation(e);
    a->setStartValue(from);
    a->setEndValue(on ? 1.0 : 0.0);
    a->setDuration(260);
    a->setEasingCurve(QEasingCurve::OutCubic);
    QPointer<QGraphicsDropShadowEffect> guard(e);
    connect(a, &QVariantAnimation::valueChanged, e, [guard](const QVariant &v) {
        if (!guard)
            return;
        const qreal k = v.toReal();
        guard->setBlurRadius(36.0 * k);
        guard->setColor(QColor(178, 58, 90, int(220 * k)));
    });
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

void UiFx::popDialog(QDialog *d)
{
    d->setProperty("fxShown", true);

    QWidget *parentWindow = d->parentWidget() ? d->parentWidget()->window()
                                              : QApplication::activeWindow();
    const QPoint endPos = parentWindow
                              ? parentWindow->geometry().center() - QPoint(d->width() / 2, d->height() / 2)
                              : d->pos();

    const QPoint start = m_lastClick.isNull()
                             ? endPos + QPoint(0, 60)
                             : m_lastClick - QPoint(d->width() / 2, d->height() / 2);

    d->setWindowOpacity(0.0);
    d->move(start);

    auto *pa = new QPropertyAnimation(d, "pos", d);
    pa->setDuration(480);
    pa->setStartValue(start);
    pa->setEndValue(endPos);
    pa->setEasingCurve(QEasingCurve::OutCubic);

    auto *oa = new QPropertyAnimation(d, "windowOpacity", d);
    oa->setDuration(320);
    oa->setStartValue(0.0);
    oa->setEndValue(1.0);

    pa->start(QAbstractAnimation::DeleteWhenStopped);
    oa->start(QAbstractAnimation::DeleteWhenStopped);
}

bool UiFx::eventFilter(QObject *obj, QEvent *ev)
{
    switch (ev->type()) {
    case QEvent::MouseButtonPress:
        m_lastClick = static_cast<QMouseEvent *>(ev)->globalPosition().toPoint();
        break;
    case QEvent::Show:
        if (auto *b = qobject_cast<QPushButton *>(obj)) {
            if (!b->graphicsEffect()) {
                auto *e = new QGraphicsDropShadowEffect(b);
                e->setOffset(0, 4);
                e->setBlurRadius(0);
                e->setColor(QColor(178, 58, 90, 0));
                b->setGraphicsEffect(e);
            }
        } else if (auto *d = qobject_cast<QDialog *>(obj)) {
            if (d->isWindow() && !d->property("fxShown").toBool())
                popDialog(d);
        }
        break;
    case QEvent::Enter:
        if (auto *b = qobject_cast<QPushButton *>(obj))
            glow(b, true);
        break;
    case QEvent::Leave:
        if (auto *b = qobject_cast<QPushButton *>(obj))
            glow(b, false);
        break;
    case QEvent::KeyPress: {
        if (QApplication::activeModalWidget())
            break;
        auto *ke = static_cast<QKeyEvent *>(ev);
        if (ke->key() != Qt::Key_F11 && ke->key() != Qt::Key_Escape)
            break;
        QWidget *win = QApplication::activeWindow();
        if (!qobject_cast<QMainWindow *>(win))
            break;
        if (win->isFullScreen()) {
            win->showMaximized();
            return true;
        }
        if (ke->key() == Qt::Key_F11) {
            win->showFullScreen();
            return true;
        }
        break;
    }
    default:
        break;
    }
    return QObject::eventFilter(obj, ev);
}
