#include "ServerClasses.h"

void serverClasses::Message::setMessage(std::string uMessage)
{
    m_message = uMessage;
}
std::string serverClasses::Message::message()
{
    return m_message;
}
void serverClasses::Message::setRecipPhone(signed __int64 recipPhone)
{
    m_recipient = recipPhone;
}
signed __int64 serverClasses::Message::recipientPhone()
{
    return m_recipient;
}
void serverClasses::Message::setSenderPhone(signed __int64 senderPhone)
{
    m_sender = senderPhone;
}
signed __int64 serverClasses::Message::senderPhone()
{
    return m_sender;
}
void serverClasses::UserDate::setSeconds(int uSeconds)
{
    m_seconds = uSeconds;
}
int serverClasses::UserDate::seconds()
{
    return m_seconds;
}
void serverClasses::UserDate::setMinutes(int uMinutes)
{
    m_minutes = uMinutes;
}
int serverClasses::UserDate::minutes()
{
    return m_minutes;
}
void serverClasses::UserDate::setHours(int uHours)
{
    m_hours = uHours;
}
int serverClasses::UserDate::hours()
{
    return m_hours;
}
void serverClasses::UserDate::setDays(int uDays)
{
    m_days = uDays;
}
int serverClasses::UserDate::days()
{
    return m_days;
}
void serverClasses::UserDate::setMonths(int uMonths)
{
    m_months = uMonths;
}
int serverClasses::UserDate::months()
{
    return m_months;
}
void serverClasses::UserDate::setYears(int uYears)
{
    m_years = uYears;
}
int serverClasses::UserDate::years()
{
    return m_years;
}