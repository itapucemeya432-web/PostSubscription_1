#include "subscriber.h"

Subscriber::Subscriber(int id, const QString &fullName, const QString &address)
    : m_id(id), m_fullName(fullName), m_address(address)
{
}