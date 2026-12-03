#pragma once
#include <QColor>
#include <QObject>
#include <QRectF>
#include <QWidget>

class QPainter;
class QVariantAnimation;

namespace Theme {
QColor milk();
QColor wine();
}

void paintEnvelope(QPainter &p, const QRectF &r, qreal reveal,
                   const QColor &stroke, const QColor &seal,
                   qreal fillAmount, qreal sealScale);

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