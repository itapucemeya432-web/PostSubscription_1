#pragma once
#include <QDialog>
#include <QFrame>
#include <QIcon>
#include <QStackedWidget>
#include <QWidget>
#include <functional>

class QApplication;
class QFormLayout;
class QGraphicsDropShadowEffect;
class QLabel;
class QPushButton;
class QVariantAnimation;

namespace Mac {
void applyPalette(QApplication &app);
QString styleSheet();
QIcon appIcon();
void fadeIn(QWidget *w, int ms = 420, int slide = 0);
void shadow(QWidget *w);
void toast(QWidget *anyChild, const QString &text);
}

class ButtonFx : public QObject
{
    Q_OBJECT
public:
    static void install(QPushButton *b);

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override;

private:
    explicit ButtonFx(QPushButton *b);
    void animateTo(qreal blur);
    QPushButton *m_b;
    QGraphicsDropShadowEffect *m_fx;
    QVariantAnimation *m_anim;
};

class FadeStack : public QStackedWidget
{
    Q_OBJECT
public:
    explicit FadeStack(QWidget *parent = nullptr);
    void slideTo(int index);
};

class StatCard : public QFrame
{
    Q_OBJECT
public:
    StatCard(const QString &title, const QString &suffix, int decimals, QWidget *parent = nullptr);
    void setNumber(double value);

private:
    QLabel *m_value;
    QString m_suffix;
    int m_decimals;
    double m_current = 0.0;
    QVariantAnimation *m_anim;
};

class DonutChart : public QWidget
{
    Q_OBJECT
public:
    explicit DonutChart(QWidget *parent = nullptr);
    void setValues(int active, int notStarted, int expired);
    QSize sizeHint() const override { return QSize(380, 200); }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    int m_v[3] = {0, 0, 0};
    qreal m_t = 1.0;
    QVariantAnimation *m_anim;
};

class EmptyState : public QWidget
{
    Q_OBJECT
public:
    explicit EmptyState(QWidget *parent = nullptr);
    void setTexts(const QString &title, const QString &subtitle);

private:
    QLabel *m_title;
    QLabel *m_sub;
};

class Sheet : public QDialog
{
    Q_OBJECT
public:
    Sheet(QWidget *parent, const QString &title, const QString &okText = QStringLiteral("Сохранить"));
    QFormLayout *form() const { return m_form; }
    void setValidator(std::function<QString()> f) { m_validator = std::move(f); }

protected:
    void accept() override;
    void done(int r) override;
    void showEvent(QShowEvent *e) override;

private:
    void shake();
    QFormLayout *m_form;
    QLabel *m_err;
    std::function<QString()> m_validator;
    bool m_closing = false;
};