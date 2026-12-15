#include "ClientClasses.h"

void clientClasses::UserInfo::setNumberPhone(CHAR* userPhone)
{
    strcpy_s(m_numberPhone, arraySize, userPhone);
}

CHAR* clientClasses::UserInfo::numberPhone()
{
    return m_numberPhone;
}

void clientClasses::UserInfo::setEmail(CHAR* email)
{
    strcpy_s(m_email, arraySize, email);
}

CHAR* clientClasses::UserInfo::email()
{
    return m_email;
}

void clientClasses::UserInfo::setFirstName(CHAR* userFirstName)
{
    strcpy_s(m_firstName, arraySize, userFirstName);
}

CHAR* clientClasses::UserInfo::firstName()
{
    return m_firstName;
}

void clientClasses::UserInfo::setLastName(CHAR* userLastName)
{
    strcpy_s(m_lastName, arraySize, userLastName);
}

CHAR* clientClasses::UserInfo::lastName()
{
    return m_lastName;
}

void clientClasses::UserInfo::setBirthdayDay(CHAR* userBirthdayDay)
{
    strcpy_s(m_birthdayDay, arraySize, userBirthdayDay);
}

CHAR* clientClasses::UserInfo::birthdayDay()
{
    return m_birthdayDay;
}

void clientClasses::UserInfo::setBirthdayMonth(CHAR* userBirthdayMonth)
{
    strcpy_s(m_birthdayMonth, arraySize, userBirthdayMonth);
}

CHAR* clientClasses::UserInfo::birthdayMonth()
{
    return m_birthdayMonth;
}

void clientClasses::UserInfo::setBirthdayYear(CHAR* userBirthdayYear)
{
    strcpy_s(m_birthdayYear, arraySize, userBirthdayYear);
}

CHAR* clientClasses::UserInfo::birthdayYear()
{
    return m_birthdayYear;
}

void clientClasses::Sender::setNumberPhone(CHAR* userNumberPhone) 
{
    strcpy_s(m_numberPhone ,userNumberPhone);
}
CHAR* clientClasses::Sender::numberPhone() 
{
    return m_numberPhone;
}