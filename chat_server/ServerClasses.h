#pragma once
#include "framework.h"
#ifndef _SERVER_CLASSES_
#define _SERVER_CLASSES_
namespace serverClasses
{
    class Message
    {
    private:
        std::string m_message;
        signed __int64 m_recipient;
        signed __int64 m_sender;
    public:
        void setMessage(std::string uMessage);
        std::string message();
        void setRecipPhone(signed __int64 recipPhone);
        signed __int64 recipientPhone();
        void setSenderPhone(signed __int64 senderPhone);
        signed __int64 senderPhone();
    };

    class UserDate
    {
    private:
        int m_years;
        int m_months;
        int m_days;
        int m_hours;
        int m_minutes;
        int m_seconds;
    public:
        void setSeconds(int uSeconds);
        int seconds();
        void setMinutes(int uMinutes);
        int minutes();
        void setHours(int uHours);
        int hours();
        void setDays(int uDays);
        int days();
        void setMonths(int uMonths);
        int months();
        void setYears(int uYears);
        int years();
    };
}
#endif


