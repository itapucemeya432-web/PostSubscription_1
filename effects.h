#pragma once
#include <QWidget>
#include <QObject>
#include <QIcon>
#include <QColor>
#include <QPointF>
#include <QPoint>
#include <QRectF>
#include <QPixmap>
#include <QPointer>
#include <QVector>
#include <QElapsedTimer>

class QApplication;
class QTabWidget;
class QTableWidget;
class QTimer;
class QVariantAnimation;
class QPainter;
class QPushButton;
class QDialog;

namespace Theme {
QColor milk();
QColor wine();
void apply(QApplication &app);
}

QIcon makeEnvelopeIcon();
void paintEnvelope(QPainter &p, const QRectF &r, qreal reveal,
                   const QColor &stroke, const QColor &seal,
                   qreal fillAmount, qreal sealScale);

class GlassCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit GlassCanvas(QWidget *parent = nullptr);
    void setContent(QWidget *content);
    void setActivePage(QWidget *page);

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    bool eventFilter(QObject *obj, QEvent *ev) override;

private:
    struct Ripple { QPointF center; qreal age; };
    void tick();
    QRectF railRect() const;

    QPixmap m_grain;
    QVector<Ripple> m_ripples;
    QElapsedTimer m_clock;
    QTimer *m_timer;
    QPointer<QWidget> m_page;
    qreal m_time = 0.0;
    QPointF m_cursor{-2000.0, -2000.0};
};

class SplashOverlay : public QWidget
{
    Q_OBJECT
public:
    explicit SplashOverlay(QWidget *parent);
    void start();

signals:
    void revealStarted();
    void finished();

protected:
    void paintEvent(QPaintEvent *) override;
    bool eventFilter(QObject *obj, QEvent *ev) override;
    void keyPressEvent(QKeyEvent *) override;
    void mousePressEvent(QMouseEvent *) override;

private:
    void skip();
    QVariantAnimation *m_anim;
    qreal m_t = 0.0;
    bool m_revealSent = false;
};

class UiFx : public QObject
{
    Q_OBJECT
public:
    explicit UiFx(QObject *parent = nullptr);
    void attachTabs(QTabWidget *tabs);
    void cascadeCurrent(QTabWidget *tabs);
    static void cascade(QTableWidget *table);

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override;

private:
    void glow(QPushButton *button, bool on);
    void popDialog(QDialog *dialog);
    QPoint m_lastClick;
};
