#pragma once
#include <QString>

class Subscriber
{
public:
    Subscriber(int id, const QString &fullName, const QString &address);

    int id() const { return m_id; }
    QString fullName() const { return m_fullName; }
    QString address() const { return m_address; }

private:
    int m_id;
    QString m_fullName;
    QString m_address;
};