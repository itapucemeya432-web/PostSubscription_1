#include "macui.h"

#include <QApplication>
#include <QFormLayout>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QParallelAnimationGroup>
#include <QPixmap>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSequentialAnimationGroup>
#include <QShowEvent>
#include <QStyleHints>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

namespace Mac {

void applyPalette(QApplication &app)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
#endif
    QPalette pal;
    pal.setColor(QPalette::Window, QColor("#1a0a10"));
    pal.setColor(QPalette::WindowText, QColor("#f3eef0"));
    pal.setColor(QPalette::Base, QColor("#240d15"));
    pal.setColor(QPalette::AlternateBase, QColor("#2a1019"));
    pal.setColor(QPalette::Text, QColor("#f3eef0"));
    pal.setColor(QPalette::Button, QColor("#2a1019"));
    pal.setColor(QPalette::ButtonText, QColor("#e8ebf0"));
    pal.setColor(QPalette::Highlight, QColor("#8fd3f4"));
    pal.setColor(QPalette::HighlightedText, QColor("#2a0612"));
    pal.setColor(QPalette::PlaceholderText, QColor("#8f7480"));
    pal.setColor(QPalette::ToolTipBase, QColor("#2a1019"));
    pal.setColor(QPalette::ToolTipText, QColor("#e8ebf0"));
    app.setPalette(pal);
}

