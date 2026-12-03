#pragma once
#include <QString>

class Publication
{
public:
    Publication(const QString &code, const QString &title, double basePrice);
    virtual ~Publication() = default;

    QString code() const { return m_code; }
    QString title() const { return m_title; }
    double basePrice() const { return m_basePrice; }

    virtual QString typeName() const = 0;
    virtual double monthlyPrice() const = 0;

private:
    QString m_code;
    QString m_title;
    double m_basePrice;
};

class Newspaper : public Publication
{
public:
    using Publication::Publication;
    QString typeName() const override { return "Газета"; }
    double monthlyPrice() const override { return basePrice(); }
};

class Magazine : public Publication
{
public:
    using Publication::Publication;
    QString typeName() const override { return "Журнал"; }
    double monthlyPrice() const override { return basePrice() * 1.2; }
};