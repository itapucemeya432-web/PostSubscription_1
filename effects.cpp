#include "effects.h"

#include <QEasingCurve>
#include <QEvent>
#include <QFont>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>
#include <QVariantAnimation>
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

QColor Theme::milk() { return QColor(0xF1, 0xE9, 0xD9); }
QColor Theme::wine() { return QColor(0x70, 0x1C, 0x32); }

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