QString styleSheet()
{
    return QStringLiteral(R"CSS(
QWidget { font-family: "Segoe UI Variable Text", "Segoe UI", "Helvetica Neue", sans-serif; font-size: 10pt; color: #f3eef0; }
QMainWindow, QDialog { background: #1a0a10; }
#sidebar { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2a0c16, stop:1 #12060b);
           border-right: 1px solid #5a2433; }
#appTitle, #pageTitle, #sectionTitle, #cardValue, #emptyTitle {
    font-family: "Palatino Linotype", "Georgia", "Cambria", serif; }
#appTitle { font-size: 18pt; font-weight: 700; color: #dfe3e9; padding: 24px 18px 10px 18px; background: transparent; }
QListWidget#nav { background: transparent; border: none; outline: none; padding: 6px 12px; }
QListWidget#nav::item { padding: 10px 14px; border-radius: 10px; margin: 3px 0; color: #d9dde3; }
QListWidget#nav::item:hover { background: rgba(191, 233, 255, 0.10); }
QListWidget#nav::item:selected { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #d6f0ff, stop:1 #8fd3f4);
                                 color: #2a0612; font-weight: 600; }
#pageTitle { font-size: 26pt; font-weight: 700; color: #f3eef0; background: transparent; }
#sectionTitle { font-size: 14pt; font-weight: 600; color: #bfe9ff; background: transparent; }
#card { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #34121f, stop:1 #240d15);
        border: 1px solid #6a2a3c; border-radius: 16px; }
#cardTitle { color: #b79aa5; font-size: 9pt; background: transparent; }
#cardValue { font-size: 24pt; font-weight: 700; color: #bfe9ff; background: transparent; }
#emptyTitle { font-size: 15pt; font-weight: 600; color: #dfe3e9; background: transparent; }
#emptySub { color: #b79aa5; background: transparent; }
#emptyIcon { font-size: 38pt; color: #8fd3f4; background: transparent; }
QTableWidget { background: #240d15; alternate-background-color: #2a1019; border: 1px solid #5a2433;
               border-radius: 14px; selection-background-color: #5a1f33; selection-color: #e6f6ff; outline: none; }
QTableWidget::item { padding: 6px; border: none; }
QHeaderView::section { background: #2e1019; color: #bfe9ff; padding: 10px; border: none;
                       border-bottom: 1px solid #6a2a3c; font-weight: 600; }
QPushButton { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3b1826, stop:1 #2a1019);
              border: 1px solid #a3abb8; border-radius: 10px; padding: 8px 18px; color: #e8ebf0; }
QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4d2031, stop:1 #35141f);
                    border: 1px solid #e3e7ec; }
QPushButton:pressed { background: #1f0a12; }
QPushButton[primary="true"] { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #d8245a, stop:1 #8f0f34);
                              border: 1px solid #e3e7ec; color: #ffffff; font-weight: 600; }
QPushButton[primary="true"]:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ee3270, stop:1 #a8123c); }
QPushButton[primary="true"]:pressed { background: #7a0c2b; }
QPushButton[danger="true"] { color: #ff8aa6; border: 1px solid #8a3550; }
QLineEdit, QComboBox, QAbstractSpinBox, QDateEdit { background: #1d0910; border: 1px solid #6a2a3c;
               border-radius: 10px; padding: 7px 12px; min-height: 22px; color: #f3eef0;
               selection-background-color: #8fd3f4; selection-color: #2a0612; }
QLineEdit:focus, QComboBox:focus, QAbstractSpinBox:focus, QDateEdit:focus { border: 2px solid #8fd3f4; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { width: 0px; border: none; }
QComboBox::drop-down, QDateEdit::drop-down { border: none; width: 26px; }
QComboBox QAbstractItemView { background: #240d15; border: 1px solid #6a2a3c; outline: none; padding: 4px;
                              selection-background-color: #8fd3f4; selection-color: #2a0612; }
QCalendarWidget QWidget { background: #240d15; color: #f3eef0; }
QCalendarWidget QAbstractItemView { selection-background-color: #8fd3f4; selection-color: #2a0612; }
QLabel#formError { color: #ff8aa6; background: transparent; }
QMessageBox { background: #1a0a10; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #6a2a3c; border-radius: 4px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #8fd3f4; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
QToolTip { background: #2a1019; color: #e8ebf0; border: 1px solid #a3abb8; padding: 4px; }
)CSS");
}

static QPixmap iconPixmap(int s)
{
    QPixmap pm(s, s);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);

    const qreal m = s * 0.06;
    const QRectF r(m, m, s - 2 * m, s - 2 * m);
    const qreal rad = s * 0.22;

    QLinearGradient bg(r.topLeft(), r.bottomRight());
    bg.setColorAt(0.0, QColor("#c0194a"));
    bg.setColorAt(1.0, QColor("#3a0715"));
    QLinearGradient chrome(r.topLeft(), r.bottomLeft());
    chrome.setColorAt(0.0, QColor("#f7f9fb"));
    chrome.setColorAt(0.5, QColor("#8f97a3"));
    chrome.setColorAt(1.0, QColor("#e6e9ee"));
    p.setBrush(bg);
    p.setPen(QPen(QBrush(chrome), s * 0.035));
    p.drawRoundedRect(r, rad, rad);

    QPainterPath clip;
    clip.addRoundedRect(r, rad, rad);
    p.setClipPath(clip);
    p.fillRect(QRectF(r.left(), r.top(), r.width(), r.height() * 0.45), QColor(255, 255, 255, 28));
    p.setClipping(false);

    const QRectF e(s * 0.22, s * 0.32, s * 0.56, s * 0.40);
    QLinearGradient ice(e.topLeft(), e.bottomRight());
    ice.setColorAt(0.0, QColor("#ecf9ff"));
    ice.setColorAt(1.0, QColor("#8fd3f4"));
    p.setBrush(ice);
    p.setPen(QPen(QColor("#d9dde3"), s * 0.02));
    p.drawRoundedRect(e, s * 0.04, s * 0.04);

    const QPointF tip(e.center().x(), e.top() + e.height() * 0.58);
    QPainterPath flap;
    flap.moveTo(e.topLeft());
    flap.lineTo(tip);
    flap.lineTo(e.topRight());
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#5f7a8c"), s * 0.025, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(flap);

    p.setBrush(QColor("#c0194a"));
    p.setPen(QPen(QColor("#e6e9ee"), s * 0.015));
    p.drawEllipse(tip, s * 0.055, s * 0.055);
    return pm;
}

QIcon appIcon()
{
    QIcon icon;
    for (int s : {16, 24, 32, 48, 64, 128, 256})
        icon.addPixmap(iconPixmap(s));
    return icon;
}

void fadeIn(QWidget *w, int ms, int slide)
{
    if (!w)
        return;
    auto *eff = new QGraphicsOpacityEffect(w);
    eff->setOpacity(0.0);
    w->setGraphicsEffect(eff);
    auto *a = new QPropertyAnimation(eff, "opacity", w);
    a->setDuration(ms);
    a->setStartValue(0.0);
    a->setEndValue(1.0);
    a->setEasingCurve(QEasingCurve::OutCubic);
    QPointer<QWidget> guard(w);
    QObject::connect(a, &QPropertyAnimation::finished, w, [guard, eff]() {
        QTimer::singleShot(0, guard.data(), [guard, eff]() {
            if (guard && guard->graphicsEffect() == eff)
                guard->setGraphicsEffect(nullptr);
        });
    });
    a->start(QAbstractAnimation::DeleteWhenStopped);

    if (slide > 0) {
        const QPoint end = w->pos();
        auto *m = new QPropertyAnimation(w, "pos", w);
        m->setDuration(ms);
        m->setStartValue(end + QPoint(0, slide));
        m->setEndValue(end);
        m->setEasingCurve(QEasingCurve::OutCubic);
        m->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void shadow(QWidget *w)
{
    auto *s = new QGraphicsDropShadowEffect(w);
    s->setBlurRadius(34);
    s->setOffset(0, 6);
    s->setColor(QColor(214, 32, 79, 55));
    w->setGraphicsEffect(s);
}

void toast(QWidget *anyChild, const QString &text)
{
    QWidget *win = anyChild->window();
    auto *l = new QLabel(text, win);
    l->setStyleSheet("background: rgba(58, 15, 28, 245); color: #cfefff; border: 1px solid #8fd3f4;"
                     " border-radius: 16px; padding: 11px 24px; font-weight: 600;");
    l->adjustSize();
    const QPoint endPos((win->width() - l->width()) / 2, win->height() - l->height() - 32);
    const QPoint startPos(endPos.x(), endPos.y() + 30);
    l->move(startPos);
    auto *eff = new QGraphicsOpacityEffect(l);
    eff->setOpacity(0.0);
    l->setGraphicsEffect(eff);
    l->show();
    l->raise();

    auto *group = new QSequentialAnimationGroup(l);
    auto *in = new QParallelAnimationGroup;
    auto *a1 = new QPropertyAnimation(eff, "opacity");
    a1->setDuration(350);
    a1->setStartValue(0.0);
    a1->setEndValue(1.0);
    a1->setEasingCurve(QEasingCurve::OutCubic);
    auto *a2 = new QPropertyAnimation(l, "pos");
    a2->setDuration(520);
    a2->setStartValue(startPos);
    a2->setEndValue(endPos);
    a2->setEasingCurve(QEasingCurve::OutBack);
    in->addAnimation(a1);
    in->addAnimation(a2);
    group->addAnimation(in);
    group->addPause(1900);
    auto *out = new QPropertyAnimation(eff, "opacity");
    out->setDuration(480);
    out->setStartValue(1.0);
    out->setEndValue(0.0);
    out->setEasingCurve(QEasingCurve::InOutCubic);
    group->addAnimation(out);
    QObject::connect(group, &QSequentialAnimationGroup::finished, l, &QLabel::deleteLater);
    group->start();
}

} // namespace Mac

ButtonFx::ButtonFx(QPushButton *b) : QObject(b), m_b(b)
{
    const bool primary = b->property("primary").toBool();
    m_fx = new QGraphicsDropShadowEffect(b);
    m_fx->setOffset(0, 0);
    m_fx->setBlurRadius(0);
    m_fx->setColor(primary ? QColor(238, 50, 112, 210) : QColor(143, 211, 244, 180));
    b->setGraphicsEffect(m_fx);
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(380);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &v) { m_fx->setBlurRadius(v.toReal()); });
    b->installEventFilter(this);
}

void ButtonFx::install(QPushButton *b) { new ButtonFx(b); }

void ButtonFx::animateTo(qreal blur)
{
    m_anim->stop();
    m_anim->setStartValue(m_fx->blurRadius());
    m_anim->setEndValue(blur);
    m_anim->start();
}

bool ButtonFx::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == m_b) {
        switch (ev->type()) {
        case QEvent::Enter: animateTo(30); break;
        case QEvent::Leave: animateTo(0); break;
        case QEvent::MouseButtonPress: animateTo(12); break;
        case QEvent::MouseButtonRelease: animateTo(m_b->underMouse() ? 30 : 0); break;
        default: break;
        }
    }
    return false;
}

FadeStack::FadeStack(QWidget *parent) : QStackedWidget(parent) {}

void FadeStack::slideTo(int index)
{
    if (index == currentIndex() || index < 0 || index >= count())
        return;
    setCurrentIndex(index);
    Mac::fadeIn(currentWidget(), 560, 30);
}

StatCard::StatCard(const QString &title, const QString &suffix, int decimals, QWidget *parent)
    : QFrame(parent), m_suffix(suffix), m_decimals(decimals)
{
    setObjectName("card");
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(20, 16, 20, 18);
    lay->setSpacing(4);
    auto *t = new QLabel(title);
    t->setObjectName("cardTitle");
    m_value = new QLabel(QStringLiteral("0") + suffix);
    m_value->setObjectName("cardValue");
    lay->addWidget(t);
    lay->addWidget(m_value);
    Mac::shadow(this);

    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(1200);
    m_anim->setEasingCurve(QEasingCurve::OutExpo);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_current = v.toDouble();
        m_value->setText(QString::number(m_current, 'f', m_decimals) + m_suffix);
    });
}

void StatCard::setNumber(double value)
{
    m_anim->stop();
    m_anim->setStartValue(m_current);
    m_anim->setEndValue(value);
    m_anim->start();
}

DonutChart::DonutChart(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(380, 200);
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(1500);
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_t = v.toReal();
        update();
    });
}

void DonutChart::setValues(int active, int notStarted, int expired)
{
    m_v[0] = active;
    m_v[1] = notStarted;
    m_v[2] = expired;
    m_anim->stop();
    m_anim->start();
}

void DonutChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor cols[3] = {QColor("#8fd3f4"), QColor("#c9ced6"), QColor("#d6245a")};
    const QString names[3] = {QStringLiteral("Действует"), QStringLiteral("Не началась"), QStringLiteral("Истекла")};

    const qreal side = qMin<qreal>(width() * 0.45, height() - 28);
    const qreal pw = 20;
    const QRectF r(20, (height() - side) / 2, side, side);
    const QRectF ring = r.adjusted(pw / 2, pw / 2, -pw / 2, -pw / 2);
    const int total = m_v[0] + m_v[1] + m_v[2];

    QPen pen(QColor("#3a1824"), pw);
    pen.setCapStyle(Qt::FlatCap);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(ring);

    if (total > 0) {
        int start = 90 * 16;
        for (int i = 0; i < 3; ++i) {
            if (m_v[i] == 0)
                continue;
            const int span = -int(5760.0 * m_v[i] / total * m_t);
            pen.setColor(cols[i]);
            p.setPen(pen);
            p.drawArc(ring, start, span);
            start += span;
        }
    }

    p.setPen(QColor("#f3eef0"));
    QFont f = font();
    f.setPointSize(22);
    f.setBold(true);
    p.setFont(f);
    p.drawText(r, Qt::AlignCenter, QString::number(int(total * m_t + 0.5)));

    QFont lf = font();
    lf.setPointSize(10);
    p.setFont(lf);
    const qreal x = r.right() + 32;
    for (int i = 0; i < 3; ++i) {
        const qreal y = r.center().y() - 30 + i * 30;
        p.setPen(Qt::NoPen);
        p.setBrush(cols[i]);
        p.drawEllipse(QPointF(x + 5, y), 5, 5);
        p.setPen(QColor("#e8ebf0"));
        p.drawText(QPointF(x + 20, y + 5), QStringLiteral("%1 — %2").arg(names[i]).arg(m_v[i]));
    }
}

EmptyState::EmptyState(QWidget *parent) : QWidget(parent)
{
    auto *lay = new QVBoxLayout(this);
    lay->setAlignment(Qt::AlignCenter);
    lay->setSpacing(6);
    auto *icon = new QLabel(QStringLiteral("◌"));
    icon->setObjectName("emptyIcon");
    icon->setAlignment(Qt::AlignCenter);
    m_title = new QLabel;
    m_title->setObjectName("emptyTitle");
    m_title->setAlignment(Qt::AlignCenter);
    m_sub = new QLabel;
    m_sub->setObjectName("emptySub");
    m_sub->setAlignment(Qt::AlignCenter);
    lay->addStretch();
    lay->addWidget(icon);
    lay->addWidget(m_title);
    lay->addWidget(m_sub);
    lay->addStretch();
}

void EmptyState::setTexts(const QString &title, const QString &subtitle)
{
    m_title->setText(title);
    m_sub->setText(subtitle);
}

Sheet::Sheet(QWidget *parent, const QString &title, const QString &okText) : QDialog(parent)
{
    setWindowTitle(title);
    setModal(true);
    setMinimumWidth(480);
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(30, 26, 30, 24);
    lay->setSpacing(16);
    auto *t = new QLabel(title);
    t->setObjectName("sectionTitle");
    lay->addWidget(t);

    m_form = new QFormLayout;
    m_form->setHorizontalSpacing(18);
    m_form->setVerticalSpacing(12);
    m_form->setLabelAlignment(Qt::AlignLeft);
    lay->addLayout(m_form);

    m_err = new QLabel;
    m_err->setObjectName("formError");
    m_err->setWordWrap(true);
    m_err->hide();
    lay->addWidget(m_err);

    auto *row = new QHBoxLayout;
    row->addStretch();
    auto *cancel = new QPushButton(QStringLiteral("Отмена"));
    auto *ok = new QPushButton(okText);
    ok->setProperty("primary", true);
    ok->setDefault(true);
    cancel->setCursor(Qt::PointingHandCursor);
    ok->setCursor(Qt::PointingHandCursor);
    ButtonFx::install(cancel);
    ButtonFx::install(ok);
    row->addWidget(cancel);
    row->addWidget(ok);
    lay->addLayout(row);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
}

void Sheet::accept()
{
    if (m_validator) {
        const QString e = m_validator();
        if (!e.isEmpty()) {
            m_err->setText(e);
            m_err->show();
            shake();
            return;
        }
    }
    QDialog::accept();
}

void Sheet::done(int r)
{
    if (m_closing) {
        QDialog::done(r);
        return;
    }
    m_closing = true;
    auto *a = new QPropertyAnimation(this, "windowOpacity", this);
    a->setDuration(260);
    a->setStartValue(windowOpacity());
    a->setEndValue(0.0);
    a->setEasingCurve(QEasingCurve::InOutCubic);
    connect(a, &QPropertyAnimation::finished, this, [this, r]() { QDialog::done(r); });
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

void Sheet::showEvent(QShowEvent *e)
{
    QDialog::showEvent(e);
    setWindowOpacity(0.0);
    auto *a = new QPropertyAnimation(this, "windowOpacity", this);
    a->setDuration(460);
    a->setStartValue(0.0);
    a->setEndValue(1.0);
    a->setEasingCurve(QEasingCurve::OutCubic);
    const QPoint p = pos();
    auto *m = new QPropertyAnimation(this, "pos", this);
    m->setDuration(560);
    m->setStartValue(p + QPoint(0, -34));
    m->setEndValue(p);
    m->setEasingCurve(QEasingCurve::OutCubic);
    a->start(QAbstractAnimation::DeleteWhenStopped);
    m->start(QAbstractAnimation::DeleteWhenStopped);
}

void Sheet::shake()
{
    const QPoint p = pos();
    auto *a = new QPropertyAnimation(this, "pos", this);
    a->setDuration(420);
    a->setKeyValueAt(0.0, p);
    a->setKeyValueAt(0.2, p + QPoint(-10, 0));
    a->setKeyValueAt(0.4, p + QPoint(10, 0));
    a->setKeyValueAt(0.6, p + QPoint(-6, 0));
    a->setKeyValueAt(0.8, p + QPoint(6, 0));
    a->setKeyValueAt(1.0, p);
    a->start(QAbstractAnimation::DeleteWhenStopped);
}