// mychat.cpp : Определяет точку входа для приложения.

//Linker\Input\Additional Dependencies - поле куда записываем названия файлов динамических 
//или статических библиотек, они имеют расширение: .lib . Пример: sqlite.lib 
//C/C++\General\Additional Include Directions - поле куда записываем путь и далее директории
//где файл заголовок (header file) имеющий расширение: .h .
//Файл заголовок (Header file) - файл который содержит прототип фукции. А реализация находится
//в файле .cpp .

#include "framework.h"
#include "mychat.h"
#include <winsock2.h>               //Библиотека для работы с сетью
#include "NamesOfWndowClasses.h"
#include "PositionsButtonsAndWindows.h"
#include <WrittingDownLog.h>
#include <CleaningMemory.h>
#include "ClientClasses.h"
#include "ListOfMonths.h"
#include <string>
#include <cstdlib>
#include <time.h>
#define PORT "4000"

//winUI3
//Глобальные переменные:
CONST INT USERSIZE = 2000;
CONST INT IDSIZE = 1000;
CONST UINT codePage = 1251;                     //UINT - unsigned int
INT userId = 0;
SOCKET listenSock = INVALID_SOCKET;
HINSTANCE hInst;                                // текущий экземпляр
WCHAR szTitle[MAX_LOADSTRING];                  // Текст строки заголовка
WCHAR szWindowClass[MAX_LOADSTRING];            // имя класса главного окна

//ATOM Class
ATOM UserWndProcClass(HINSTANCE hInstance);
ATOM AuthorizationClass(HINSTANCE hInstance);
ATOM AuthorizationFormClass(HINSTANCE hInstance);
ATOM AdditionalInfoClass(HINSTANCE hInstance);
ATOM AddingEntryClass(HINSTANCE hInstance);
ATOM NicknameClass(HINSTANCE hInstance);

//Window functions
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK WndAuthorizationForm(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndExtraInfo(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK UserWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK AboutProgram(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndNickName(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

INT createUserWndProc();
INT checkTables();
INT checkingUserInfo(HWND hWnd);
INT modifyUserInfo(HWND hWnd);
INT accountSearch(HWND hField, HWND hList);
INT updateList(HWND userList);
INT recievedRegData(CHAR* recvBuf);
INT addUser();
INT deleteUser(INT idx);
INT sendEntryToServ(SOCKET lSocket, HWND hWnd);
CHAR* checkPlusInPhone(const char* numPhone);
BOOL insertMainUser();
BOOL checkingData(CHAR* chDay, CHAR* chMonth);

clientClasses::UserInfo userInfo;
clientClasses::Sender sender;
INT authorizationForm();
INT insertingIntoContact(HWND hwnd);
INT checkExistsNumPhone(HWND hWnd);
VOID writtingDownLog(const WCHAR* record);
INT recievedData(SOCKET clientSocket);
INT classModUserInfo(HWND hWnd, INT idx);
INT registrationInfo(SOCKET listenSock);
INT connectToServ();
INT disconnectFromServ(SOCKET listenSock);
CHAR* getNumPhoneByID(INT ID);
//Точка входа APIENTRY
//APIENTRY - это как и CALLBACK, фукнция обратного вызова
INT APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // Инициализация глобальных строк
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MYCHAT, szWindowClass, MAX_LOADSTRING);
    UserWndProcClass(hInstance);
    AuthorizationClass(hInstance);
    AuthorizationFormClass(hInstance);
    AdditionalInfoClass(hInstance);
    AddingEntryClass(hInstance);
    NicknameClass(hInstance);
    checkTables();
    // Выполнить инициализацию приложения:
    authorizationForm();
    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MYCHAT));
    MSG msg;

    // Цикл основного сообщения:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return (int) msg.wParam;
}

LRESULT CALLBACK ModifyUserWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) 
{
    switch (message) 
    {
    case WM_COMMAND:
    {
        switch (LOWORD(wParam))
        {
        case IDB_MOD_BUTTON_OK:
        {
            modifyUserInfo(hWnd);
            SendMessage(hWnd, WM_CLOSE, 0, NULL);
        }
        break;
        case IDB_CANCELING_USER_MOD:
        {
            SendMessage(hWnd, WM_CLOSE, 0, NULL);
        }
        break;
        }
    }
    break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }  
}

//CALLBACK обработчик вызовов внутри нашего окна
LRESULT CALLBACK AddNewUserWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    //LRESULT CALLBACK - это структура меню для созданного окна. Команды внутри окна
    //выполняются через switch(message)
    //LRESULT CALLBACK - своего рода тоже цикл наподобие while, ведь он отвечает за 
    //логику работы окна которое выводится юзеру и с которым юзер может работать
    switch (message)
    {
    case WM_COMMAND:
        switch (LOWORD (wParam)) 
        {
        case IDB_CANCELLING_USER_ADD:
            SendMessage(hWnd, WM_CLOSE, 0, NULL);
            break;
        case IDB_GIVE_CONSENT_USER_ADD: 
        {
            if (checkingUserInfo(hWnd) != 1)
            {
                if (connectToServ()) 
                {
                    return 1;
                }
                if (sendEntryToServ(listenSock, hWnd)) 
                {
                    return 1;
                }
                if (recievedData(listenSock)) 
                {
                    if (!insertingIntoContact(hWnd))
                    {
                        SendMessage(hWnd, WM_CLOSE, 0, NULL);
                    }
                }
                else 
                {
                    MessageBox(NULL, L"Запись с такими данными не существует", L"ИНФО", MB_OK | MB_ICONINFORMATION);
                    return 1;
                }
            }
            break;
        }
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    break;   
    case WM_DESTROY:
        return 0;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT checkingEMail(CHAR* email) 
{
    if(!strcmp(email, ""))
    {
        MessageBox(NULL, L"Была обнаружена пустая строка\nв поле ввода почты!", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    INT numAt = 0;
    INT len = strlen(email);
    if (len == 0) 
    {
        return 0;
    }
    for (int i = 0; i < len; ++i) 
    {
        if (email[i] == '@') 
        {
            numAt++;
        }
        if (((email[i] < '0') || (email[i] > '9')) && ((email[i] < 'A') || (email[i] > 'Z') )
            && ((email[i] < 'a') || (email[i] > 'z')) && (email[i] != '.') && (email[i] != '_')
            && (email[i] != '-') && (email[i] != '@'))
        {
            MessageBox(NULL, L"Ошибка ввода!\nНеверный формат почты", L"Ошибка", MB_OK | MB_ICONERROR);
            return 1;
        }
    }
    if (numAt > 1) 
    {
        MessageBox(NULL, L"Ошибка ввода!\nДолжен быть только один знак @", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    else if (numAt == 0) 
    {
        MessageBox(NULL, L"Ошибка ввода!\nНе обнаружен знак @", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    return 0;
}

INT checkingNumberPhone(CHAR* strPhone) 
{
    INT numberCharacters = 0;
    CONST INT SIZE = 2000;
    INT startPosition = 0;
    INT posDash = 0;
    if (strPhone == NULL)
    {
        MessageBox(NULL, L"Строка являеться не определенной", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    if (strcmp(strPhone, "") == 0) 
    {
        MessageBox(NULL, L"Строка являеться пустой", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    INT len = strlen(strPhone);
    INT i = 0;
    if (strPhone[0] == '+') 
    {
        for (int i = 0; i < len; i++) 
        {
            strPhone[i] = strPhone[i + 1];
        }
    }
    INT posOpenParet = -1;
    INT posCloseParet = -1;
    BOOL hasDash = FALSE;
    len = strlen(strPhone);
    for (int i = startPosition; i < len; ++i) 
    {
    if ((strPhone[i] < L'0') || (strPhone[i] > '9'))
        {
        if (strPhone[i] != L'-' && strPhone[i] != L'(' && strPhone[i] != L')')
            {
                MessageBox(NULL, L"Неверный формат телефона", L"Ошибка", MB_OK | MB_ICONERROR);
                return 1;
            }
        }
    if (strPhone[i] == L'(')
    {
        posOpenParet = i;
    }
    if (strPhone[i] == L')')
    {
        posCloseParet = i;
    }
    }
    if (posOpenParet != -1 && posOpenParet != len - 1) 
    {
        for (int i = posOpenParet; i < posCloseParet; ++i)
        {
            strPhone[i] = strPhone[i + 1];
        }
    }
    if (posCloseParet != -1 && posCloseParet != len - 1) 
    {
        for (int i = posCloseParet-1; i < len-1; ++i)
        {
            strPhone[i] = strPhone[i + 2];
        }
    }
    do 
    {
        hasDash = FALSE;
        posDash = 0;
        for (int i = 0; i < len; ++i)
        {
            if (strPhone[i] == '-')
            {
                posDash = i;
                hasDash = TRUE;
                    break;
            }
        }
        if (posDash != 0)
        {
            for (i = posDash; i < len - 1; ++i)
            {
                strPhone[i] = strPhone[i + 1];
            }
        }
    } while (hasDash);
    len = strlen(strPhone);
    if (len != 11) 
    {
        MessageBox(NULL, L"Неправельный размер номера телефона", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    return 0;
}

INT updateList(HWND userList) 
{
    SendMessage(userList, LB_RESETCONTENT, 0, 0);
    //LB_RESETCONTENT - очищает данные дескриптора, который является listBox.
    //LB_RESETCONTENT - удаляет все элементы из listBox;
    sqlite3* db;
    INT result = sqlite3_open("DatabaseMessanger.db", &db);
    if (result) 
    //if result > 0
    {
        MessageBox(NULL, L"База данных не подключена", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return 1;
    }
    sqlite3_stmt* userTb;
    const char* getUserList = "SELECT * FROM contacts";
    if (sqlite3_prepare_v2(db, getUserList, -1, &userTb, NULL) == SQLITE_OK) 
    {
        INT nextRow;
        while ((nextRow = sqlite3_step(userTb)) == SQLITE_ROW) 
        {
            INT id = sqlite3_column_int(userTb, 0);
            //sqlite3_column_int - достает int значение из массива stmt по указанной ячейке
            CONST INT SIZE = 2000;
            WCHAR wNickname[SIZE];
            const char* chNickname = reinterpret_cast<const char*>(sqlite3_column_text(userTb, 1));
            MultiByteToWideChar(codePage, 0, (char*)chNickname, strlen((char*)chNickname)+1, wNickname, SIZE);
            WCHAR toList[SIZE];
            wcscpy_s(toList, wNickname);
            //wcscpy - перезаписывает данные из одного массива в другой, в последнем
            //стирая прежние данные замещая новыми
            SendMessage(userList, LB_ADDSTRING, 0, (LPARAM)toList);
            //LB_ADDSTRING - добавить строку в lixtBox.
        }
        sqlite3_finalize(userTb);
    }
    sqlite3_close(db);
    return 0;
}

INT checkingUserInfo(HWND hWnd) 
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res) 
    {
        MessageBox(NULL, L"Ошибка подключения к базе данных!", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return 1;
    }
    CONST INT SIZE = 2000;
    WCHAR data[SIZE];
    INT len = GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_FIRSTNAME), data, SIZE);
    //Первый аргумент - это дескрптор дескриптор, из этого дескриптора мы получаем строку, и размер 
    //строки который сохраняется в отдельной int переменной.
    //GetWindowText нужен чтобы получить саму строку которую мы записываем в переменную вторым аргументом 
    //и её длину. Длину мы получаем как отдельное число записываем int переменную.
    if (len == 0) 
    {
        MessageBox(NULL, L"Не введено имя пользователя!", L"Ошибка", MB_OK | MB_ICONERROR);
        //MessageBox(NULL, L"Не введена фамилия!", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return 1;
    }
    sqlite3_close(db);
}

INT checkExistsNumPhone(HWND hWnd) 
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db );
    if (res) 
    {
        MessageBox(NULL, L"Ошибка подключения к базе данных!", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return 1;
    }
    CONST INT SIZE = 1500;
    CONST INT COMMANDSIZE = 2000;
    WCHAR wcPhone[SIZE];
    CHAR chPhone[SIZE];
    GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_PHONE), wcPhone, SIZE);
    WideCharToMultiByte(codePage, 0, wcPhone, SIZE + 1, chPhone, SIZE, NULL, NULL);
    CHAR getPhone[COMMANDSIZE];
    strcpy_s(getPhone, "SELECT COUNT(*) FROM users WHERE phone='");
    strcat_s(getPhone, chPhone);
    strcat_s(getPhone, "'");
    strcat_s(getPhone, ";");
    INT counter = 0;
    sqlite3_stmt* st;
    if (sqlite3_prepare_v2(db, getPhone, -1, &st, NULL) == SQLITE_OK)
        //int nByte - этот параметр отвечает за размер формирующейся строки, мы ставим -1, чтобы фунция
        //сама определила размер строки
        //const char **pzTail - указатель по индексу на адрес в строке команды которую мы передаём вторым
        //аргументом, та часть строки которая не будет являться частью выполняемой команды
    {
        INT curRow = sqlite3_step(st);
        if (curRow == SQLITE_ROW)
        {
            counter = sqlite3_column_int(st, 0);
            sqlite3_finalize(st);
            //sqlite3_finalize - уничтожает объект структуры stmt, тем самым очищая память как от самого 
            //объекта, так и данных хранящихся в этой структуре
            if (counter) 
            {
                MessageBox(NULL, L"Запись пользователя с таким номером телефона\nуже существует", L"Ошибка", MB_OK | MB_ICONERROR);
                sqlite3_close(db);
                return 1;
            }
        }
    }
    sqlite3_close(db);
}

INT insertingIntoContact(HWND hWnd)
{
    WCHAR wFirstName[USERSIZE];
    WCHAR wLastName[USERSIZE];
    /*WCHAR wLastName[USERSIZE];
    WCHAR wFirstName[USERSIZE];
    WCHAR wMiddleName[USERSIZE];*/
    WCHAR numbrerPhone[USERSIZE];
    WCHAR userId[IDSIZE];
    CONST INT SIZECOMMAND = 12000;
    CHAR command[SIZECOMMAND];
    CHAR buffer[USERSIZE];
    INT number = 0;
    LPCTSTR errMes;
    /*BOOL inputPhone = true;
    BOOL inputEmail = true;*/
    //UINT - безнаковый целочисленный тип числа
    //(GetDlgItem(hWnd, IDM_ADD_MENU_LAST_NAME), wLastName, USERSIZE);
    //GetWindowText - функция которая копирует строку из дескриптора окна в переменную,
    //с размером который мы указываем в поле buffer, последний параметр
    //GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_FIRST_NAME), wFirstName, USERSIZE);
    GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_FIRSTNAME), wFirstName, USERSIZE);
    GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_LASTNAME), wLastName, USERSIZE);
    GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_PHONE), numbrerPhone, USERSIZE);
    //MessageBox(NULL, wLastName, L"INFO", MB_OK | MB_ICONERROR);
    //MessageBox(NULL, wFirstName, L"INFO", MB_OK | MB_ICONERROR);
    const char lsUsrId[] = "SELECT COUNT(*) FROM contacts";
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res)
    {
        MessageBox(NULL, L"Ошибка подключения к базе данных!", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return 1;
    }
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, lsUsrId, -1, &stmt, NULL) == SQLITE_OK)
    {
        INT curRow = sqlite3_step(stmt);
        if (curRow == SQLITE_ROW)
        {
            number = sqlite3_column_int(stmt, 0);
            //Второй аргумент номер колонки из которой берём значение;
        }
    }
    sqlite3_finalize(stmt);
    strcpy_s(command, "INSERT INTO contacts (contact_id, first_name, last_name, phone) VALUES(");
    wsprintf(userId, L"%d\0", number);
    WideCharToMultiByte(codePage, 0, userId, IDSIZE + 1, buffer, USERSIZE, NULL, NULL);
    //CodePage (кодовая страница) - отвечает за хранение типа формата в который будет приобразована строка, 
    //в данный момент из Unicode в формат: 1251;
    //dwFlags - флаг правила преобразования формата кодировки;
    //LpWideChar - указатель на строку для преобразования;
    //cchWideChar - буфер (размер) строки;
    //LpMultiByteStr - указатель на строку в которую будет записана преобразованная строка;
    //cbMultiByte - размер буффера строки для записи;
    //lpDefaultChar - указатель на символ для преобразования, если он не указан в представленной таблице;
    //lpUsedDefaultChar - указатель для нескольких символов, если они не указаны в представленной таблице.
    strcat_s(command, buffer);
    strcat_s(command, ",");
    strcat_s(command, "'");
    WideCharToMultiByte(codePage, 0, wFirstName, wcslen(wFirstName)+1, buffer, USERSIZE, NULL, NULL);
    strcat_s(command, buffer);
    strcat_s(command, "',");
    strcat_s(command, "'");
    WideCharToMultiByte(codePage, 0, wLastName, wcslen(wLastName)+1, buffer, USERSIZE, NULL, NULL);
    strcat_s(command, buffer);
    strcat_s(command, "','");
    WideCharToMultiByte(codePage, 0, numbrerPhone, wcslen(numbrerPhone)+1, buffer, USERSIZE, NULL, NULL);
    CONST INT SIZE = 2000;
    if (checkingNumberPhone(buffer) == 1)
    {
        SetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_PHONE), L"");
        //Работает когда обработчик возвращается к result callback функции.
        return 1;
    }
    strcat_s(command, buffer);
    strcat_s(command, "');");
    if (checkExistsNumPhone(hWnd)) 
    {
        return 1;
    }
    char *msg = NULL;
    try {
        //sqlite3_busy_timeout(db, 5000);
        res = sqlite3_exec(db, command, NULL, NULL, &msg);
        //5 параметр - сам выделяет память и создает массив без участия программиста.
        if (res == SQLITE_OK)
        {
            MessageBox(NULL, L"Пользователь добавлен", L"Инфо", MB_OK | MB_ICONINFORMATION);
        }
        else
        {
            MessageBox(NULL, L"Ошибка добавления пользователя", L"Ошибка", MB_OK | MB_ICONERROR);
            throw "SQL-Error";
        }
    }
    catch (...) 
    {
        CONST INT SIZE = 2000;
        WCHAR mesError[SIZE]{};
        size_t n_size;
        mbstowcs_s(&n_size, mesError, msg, SIZE);
        //mbstowcs_s - преобразует многобайтовую символьную строку (CHAR) из массива, в расширенное 
        //символьное представление (WCHAR - wide char);
        //pReturnValue / retval - указатель на тип данных в котором будут храниться данные, 
        //то есть размер и тип буфера;
        //dst - указатель на переменную в которую будут записаны преобразованные данные;
        //src - указатель на переменную источник с которой будут считаны данные для преобразования;
        //len - указатель на буффер (размер) строки источник.
        msg = cleaningMemory(msg);
        writtingDownLog(mesError);
        return 1;
    }
    msg = cleaningMemory(msg);
    sqlite3_close(db);
    return 0;
}

INT modifyUserInfo(HWND hWnd)
//Function uses '17588' bytes of stack. - Функция использует много памяти при работе.
//Много перменных которые используют память.
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res) 
    {
        MessageBox(NULL, L"База данных не подключена", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return 1;
    }
    CONST INT SIZE = 2000;
    CONST INT NUMSIZE = 256;
    WCHAR wcNickname[SIZE];
    WCHAR wcPhone[SIZE];
    WCHAR wcEmail[SIZE];
    CHAR chNickname[SIZE];
    CHAR chPhone[SIZE];
    CHAR chEMail[SIZE];
    CHAR command[SIZE];
    WCHAR wNum[NUMSIZE];
    CHAR chNum[NUMSIZE];
    CHAR buffer[SIZE];
    const char* updateData = "UPDATE contacts SET nickname = '";
    strcpy_s(command, updateData);
    GetWindowText(GetDlgItem(hWnd, IDR_MOD_MENU_NICKNAME), wcNickname, SIZE);
    GetWindowText(GetDlgItem(hWnd, IDR_MOD_MENU_PHONE), wcPhone, SIZE);
    GetWindowText(GetDlgItem(hWnd, IDR_MOD_MENU_EMAIL), wcEmail, SIZE);
    WideCharToMultiByte(codePage, 0, wcNickname, wcslen(wcNickname) + 1, chNickname, SIZE, NULL, NULL);
    WideCharToMultiByte(codePage, 0, wcPhone, wcslen(wcPhone) + 1, chPhone, SIZE, NULL, NULL);
    strcpy_s(buffer, checkPlusInPhone(chPhone));
    WideCharToMultiByte(codePage, 0, wcEmail, wcslen(wcEmail) + 1, chEMail, SIZE, NULL, NULL);
    strcat_s(command, chNickname);
    strcat_s(command, "', phone = '");
    strcat_s(command, buffer);
    strcat_s(command, "', email = '");
    strcat_s(command, chEMail);
    strcat_s(command, "' WHERE contact_id = ");
    wsprintf(wNum, L"%d\0", userId);
    WideCharToMultiByte(codePage, 0, wNum, wcslen(wNum) + 1, chNum, NUMSIZE, NULL, NULL);
    strcat_s(command, chNum);
    strcat_s(command, ";");
    char* msg = NULL;
    try {
        INT status = sqlite3_exec(db, command, NULL, NULL, &msg);
        if (status == SQLITE_OK)
        {
            MessageBox(NULL, L"Пользователь успешно изменён!", L"Инфо", MB_OK | MB_ICONINFORMATION);
            sqlite3_close(db);
            return 0;
        }
        else
        {
            MessageBox(NULL, L"Ошибка при обновлении пользовательских данных!", L"Ошибка", MB_OK | MB_ICONERROR);
            throw "SQL-ERROR";
        }
    }
    catch (...)
    {
        CONST INT SIZE = 2000;
        WCHAR errorMes[SIZE];
        size_t szType;
        mbstowcs_s(&szType, errorMes, msg, SIZE);
        msg = cleaningMemory(msg);
        writtingDownLog(errorMes);
        sqlite3_close(db);
        return 1;
    }
    return 0;
}

INT deleteUser(INT idxU) 
{
    if (idxU == -1)
    {
        return 1;
    }
    sqlite3* db;
    INT result = sqlite3_open("DatabaseMessanger.db", &db);
    if (result)
    {
        MessageBox(NULL, L"База данных не подключена", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return 1;
    }
    //const char* selectIdUser = "SELECT contact_id FROM contacts LIMIT 1 OFFSET ";
    CONST INT SIZE = 1500;
    CHAR command[SIZE] = "SELECT contact_id FROM contacts LIMIT 1 OFFSET ";
    //OFFSET - сдвиг по таблицам;
    //LIMIT - выбирает количество id равное количеству записей. В данном пример только 
    //один id, из одной записи.
    //прочитать про reinterpret_cast
    //strcpy_s(command, selectIdUser);
    CONST INT BUFSIZE = 200;
    WCHAR wcBuffer[BUFSIZE];
    CHAR buffer[BUFSIZE];
    wsprintf(wcBuffer, L"%d\0", idxU);
    WideCharToMultiByte(codePage, 0, wcBuffer, BUFSIZE + 1, buffer, BUFSIZE, NULL, NULL);
    strcat_s(command, buffer);
    strcat_s(command, ";");
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, command, -1, &stmt, NULL) == SQLITE_OK) 
    {
        INT nextRow = sqlite3_step(stmt);
        if (nextRow == SQLITE_ROW) 
        {
            INT id = sqlite3_column_int(stmt, 0);
            //Второй аргумент номер колонки из которой берём значение;
            //const char* delReq = "DELETE FROM contacts WHERE contact_id = ";
            strcpy_s(command, "DELETE FROM contacts WHERE contact_id = ");
            wsprintf(wcBuffer, L"%d\0", id);
            WideCharToMultiByte(codePage, 0, wcBuffer, BUFSIZE + 1, buffer, BUFSIZE, NULL, NULL);
            strcat_s(command, buffer);
            strcat_s(command, ";");
            char* errorMsg = NULL;
            try {
                if (sqlite3_exec(db, command, NULL, NULL, &errorMsg) == SQLITE_OK)
                {
                    MessageBox(NULL, L"Пользователь удалён", L"Инфо", MB_OK | MB_ICONINFORMATION);
                }
                else
                {
                    MessageBox(NULL, L"Ошибка при удалении пользователя!", L"Ошибка", MB_OK | MB_ICONERROR);
                    throw "SQL-ERROR";
                }
            }
            catch (...)
            {
                CONST INT SIZE = 2000;
                WCHAR errorMes[SIZE];
                size_t szType;
                mbstowcs_s(&szType, errorMes, errorMsg, SIZE);
                errorMsg = cleaningMemory(errorMsg);
                writtingDownLog(errorMes);
                sqlite3_close(db);
                return 1;
            }
        }
    }
    else 
    {
        MessageBox(NULL, L"ID пользователя не найден!", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return 0;
}
CHAR* checkPlusInPhone(const char* numPhone) 
{
    CONST INT SIZE = 1024;
    CHAR arr[1024]{};
    if (numPhone[0] != '+') 
    {
         strcpy_s(arr, "+");
         strcat_s(arr, numPhone);
    }
    else if (numPhone[0] == '+') 
    {
        int i = 1;
        int p = 0;
        while (numPhone[i] != '\0') 
        {
            arr[p] = numPhone[i];
            i++;
            p++;
        }
    }
    return arr;
}

INT classModUserInfo(HWND hWnd, INT idx) 
{
    if (idx == -1) 
    {
        return 1;
    }
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);        //sqlite_open - открывает если файл найден или если файл не найден, тогда создааёт его
    if (res) 
    {
        MessageBox(NULL, L"База данных не подключена", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return 1;
    }
    const char* selId = "SELECT contact_id FROM contacts LIMIT 1 OFFSET ";
    //SELECT user_id FROM users LIMIT 1 OFFSET - сдвиг на какое количество
    //записей и получение id записи, которая будет единственной благодаря
    //ключу LIMIT 
    CONST INT SIZE = 2000;
    CHAR command[SIZE];
    strcpy_s(command, selId);
    CONST INT IDXSIZE = 256;
    WCHAR wcId[IDXSIZE];
    CHAR chId[IDXSIZE];
    wsprintf(wcId, L"%d\0", idx);
    WideCharToMultiByte(codePage, 0, wcId, wcslen(wcId) + 1, chId, IDXSIZE, NULL, NULL);
    strcat_s(command, chId);
    strcat_s(command, ";");
    sqlite3_stmt* stGetId;
    HWND userClass = NULL;
    if (sqlite3_prepare_v2(db, command, -1, &stGetId, NULL) == SQLITE_OK)
    {
        INT curRow = sqlite3_step(stGetId);
        if (curRow == SQLITE_ROW)
        {
            sqlite3_stmt* stUserInfo;
            INT changeUserId = sqlite3_column_int(stGetId, 0);
            //sqlite3_column_int - берет строку из stmt и преобразует строку в integer значение, записывая
            //в выделенную int переменную;
            //Второй аргумент номер колонки из которой берём значение;
            userId = changeUserId;
            const char* dataUser = "SELECT nickname, phone, email FROM contacts WHERE contact_id = ";
            //!SQLITE все работает через запросы которые мы собираем в переменной формата const char*
            WCHAR wId[IDXSIZE]{};
            CHAR chId[IDXSIZE]{};
            wsprintf(wId, L"%d\0", userId);
            WideCharToMultiByte(codePage, 0, wId, wcslen(wId), chId, IDXSIZE, NULL, NULL);
            strcpy_s(command, dataUser);
            strcat_s(command, chId);
            strcat_s(command, ";");
            if (sqlite3_prepare_v2(db, command, -1, &stUserInfo, NULL) == SQLITE_OK)
            {
                INT curRow = sqlite3_step(stUserInfo);
                //sqlite3_step возвращает значение в sqlite3_stmt, а sqlite3_exec просто выполняет запрос
                if (curRow == SQLITE_ROW) 
                {
                    const char* chNickname = reinterpret_cast<const char*>(sqlite3_column_text(stUserInfo, 0));
                    const char* chPhone = reinterpret_cast<const char*>(sqlite3_column_text(stUserInfo, 1));
                    const char* chEmail = reinterpret_cast<const char*>(sqlite3_column_text(stUserInfo, 2));
                    CHAR buffer[SIZE]{};
                    strcpy_s(buffer, checkPlusInPhone(chPhone));
                    WCHAR wcNickname[SIZE];
                    WCHAR wcPhone[SIZE];
                    WCHAR wcEMail[SIZE];
                    MultiByteToWideChar(codePage, 0, chNickname, strlen(chNickname) + 1, wcNickname, SIZE);
                    MultiByteToWideChar(codePage, 0, chEmail, strlen(chEmail) + 1, wcEMail, SIZE);
                    MultiByteToWideChar(codePage, 0, buffer, strlen(buffer) + 1, wcPhone, SIZE);
                    WNDCLASSEX userWnd;
                    ZeroMemory(&userWnd, sizeof(userWnd));
                    userWnd.cbSize = sizeof(WNDCLASSEX);
                    userWnd.style = CS_HREDRAW | CS_VREDRAW;
                    userWnd.lpfnWndProc = ModifyUserWndProc;
                    userWnd.cbClsExtra = 0;
                    userWnd.cbWndExtra = 0;
                    userWnd.hInstance = GetModuleHandle(NULL);
                    userWnd.hIcon = LoadIcon(NULL, MAKEINTRESOURCE(IDI_MYCHAT));
                    userWnd.hCursor = LoadCursor(hInst, IDC_ARROW);
                    userWnd.hbrBackground = (HBRUSH)(COLOR_WINDOW);
                    userWnd.lpszMenuName = NULL;
                    userWnd.lpszClassName = szInfoModificationClass;
                    ATOM reg = RegisterClassEx(&userWnd);
                    userClass = CreateWindow(szInfoModificationClass, L"Измененить", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, MODIFY_CLASS_WIDTH, MODIFY_CLASS_HEIGHT, NULL, NULL, GetModuleHandle(NULL), NULL);
                    HFONT hFont = CreateFont(FONT_THE_REGISTRATION_WINDOW, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Times New Roman");
                    HWND hNickname = CreateWindow(L"STATIC", L"Имя:", WS_VISIBLE | WS_CHILD, DESCRIPT_FIELD_MOD_POS_X(-10), DESCRIPT_FIELD_MOD_POS_Y(-10), MOD_DESCRIPT_FIELD_WIDTH(80), DESCRIPT_FIELD_MOD_HEIGHT(0), userClass, NULL, NULL, GetModuleHandle(NULL), NULL);
                    HWND hPhone = CreateWindow(L"STATIC", L"Телефон:", WS_VISIBLE | WS_CHILD, DESCRIPT_FIELD_MOD_POS_X(-10), DESCRIPT_FIELD_MOD_POS_Y(30), MOD_DESCRIPT_FIELD_WIDTH(80), DESCRIPT_FIELD_MOD_HEIGHT(0), userClass, NULL, NULL, GetModuleHandle(NULL), NULL);
                    HWND hEMail = CreateWindow(L"STATIC", L"Почта:", WS_VISIBLE | WS_CHILD, DESCRIPT_FIELD_MOD_POS_X(-10), DESCRIPT_FIELD_MOD_POS_Y(70), MOD_DESCRIPT_FIELD_WIDTH(80), DESCRIPT_FIELD_MOD_HEIGHT(0), userClass, NULL, NULL, GetModuleHandle(NULL), NULL);
                    HWND hNickInputFld = CreateWindow(L"EDIT", wcNickname, WS_VISIBLE | WS_CHILD | WS_BORDER, MODIFY_BUTTON_EDIT_POS_X(100), MODIFY_BUTTON_EDIT_POS_Y(-10), MOD_INPUT_FIELD_WIDTH(140), MOD_INPUT_FIELD_HEIGHT(0), userClass, (HMENU)IDR_MOD_MENU_NICKNAME, GetModuleHandle(NULL), NULL);
                    HWND hPhoneInputFld = CreateWindow(L"EDIT", wcPhone, WS_VISIBLE | WS_CHILD | WS_BORDER, MODIFY_BUTTON_EDIT_POS_X(100), MODIFY_BUTTON_EDIT_POS_Y(30), MOD_INPUT_FIELD_WIDTH(140), MOD_INPUT_FIELD_HEIGHT(0), userClass, (HMENU)IDR_MOD_MENU_PHONE, GetModuleHandle(NULL), NULL);
                    HWND hEmailInputFld =  CreateWindow(L"EDIT", wcEMail, WS_VISIBLE | WS_CHILD | WS_BORDER, MODIFY_BUTTON_EDIT_POS_X(100), MODIFY_BUTTON_EDIT_POS_Y(70), MOD_INPUT_FIELD_WIDTH(140), MOD_INPUT_FIELD_HEIGHT(0), userClass, (HMENU)IDR_MOD_MENU_EMAIL, GetModuleHandle(NULL), NULL);
                    HWND hBtnOK = CreateWindow(L"BUTTON", L"ОК", WS_VISIBLE | WS_CHILD | WS_BORDER, MOD_BUTTON_POS_X(100), MOD_BUTTON_POS_Y(170), MOD_BUTTON_WIDTH(30), MOD_BUTTON_HEIGHT(0), userClass, (HMENU)IDB_MOD_BUTTON_OK, GetModuleHandle(NULL), NULL);
                    HWND hBtnCanc = CreateWindow(L"BUTTON", L"Отмена", WS_VISIBLE | WS_CHILD | WS_BORDER, MOD_BUTTON_POS_X(170), MOD_BUTTON_POS_Y(170), MOD_BUTTON_WIDTH(60), MOD_BUTTON_HEIGHT(0), userClass, (HMENU)IDB_CANCELING_USER_MOD, GetModuleHandle(NULL), NULL);
                    SendMessage(hNickname, WM_SETFONT, (WPARAM)hFont, TRUE);
                    SendMessage(hPhone, WM_SETFONT, (WPARAM)hFont, TRUE);
                    SendMessage(hEMail, WM_SETFONT, (WPARAM)hFont, TRUE);
                    SendMessage(hNickInputFld, WM_SETFONT, (WPARAM)hFont, TRUE);
                    SendMessage(hPhoneInputFld, WM_SETFONT, (WPARAM)hFont, TRUE);
                    SendMessage(hEmailInputFld, WM_SETFONT, (WPARAM)hFont, TRUE);
                    SendMessage(hBtnOK, WM_SETFONT, (WPARAM)hFont, TRUE);
                    SendMessage(hBtnCanc, WM_SETFONT, (WPARAM)hFont, TRUE);
                    ShowWindow(userClass, SW_SHOWDEFAULT);
                    EnableWindow(hWnd, FALSE);
                }
                sqlite3_finalize(stUserInfo);
                //stmt - обязательно очищать от старых данных, чтобы во время другого запрооса не получить ошибку: "database is locked".
            }
        }
        sqlite3_finalize(stGetId);
    }
    sqlite3_close(db);
    MSG msg;
    if (userClass)
    {
        while (IsWindow(userClass))
        {
            if (GetMessage(&msg, NULL, 0, 0))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
    }
    EnableWindow(hWnd, TRUE);
    SetActiveWindow(hWnd);
    return 0;
}

INT addUser() 
{
    HWND userClass = CreateWindow(szUserAccountClassName, L"Добавить", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, MAIN_FIELD_WIDTH, MAIN_FIELD_HEIGHT, NULL, NULL, GetModuleHandle(NULL), NULL);
    //HWND hLastName = CreateWindow(L"STATIC", L"Фамилия:", WS_VISIBLE | WS_CHILD, DESCRIPT_FIELD_POS_X, COUNT_FIELD_POS_X(0), DESCRIPT_FIELD_WIDTH, DESCRIPT_FIELD_HEIGHT, userClass, NULL, GetModuleHandle(NULL), NULL);
    //HMENU - внутренее поле в котором мы можем храннить вписанный текст
    HFONT fontTitle = CreateFont(FONT_THE_REGISTRATION_WINDOW, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Times New Roman");
    //FW_NORMAL - указывает тип шрифта (жирный, полужирный и тд.)
    //Italic - отвечает: true (шрифт наклоненный), fasle (шрифт не наклоненный). Как курсив в microsft word.
    //StrikeOut - отвечает: true (шрифт зачеркнут), false (шрифт не зачеркнут).
    HWND hFirtName = CreateWindow(L"STATIC", L"Имя:", WS_VISIBLE | WS_CHILD, DESCRIPT_FIELD_POS_X, COUNT_FIELD_POS_Y(0), DESCRIPT_FIELD_WIDTH(80), DESCRIPT_FIELD_HEIGHT, userClass, NULL, GetModuleHandle(NULL), NULL);
    HWND hLastName = CreateWindow(L"STATIC", L"Фамилия:", WS_VISIBLE | WS_CHILD, DESCRIPT_FIELD_POS_X, COUNT_FIELD_POS_Y(40), DESCRIPT_FIELD_WIDTH(80), DESCRIPT_FIELD_HEIGHT, userClass, NULL, GetModuleHandle(NULL), NULL);
    HWND hPhone = CreateWindow(L"STATIC", L"Телефон:", WS_VISIBLE | WS_CHILD, DESCRIPT_FIELD_POS_X, COUNT_FIELD_POS_Y(80), DESCRIPT_FIELD_WIDTH(80), DESCRIPT_FIELD_HEIGHT, userClass, NULL, GetModuleHandle(NULL), NULL);
    HWND hFisrstName = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER, INPUT_FIELD_POS_X, COUNT_FIELD_POS_Y(0), INPUT_FIELD_WIDTH, INPUT_FIELD_HEIGHT, userClass, (HMENU)IDM_ADD_MENU_FIRSTNAME, GetModuleHandle(NULL), NULL);
    HWND hLastInputFld = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER, INPUT_FIELD_POS_X, COUNT_FIELD_POS_Y(40), INPUT_FIELD_WIDTH, INPUT_FIELD_HEIGHT, userClass, (HMENU)IDM_ADD_MENU_LASTNAME, GetModuleHandle(NULL), NULL);
    HWND hPhoneInputFld = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER, INPUT_FIELD_POS_X, COUNT_FIELD_POS_Y(80), INPUT_FIELD_WIDTH, INPUT_FIELD_HEIGHT, userClass, (HMENU)IDM_ADD_MENU_PHONE, GetModuleHandle(NULL), NULL);
    HWND hBtnOK = CreateWindow(L"BUTTON", L"Ок", WS_VISIBLE | WS_CHILD | WS_BORDER, ACCEPT_BUTTON_POS_X, ACCEPT_BUTTON_POS_Y, ACCEPT_BUTTON_WIDTH, ACCEPT_BUTTON_HEIGHT, userClass, (HMENU)IDB_GIVE_CONSENT_USER_ADD, GetModuleHandle(NULL), NULL);
    HWND hBtnCancel = CreateWindow(L"BUTTON", L"Отмена", WS_VISIBLE | WS_CHILD | WS_BORDER, CANCEL_ADDING_ENTRY_POS_X, CANCEL_ADDING_ENTRY_POS_Y, CANCEL_ADDING_ENTRY_WIDTH, CANCEL_ADDING_ENTRY_HEIGHT, userClass, (HMENU)IDB_CANCELLING_USER_ADD, GetModuleHandle(NULL), NULL);
    //Приравнивание ресурса к HMENU нужно для всех типов окон с которым юзер взаимодействует: нажатие клавиши, ввод в поле и так далее.  
    SendMessage(hFirtName, WM_SETFONT, (WPARAM)fontTitle, TRUE);
    SendMessage(hPhone, WM_SETFONT, (WPARAM)fontTitle, TRUE);
    SendMessage(hLastName, WM_SETFONT, (WPARAM)fontTitle, TRUE);
    SendMessage(hFisrstName, WM_SETFONT, (WPARAM)fontTitle, TRUE);
    SendMessage(hLastInputFld, WM_SETFONT, (WPARAM)fontTitle, TRUE);
    SendMessage(hPhoneInputFld, WM_SETFONT, (WPARAM)fontTitle, TRUE);
    SendMessage(hBtnCancel, WM_SETFONT, (WPARAM)fontTitle, TRUE);
    SendMessage(hBtnOK, WM_SETFONT, (WPARAM)fontTitle, TRUE);
    ShowWindow(userClass, SW_SHOWDEFAULT);
    UpdateWindow(userClass);
    MSG msg;
    //msg - хранит сообщение которое получает окно
    while (IsWindow(userClass))
    {
        if (GetMessage(&msg, userClass, 0, 0)) 
        {
            //GetMessage - извлекает и обрабатывает сообщение от окна
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        //структура для обработки соообщения окна
    }
    return 0;
}

INT connectToServ()
{
    WSADATA wsd;
    CONST INT SIZE = 256;
    WCHAR mesErr[SIZE] = {};
    //WSADATA — структура в C++ для работы с сокетами (WinSock), которая содержит сведения о реализации сокетов Windows.
    DWORD dwErr = 0;
    //DWORD - 32-bit unsigend integer
    INT res = WSAStartup(MAKEWORD(2, 2), &wsd);
    //Функция WSAStartup должна быть первой функцией Windows Sockets, вызванной приложением или библиотекой DLL.
    dwErr = WSAGetLastError();
    if (res != 0)
    {
        wsprintf(mesErr, L"%s: %d", L"Ошибка иницализации данных сокета", WSAGetLastError());
        MessageBox(NULL, mesErr, L"Ошибка", MB_OK | MB_ICONERROR);
        WSACleanup();
        return 1;
    }
    //SOCKET - сетевой интферфейс для передачи данных на компьютер к примеру сервер
    //INVALID_SOCKET -1
    struct addrinfo* result = NULL, hints;
    //addrinfo - хранит информацию об адресе в сети
    ZeroMemory(&hints, sizeof(hints));
    //ZeroMemory - обнуляе память у объекта hints структуры adddrinfo*

    //* Инициализация типа протокола продключения
    hints.ai_family = AF_UNSPEC;
    //AF_UNSPEC - обычное подключение
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    res = getaddrinfo("127.0.0.1", PORT, &hints, &result);        //IP адрес клиента
    //если произойдет ошибка, переменная res получит код ошибки
    if (res != 0)
    {
        MessageBox(NULL, L"Ошибка получения клиентского адреса!", L"Ошибка", MB_OK | MB_ICONERROR);
        WSACleanup();
        //Очищает данные о сокете.
        return 1;
    }
    //f = INVALID_SOCKET;
    listenSock = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (listenSock == INVALID_SOCKET)
    {
        MessageBox(NULL, L"Сокет не создан!", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    res = connect(listenSock, result->ai_addr, (int)result->ai_addrlen);
    //ai_addr - ссылка на адерс;
    //ai_addrlen - размер адреса
    if (res == SOCKET_ERROR)
    {
        MessageBox(NULL, L"Ошибка подключения к серверу", L"Ошибка!", MB_OK | MB_ICONERROR);
        closesocket(listenSock);
        listenSock = INVALID_SOCKET;
        return 1;
    }
    freeaddrinfo(result);
    //очищаем память сокета от лишней информации.
    if (listenSock == INVALID_SOCKET)
    {
        MessageBox(NULL, L"Unable connect to server", L"Error", MB_OK | MB_ICONERROR);
        WSACleanup();
        return res;
    }
    return  0;
}

INT disconnectFromServ(SOCKET listenSock) 
{
    INT res = shutdown(listenSock, SD_SEND);
    //shutdown - функция завершения работы отключает отправку или получение в сокете.
    if (res == SOCKET_ERROR)
    {
        MessageBox(NULL, L"Ошибка закрытия сокета!", L"Ошибка", MB_OK | MB_ICONERROR);
        closesocket(listenSock);
        WSACleanup();
        return res;
    }
    closesocket(listenSock);
    WSACleanup();
}
ATOM AddingEntryClass(HINSTANCE hInstance) 
{
    WNDCLASSEX wcex;
    //WNDCLASSEXW - Содержит сведения о классе окна.
    ZeroMemory(&wcex, sizeof(wcex));
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = AddNewUserWndProc;
    //lpfnWndProc - указатель на зарегестрированное и созданное окно.
    wcex.cbClsExtra = 0;
    //Выделение дополнительных байт для класса после его регистрации, память 
    //будет привязана к самому классу, а не к конкретному окну.
    wcex.cbWndExtra = 0;
    //Выделение дополнительных байт для каждого окна, так как каждое окно будет уникальным,
    //выделена память будет сохранена для окна пока оно будет существовать.
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(NULL, MAKEINTRESOURCE(IDI_MYCHAT));;
    wcex.hCursor = LoadCursor(hInst, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = szUserAccountClassName;
    return RegisterClassExW(&wcex);
}

ATOM AuthorizationFormClass(HINSTANCE hInstance) 
{
    WNDCLASSEX wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndAuthorizationForm;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MYCHAT));
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = szWndAthorizationClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&wcex);
}

ATOM UserWndProcClass(HINSTANCE hInstance)
{
    //ATOM - 2 байтовых WORD.
    WNDCLASSEX wcex;
    wcex.cbSize         = sizeof(WNDCLASSEX);
    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    //CS_HREDRAW - перерисовывает окно при перемещении или изменении размера клиентской части (окна).
    //CS_VREDRAW - перерисовывает окно при перемещении или изменении высоты клиентской части (окна).
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MYCHAT));
    wcex.hCursor        = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MYCHAT);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

ATOM AuthorizationClass(HINSTANCE hInstance)
{
    WNDCLASSEX wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    //CS_HREDRAW - перерисовывает окно при перемещении или изменении размера клиентской части (окна).
    //CS_VREDRAW - перерисовывает окно при перемещении или изменении высоты клиентской части (окна).
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MYCHAT));
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = szAutorization;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&wcex);
}
ATOM AdditionalInfoClass(HINSTANCE hInstance)
{
    WNDCLASSEX wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndExtraInfo;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MYCHAT));
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = szAdditionalInfoClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&wcex);
}

INT getNumberStr(CONST WCHAR** array) 
{
    INT count = 0;
    while (array[count++][0] != L'\0');
    return count-1;
}

INT addAdditionalInfo() 
{
    HWND mainWin = CreateWindow(szAdditionalInfoClass, L"My Chat", WS_OVERLAPPED | WS_CAPTION | WS_MINIMIZEBOX | WS_SYSMENU, CW_USEDEFAULT, CW_USEDEFAULT, ADDITIONAL_INFO_WIDTH, ADDITIONAL_INFO_HEIGHT, NULL, NULL, GetModuleHandle(NULL), NULL);
    HFONT hFont = CreateFont(FONT_THE_REGISTRATION_WINDOW, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Times New Roman");
    HWND extraMail = CreateWindow(L"STATIC", L"Укажите почту, как дополнительное средство для связи:", WS_CHILD | WS_VISIBLE, DESCRIPT_EMAIL_AS_EXTRA_INFO_POS_X, DESCRIPT_EMAIL_AS_EXTRA_INFO_POS_Y, DESCRIPT_EMAIL_AS_EXTRA_INFO_POS_WIDTH, DESCRIPT_EMAIL_AS_EXTRA_INFO_POS_HEIGHT, mainWin, NULL, GetModuleHandle(NULL), NULL);
    HWND emailInput = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, EMAIL_INPUT_FIELD_POS_X, EMAIL_INPUT_FIELD_POS_Y, EMAIL_INPUT_FIELD_POS_WIDTH, EMAIL_INPUT_FIELD_POS_HEIGHT, mainWin, (HMENU)IDR_REGISTRATION_EMAIL, GetModuleHandle(NULL), NULL);
    HWND skipButton = CreateWindow(L"BUTTON", L"Пропустить", WS_CHILD | WS_VISIBLE, EMAIL_SKIP_BUTTON_POS_X, EMAIL_SKIP_BUTTON_POS_Y, EMAIL_SKIP_BUTTON_POS_WIDTH, EMAIL_INPUT_FIELD_POS_HEIGHT, mainWin, (HMENU)IDB_ENTERING_EMAIL_SKIP, GetModuleHandle(NULL), NULL);
    HWND accessButton = CreateWindow(L"BUTTON", L"Принять", WS_CHILD | WS_VISIBLE, EMAIL_ACCESS_BUTTON_POS_X, EMAIL_ACCESS_BUTTON_POS_Y, EMAIL_ACCESS_BUTTON_POS_WIDTH, EMAIL_ACCESS_BUTTON_POS_HEIGHT, mainWin, (HMENU)IDB_ENTERING_EMAIL_ACCEPT, GetModuleHandle(NULL), NULL);
    HWND hDataEdit = CreateWindow(L"STATIC", L"Дата Рождения:", WS_CHILD | WS_VISIBLE, EXTRA_REG_DATA_EDIT_POS_X, EXTRA_REG_DATA_EDIT_POS_Y, EXTRA_REG_DATA_EDIT_WIDTH, EXTRA_REG_DATA_EDIT_HEIGHT, mainWin, NULL, hInst, NULL);
    HWND hDyasBox = CreateWindow(L"COMBOBOX", L"", CBS_DROPDOWN | WS_VSCROLL | WS_CHILD | WS_VISIBLE, EXTRA_REG_DAY_COMBO_POS_X, EXTRA_REG_DAY_COMBO_POS_Y, EXTRA_REG_DAY_COMBO_WIDTH, EXTRA_REG_DAY_COMBO_HEIGHT, mainWin, (HMENU)IDC_EXTRA_WIN_COMB_DAYS, GetModuleHandle(NULL), NULL);
    //WS_CHILD - указывает (связывает) объект с окном, то есть указывает что объект будет являться частью окна
    HWND hMonthBox = CreateWindow(L"COMBOBOX", L"", CBS_DROPDOWN | WS_VSCROLL | WS_CHILD | WS_VISIBLE, EXTRA_REG_MONTH_COMBO_POS_X, EXTRA_REG_MONTH_COMBO_POS_Y, EXTRA_REG_MONTH_COMBO_WIDTH, EXTRA_REG_MONTH_COMBO_HEIGHT, mainWin, (HMENU)IDC_EXTRA_WIN_COMB_MONTHS, GetModuleHandle(NULL), NULL);
    HWND hYearsBox = CreateWindow(L"COMBOBOX", L"", CBS_DROPDOWN | WS_VSCROLL | WS_CHILD | WS_VISIBLE, 170, 160, 90, 220, mainWin, (HMENU)IDC_EXTRA_WIN_COMB_YEARS, GetModuleHandle(NULL), NULL);
    SendMessage(extraMail, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(emailInput, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hDataEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hDyasBox, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hMonthBox, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hYearsBox, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(skipButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(accessButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    for (int i = 0; i < 31; ++i) 
    {
        SendMessage(hDyasBox, CB_ADDSTRING, 0, (LPARAM)numberOfDays[i]);
    }
    SendMessage(hDyasBox, CB_SETCURSEL, (WPARAM)0, (LPARAM)0);
    //CB_SETCURSEL - используется для програмного выбора элемента в списке элемента управления «поле со списком» (combo box)
    for (int i = 0; i < 12; ++i) 
    {
        SendMessage(hMonthBox, CB_ADDSTRING, 0, (LPARAM)numberOfMonths[i]);
    }
    SendMessage(hMonthBox, CB_SETCURSEL, (WPARAM)0, (LPARAM)0);
    INT strLength = getNumberStr(numberOfDates);
    for (int i = 0; i < strLength; ++i) 
    {
        SendMessage(hYearsBox, CB_ADDSTRING, 0, (LPARAM)numberOfDates[i]);
    }
    SendMessage(hYearsBox, CB_SETCURSEL, (WPARAM)0, (LPARAM)0);
    ShowWindow(mainWin, SW_SHOWDEFAULT);
    MSG msg;
    while (IsWindow(mainWin)) 
    {
        if (GetMessage(&msg, NULL, 0, 0)) 
        //Второй параметр отвечает за обработку сообщений происходящий в окне, ставим NULL, тем самым указываем что нужно 
        //обрабатывать все сообщения, а не только внутри окна программы
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return 0;
}

INT authorizationForm() 
{
    HWND registrWin = CreateWindow(szAutorization, L"My Chat", WS_OVERLAPPED | WS_CAPTION | WS_MINIMIZEBOX | WS_SYSMENU, CW_USEDEFAULT, CW_USEDEFAULT, REGISTRATION_WINDOW_WIDTH, REGISTRATION_WINDOW_HEIGHT, NULL, NULL, GetModuleHandle(NULL), NULL);
    //WS_OVERLAPPEDWIDNOW - создаёт перекрывающее окно границы которого можно двигать влево/вправо или вверх/вниз.
    //WS_CAPTION + WS_SYSMENU - позволяет отобразить кнопки окна такие как: закрыть, свернуть, расширить и тд.
    RECT rc;
    GetClientRect(registrWin, &rc);
    //получаем длину окна
    HWND tabCrl = CreateWindow(WC_TABCONTROL, L"", WS_CHILD | WS_CLIPSIBLINGS | WS_VISIBLE, 0, 0, rc.right, rc.bottom, registrWin, (HMENU)IDB_REGISTER_TABCONTROL, GetModuleHandle(NULL), NULL);
    //rc.right - длина
    //rc.buttom - ширина
    TCITEM tct;
    CONST WCHAR* str[2] = { L"Регистрация", L"Авторизация" };
    //str[2] - двухмерный массив
    tct.mask = TCIF_TEXT | TCIF_IMAGE;
    tct.iImage = -1;
    //iImage - индекс в списке изображений элемента управления «вкладка» или -1, если для вкладки нет изображения.
    tct.pszText = (LPWSTR)str[0];
    //pszText - указатель на строку с завершающим нулем, содержащую текст вкладки при установке информации об элементе. 
    TabCtrl_InsertItem(tabCrl, 0, &tct);
    tct.pszText = (LPWSTR)str[1];
    TabCtrl_InsertItem(tabCrl, 1, &tct);
    HFONT hFont = CreateFont(FONT_THE_REGISTRATION_WINDOW, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Times New Roman");
    HWND hNumPhone = CreateWindow(L"STATIC", L"Номер телефона:", WS_CHILD | WS_VISIBLE, REGISTRATION_PHONE_FIELD_POS_X, REGISTRATION_PHONE_FIELD_POS_Y, REGISTRATION_PHONE_FIELD_POS_WIDTH, REGISTRATION_PHONE_FIELD_POS_HEIGHT, registrWin, (HMENU)IDM_REGISTER_PHONE, GetModuleHandle(NULL), NULL);
    HWND hEmail = CreateWindow(L"STATIC", L"Почта:", WS_CHILD, REGISTRATION_EMAIL_DATA_POS_X, REGISTRATION_EMAIL_DATA_POS_Y, REGISTRATION_EMAIL_DATA_WIDTH, REGISTRATION_EMAIL_DATA_HEIGHTS, registrWin, (HMENU)IDM_REGISTER_EMAIL, GetModuleHandle(NULL), NULL);
    HWND hEnteringPhoneByReg = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, INPUT_REGISTERED_PHONE_POS_X, INPUT_REGISTERED_PHONE_POS_Y, INPUT_REGISTERED_PHONE_POS_WIDTH, INPUT_REGISTERED_PHONE_POS_HEIGHT, registrWin, (HMENU)IDR_REGISTRATION_PHONE, GetModuleHandle(NULL), NULL);
    //WS_VISIBLE - при запуске программы делает поле: STATIC, EDIT, BUTTON и тд. видимым в окне программы.
    HWND hEnteringPhoneByLogin = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, INPUT_REGISTERED_PHONE_POS_X, INPUT_REGISTERED_PHONE_POS_Y, INPUT_REGISTERED_PHONE_POS_WIDTH, INPUT_REGISTERED_PHONE_POS_HEIGHT, registrWin, (HMENU)IDR_LOGIN_PHONE, GetModuleHandle(NULL), NULL);
    HWND hEnteringEmailByLogin = CreateWindow(L"EDIT", L"", WS_CHILD | WS_BORDER, 10, 140, 360, 32, registrWin, (HMENU)IDR_LOGIN_EMAIL, GetModuleHandle(NULL), NULL);
    HWND hReg = CreateWindow(L"BUTTON", L"Зарегистрироваться", WS_CHILD | WS_VISIBLE | WS_BORDER, REGISTRATION_BY_PHONE_POS_X, REGISTRATION_BY_PHONE_POS_Y, REGISTRATION_BY_PHONE_POS_WIDTH, REGISTRATION_BY_PHONE_POS_HEIGHT, registrWin, (HMENU)IDB_REGISTER_REGIST, GetModuleHandle(NULL), NULL);
    HWND hAccept = CreateWindow(L"BUTTON", L"Войти", WS_CHILD | WS_BORDER, LOG_IN_TO_REGISTER_POX_X, LOG_IN_TO_REGISTER_POX_Y, LOG_IN_TO_REGISTER_POX_WIDTH, LOG_IN_TO_REGISTER_POX_HEIGHT, registrWin, (HMENU)IDB_REGISTER_ATHORIZ_ACCEPT, GetModuleHandle(NULL), NULL);
    SendMessage(hNumPhone, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hEmail, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hEnteringPhoneByReg, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hEnteringPhoneByLogin, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hEnteringEmailByLogin, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hReg, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hAccept, WM_SETFONT, (WPARAM)hFont, TRUE);
    ShowWindow(registrWin, SW_SHOWDEFAULT);
    MSG msg;
    while (IsWindow(registrWin))
    {
        if (GetMessage(&msg, registrWin, 0, 0))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return 0;
}

INT sendEntryToServ(SOCKET lSocket, HWND hWnd) 
{
    CONST INT SIZE = 2000;
    WCHAR wcFirstName[SIZE]{};
    WCHAR wcLastName[SIZE]{};
    WCHAR wcNumPhone[SIZE]{};
    //WCHAR wcEmail[SIZE]{};
    CHAR chFirstname[SIZE]{};
    CHAR chLastName[SIZE]{};
    CHAR chNumPhone[SIZE]{};
    CHAR contactData[SIZE]{};
    GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_FIRSTNAME), wcFirstName, SIZE);
    GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_LASTNAME), wcLastName, SIZE);
    GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_PHONE), wcNumPhone, SIZE);
    //GetWindowText(GetDlgItem(hWnd, IDM_ADD_MENU_EMAIL), wcEmail, SIZE);
    WideCharToMultiByte(codePage, 0, wcFirstName, wcslen(wcFirstName)+1, chFirstname, SIZE, NULL, NULL);
    WideCharToMultiByte(codePage, 0, wcLastName, wcslen(wcLastName)+1, chLastName, SIZE, NULL, NULL);
    WideCharToMultiByte(codePage, 0, wcNumPhone, wcslen(wcNumPhone)+1, chNumPhone, SIZE, NULL, NULL);
    //WideCharToMultiByte(codePage, 0, wcEmail, wcslen(wcEmail)+1, chEmail, SIZE, NULL, NULL);
    strcpy_s(contactData, chFirstname);
    strcat_s(contactData, ",");
    strcat_s(contactData, chLastName);
    strcat_s(contactData, ",");
    strcat_s(contactData, chNumPhone);
    strcat_s(contactData, "/CHECKING_CONTACT_DATA");
    INT iResult = send(lSocket, contactData, strlen(contactData) + 1, 0);
    if (iResult == INVALID_SOCKET) 
    {
        MessageBox(NULL, L"Ошибка оптравки данных на сервер!", L"Ошибка", NULL);
        return 1;
    }
    return 0;
}

LRESULT CALLBACK UserWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) 
{
    switch (message) 
    {
    case WM_COMMAND:
    {
        switch (LOWORD(wParam)) 
        {
        case IDB_ADD_USER:
            addUser();
            if (updateList(GetDlgItem(hWnd, IDM_MAIN_USER_LIST)) == 1) 
            {
                return 1;
            }
            break;
        case IDB_MODIFY_USER:
            classModUserInfo(hWnd, SendMessage(GetDlgItem(hWnd, IDM_MAIN_USER_LIST), LB_GETCURSEL, 0, 0));
            break;
        case IDB_DELETE_USER:
            deleteUser(SendMessage(GetDlgItem(hWnd, IDM_MAIN_USER_LIST), LB_GETCURSEL, 0, 0));
            //SendMessage(GetDlgItem(hWnd, IDM_USER_LIST), LB_GETCURSEL, 0, 0) - конструкция 
            //чтобы получить id/индекс выбранного пользователя
            //LB_GETCURSEL - флаг на получение индекса пользователя из дескриптора и всё это
            //выполняется через SendMessage работающий с системой Windows
            if (updateList(GetDlgItem(hWnd, IDM_MAIN_USER_LIST)) == 1)
            {
                return 1;
            }
            break;
        /*case IDB_CANCEL:
            SendMessage(hWnd, WM_CLOSE, 0, NULL);
            break;*/
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
        break;
    case WM_DESTROY:
        return 0;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT checkTables()
{
    sqlite3* db;
    CONST INT SIZE = 2000;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);            //sqlite_open - открывает если файл найден или если файл не найден, тогда создааёт его
    if (res)
    //похожий вариант прочтения:
    //if(res != 0) 
    {
        MessageBox(NULL, L"База данных не подключена!", L"Ошибка!", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        //sqlite3_close - прерывает связь с базой данных
        return 1;
    }
    const char* groupTable = "SELECT COUNT(*) FROM sqlite_master WHERE type = 'table' AND name = 'groups';";
    //sqlite_master - хранит количество таблиц
    sqlite3_stmt* stmt;
    //sqlite3_stmt - структура где хранится информация таблице которая была создана с помощью sql-запроса, 
    //который находится в const char* переменной
    INT status = -1;;
    if (sqlite3_prepare_v2(db, groupTable, -1, &stmt, NULL) == SQLITE_OK)
    //sqlite3_prepare_v2 - создает структур откуда мы будем брать наши результаты
    {
        INT curRow = sqlite3_step(stmt);
        //sqlite3_step - двигаемся по записям из таблицы вынимая, каждую запись
        if (curRow == SQLITE_ROW)
            //SQLITE_ROW - идентификатор строки
            //Если int переменная получает значение sqlite_row, то это значит строка найденна
        {
            INT countRows = sqlite3_column_int(stmt, 0);
            //sqlite3_column_int - выводит текущий индекс колонки
            if (countRows == 0)
            {
                //MessageBox(NULL, L"Ни одной группы не найдено!\nСоздаём новую...", L"Информация", MB_OK | MB_ICONERROR);
                const char* createTable = "CREATE TABLE groups" 
                "(group_id PRIMARY KEY NOT NULL, group_name TEXT NOT NULL);";
                //char** errorTgroup = mesError;        //Как вариант.
                char* msg = NULL;
                try {
                    //if(sqlite3_exec(db, createTable, NULL, NULL, &msg) != SQLITE_OK);
                    INT status = sqlite3_exec(db, createTable, NULL, NULL, &msg);
                    if(status != SQLITE_OK)
                    {
                        MessageBox(NULL, L"Ошибка при создании таблицы группы", L"Ошибка", MB_OK | MB_ICONERROR);
                        throw "SQL-ERROR";
                    }
                }
                catch (...)
                {
                    WCHAR errorMes[SIZE];
                    size_t szType;
                    mbstowcs_s(&szType, errorMes, msg, SIZE);
                    msg = cleaningMemory(msg);
                    writtingDownLog(errorMes);
                    free(msg);
                    msg = NULL;
                    sqlite3_finalize(stmt);
                    sqlite3_close(db);
                    return 1;
                }
            }
        }
        sqlite3_finalize(stmt);
        //sqlite3_finalize - очищает память от переменной.
    }
    const char* userTable = "SELECT COUNT(*) FROM sqlite_master WHERE type = 'table' and name = 'users';";
    if (sqlite3_prepare_v2(db, userTable, -1, &stmt, NULL) == SQLITE_OK)
    {
        INT curRow = sqlite3_step(stmt);
        if (curRow == SQLITE_ROW)
        {
            INT countRows = sqlite3_column_int(stmt, 0);
            if (countRows == 0)
            {
                const char* createTable =
                    "CREATE TABLE users ("
                    "user_id INT PRIMARY KEY NOT NULL,"
                    "nickname TEXT NOT NULL,"
                    "phone INT NOT NULL,"
                    "email TEXT NULL,"
                    "birthday date NULL,"
                    "icon BLOB NULL,"
                    "path_icon TEXT NULL,"
                    "BIO TEXT NULL,"
                    "last_login TEXT NULL);";
                char* msg = NULL;
                try {
                    //if(sqlite3_exec(db, createTable, NULL, NULL, &msg) != SQLITE_OK);
                    status = sqlite3_exec(db, createTable, NULL, NULL, &msg);
                    if(status != SQLITE_OK)
                    {
                        MessageBox(NULL, L"Ошибка при создании таблицы пользователь", L"Ошибка", MB_OK | MB_ICONERROR);
                        throw "SQL-ERROR";
                    }
                }
                catch (...)
                {
                    CONST INT SIZE = 2000;
                    WCHAR errorMes[SIZE];
                    size_t szType;
                    mbstowcs_s(&szType, errorMes, msg, SIZE);
                    msg = cleaningMemory(msg);
                    writtingDownLog(errorMes);
                    free(msg);
                    msg = NULL;
                    sqlite3_close(db);
                    sqlite3_finalize(stmt);
                    return 1;
                }
                
            }
        }
        sqlite3_finalize(stmt);
    }
    const char* messageTable = "SELECT COUNT(*) FROM sqlite_master WHERE type ='table' AND name = 'messages';";
    if (sqlite3_prepare_v2(db, messageTable, -1, &stmt, NULL) == SQLITE_OK)
    {
        INT curRow = sqlite3_step(stmt);
        if (curRow == SQLITE_ROW)
        {
            INT countRows = sqlite3_column_int(stmt, 0);
            if (countRows == 0)
            {
                //MessageBox(NULL, L"Таблица сообщений не создана! Создаём новую", L"ИНФО", MB_OK | MB_ICONINFORMATION);
                const char* createTable = "CREATE TABLE messages("
                    "message_id INT PRIMARY KEY NOT NULL,"
                    "text_field TEXT NOT NULL,"
                    "file_field BLOB,"
                    "sender INT,"
                    "`group` INT,"
                    "recipient INT,"
                    "sending_time INT,"
                    "FOREIGN KEY (sender) REFERENCES contacts(contact_id),"
                    "FOREIGN KEY (recipient) REFERENCES users(user_id),"
                    "FOREIGN KEY (`group`) REFERENCES groups(group_id));";
                char* msg = NULL;
                try {
                    status = sqlite3_exec(db, createTable, NULL, NULL, &msg);
                    //Пятый аргумент в sqlite3_exec - записывает ошибку в переменную char указатель (char*) которую мы передали.
                    if (status != SQLITE_OK)
                    {
                        MessageBox(NULL, L"Ошибка при создании таблицы сообщение", L"Инфо", MB_OK | MB_ICONERROR);
                        throw "SQL-ERROR";
                        
                    }
                }
                catch (...)
                {
                    CONST INT SIZE = 2000;
                    WCHAR errorMes[SIZE];
                    size_t szType;
                    mbstowcs_s(&szType, errorMes, msg, SIZE);
                    msg = cleaningMemory(msg);
                    writtingDownLog(errorMes);
                    free(msg);
                    msg = NULL;
                    sqlite3_close(db);
                    sqlite3_finalize(stmt);
                    return 1;
                }
            }
        }
        sqlite3_finalize(stmt);
    }
    const char* contactListTable = "SELECT COUNT(*) FROM sqlite_master WHERE type ='table' AND name ='contacts';";
    if (sqlite3_prepare_v2(db, contactListTable, -1, &stmt, 0) == SQLITE_OK)
    //const char* zSql, SQL     - выражение(в кодировке UTF - 8)
    //int nByte,                - максимальный размер в байтах строки zSql
    //sqlite3_stmt **ppStmt,    - указатель на компилируемое выражение sqlite3_stmt
    //const char** pzTail       - указатель на неиспользуемую часть zSql
    {
        INT curRow = sqlite3_step(stmt);
        if (curRow == SQLITE_ROW) 
        {
            INT countRows = sqlite3_column_int(stmt, 0);
            if (countRows == 0) 
            {
                //MessageBox(NULL, L"Таблица списка контактов пользователя не была создана! Создаём новую", L"ИНФО", MB_OK | MB_ICONINFORMATION);
                const char* createTable = "CREATE TABLE contacts("
                    "contact_id INT PRIMARY KEY NOT NULL,"
                    "first_name TEXT NOT NULL,"
                    "last_name TEXT NOT NULL,"
                    "phone INT NOT NULL,"
                    "email TEXT NULL,"
                    "birth_day TEXT NULL,"
                    "icon BLOB NULL,"
                    "BIO text NULL,"
                    "last_login TEXT NULL);";
                char* msg = NULL;
                try 
                {
                    //if (sqlite3_exec(db, createTable, NULL, NULL, &msg) != SQLITE_OK)
                    status = sqlite3_exec(db, createTable, NULL, NULL, &msg);
                    if(status != SQLITE_OK)
                    {
                        MessageBox(NULL, L"Ошибка при создании таблицы контактов пользователя", L"Инфо", MB_OK | MB_ICONERROR);
                        throw ("SQL-ERROR");
                    }
                }
                catch (...) 
                {
                    CONST INT SIZE = 2000;
                    WCHAR errorMes[SIZE];
                    size_t szType;
                    mbstowcs_s(&szType, errorMes, msg, SIZE);
                    msg = cleaningMemory(msg);
                    writtingDownLog(errorMes);
                    free(msg);
                    msg = NULL;
                    sqlite3_close(db);
                    sqlite3_finalize(stmt);
                    return 1;
                }
            }
        }
        sqlite3_finalize(stmt);
        //stmt - обязательно очищать от старых данных, чтобы во время другого запрооса не получить ошибку: "database is locked".
    }
    sqlite3_close(db);
    //Контроль за закрытием и открытием базы данных обязательный иначе получим ошибку: "database is locked".
    return 0;
}

INT accountSearch(HWND hField, HWND hList) 
{
    SendMessage(hList, LB_RESETCONTENT, NULL, NULL);
    sqlite3* db;
    INT result = sqlite3_open("DatabaseMessanger.db", &db);
    if (result) 
    {
        MessageBox(NULL, L"Ошибка подключения к базе данных", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return 1;
    }
    CONST INT SIZE = 256;
    WCHAR wStr[SIZE] = {};
    //Фигурные скобки после знака равно при объявлении WCHAR/CHAR массива служат для его 
    //инициализации и присваивания нуль-терминатора (\0) в конец строки 
    CHAR chStr[SIZE] = {};
    CHAR chFirstName[SIZE] = {};
    CHAR chLastName[SIZE] = {};
    WCHAR wFirstName[SIZE] = {};
    WCHAR wLastName[SIZE] = {};
    GetWindowText(hField, wStr, SIZE);
    if (wcscmp(wStr, L"") == 0) 
    {
        if (updateList(hList) == 1) 
        {
            return 1;
        }
        return 0;
    }
    WideCharToMultiByte(codePage, 0, wStr, SIZE + 1, chStr, SIZE, NULL, NULL);
    sqlite3_stmt* stmt;
    char getUserFirstName[1024] = "SELECT nickname FROM users WHERE nickname LIKE '%";
    strcat_s(getUserFirstName, chStr);
    strcat_s(getUserFirstName, "%'");
    if (sqlite3_prepare_v2(db, getUserFirstName, -1, &stmt, NULL) == SQLITE_OK) 
    {
        INT curRow;
        while ((curRow = sqlite3_step(stmt)) == SQLITE_ROW)
        {
            strcpy_s(chFirstName,reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
            strcpy_s(chLastName, reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
            //reinterpret_cast - делает преобразование без проверки в отличие от static_cast
            MultiByteToWideChar(codePage, 0, chFirstName, strlen(chFirstName) + 1, wFirstName, SIZE);
            //strlen - расчет количества символов для ansi инча char строки
            //wcslen - расчет количества символом для wide char строки
            MultiByteToWideChar(codePage, 0, chLastName, strlen(chLastName) + 1, wLastName, SIZE);
            WCHAR toList[SIZE] = {};
            wcscpy_s(toList, wFirstName);
            wcscat_s(toList, L" ");
            wcscat_s(toList, wLastName);
            SendMessage(hField, LB_ADDSTRING, NULL, (LPARAM)chFirstName);
        }
    }
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return 0;
}

INT getUrl(CHAR* recvBuf) 
{
    INT i = 0;
    INT p = 0;
    CONST INT SIZE = 1024;
    CHAR command[SIZE]{};
    while (recvBuf[i] != '/') 
    {
        i++;
    }
    i++;
    while (recvBuf[i] != '\0') 
    {
        command[p] = recvBuf[i];
        i++;
        p++;
    }
    if (!strcmp(command, "REGISTRATION"))
    {
        return 0;
    }
    if (!strcmp(command, "AUTHORIZATION"))
    {
        return 1;
    }
    if (!strcmp(command, "CONTACTS")) 
    {
        return 2;
    }
    if (!strcmp(command, "SEND_MESSAGE_FAILED")) 
    {
        MessageBox(NULL, L"Ошибка отправки соощения!", L"Ошибка", MB_OK | MB_ICONERROR);
        return -1;
    }
    if (!strcmp(command, "MESSAGES_IS")) 
    {
        return 3;
    }
    if (!strcmp(command, "MESSAGES_IS_NOT") || !strcmp(command, "EXISTS"))
    {
        return -1;
    }
    if (!strcmp(command, "DOES_NOT_EXIST")) 
    {
        return 4;
    }
    if (!strcmp(command, "SENDING_LAST_MESSAGE")) 
    {
        return 5;
    }
    if (!strcmp(command, "IS_LAST_MESSAGE")) 
    {
        return 6;
    }
    return -1;
}

INT insertUserDataToLocalDB(CHAR* id, CHAR* nickname, CHAR* numPhone, CHAR* email) 
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res)
    {
        MessageBox(NULL, L"База данных не подключена!", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    CONST INT SIZE = 1024;
    CHAR command[SIZE]{};
    strcpy_s(command, "INSERT INTO users(user_id, nickname, phone, email,status)VALUES(");
    strcat_s(command, id);
    strcat_s(command, ",");
    strcat_s(command, "'");
    strcat_s(command, nickname);
    strcat_s(command, "'");
    strcat_s(command, ",");
    strcat_s(command, numPhone);
    strcat_s(command, ",");
    strcat_s(command, "'");
    strcat_s(command, email);
    strcat_s(command, "',0");
    strcat_s(command, ");");
    char* msg;
    try 
    {
        if(sqlite3_exec(db, command, NULL, NULL, &msg) != SQLITE_OK)
        {
            MessageBox(NULL, L"Ошибка добавления аккаунта в базу данных клиента!", L"Ошибка", MB_OK | MB_ICONERROR);
            throw "SQL-Error";
        }
        msg = cleaningMemory(msg);
        sqlite3_close(db);
        return 0;
    }
    catch (...) 
    {
        CONST INT SIZE = 2000;
        WCHAR mesError[SIZE];
        size_t n_size;
        mbstowcs_s(&n_size, mesError, msg, SIZE);
        msg = cleaningMemory(msg);
        writtingDownLog(mesError);
        return 1;
    }
}

BOOL getStringFromArr(INT& indexI, INT& indexK, CHAR* chSource, CHAR* chDest) 
{
    while (chSource[indexI] != ',' && chSource[indexI] != ';' && chSource[indexI] != '/')
    {
        chDest[indexK] = chSource[indexI];
        indexK++;
        indexI++;
    }
    indexI++;
    chDest[indexK] = '\0';
    indexK = 0;
    return TRUE;
}

INT insertServDataToDB(CHAR* recvBuf) 
{
    INT i = 1;
    CONST INT SIZE = 512;
    CHAR id[SIZE], nickname[SIZE], email[SIZE], numPhone[SIZE];
    while (recvBuf[i] != ']')
    {
        INT k = 0;
        getStringFromArr(i, k, recvBuf, id);
        getStringFromArr(i, k, recvBuf, nickname);
        getStringFromArr(i, k, recvBuf, numPhone);
        getStringFromArr(i, k, recvBuf, email);
        insertUserDataToLocalDB(id, nickname, numPhone, email);
    }
    return 0;
}

INT recievedRegData(CHAR* recvBuf) 
{
    CONST INT SIZE = 1024;
    CHAR command[SIZE]{};
    INT i = 0;
    while (recvBuf[i] != '/') 
    {
        command[i] = recvBuf[i];
        i++;
    }
    if (!strcmp(command, "CREATED"))
    {
        return 0;
    }
    if (!strcmp(command, "EXIST")) 
    {
        return 1;
    }
    return -1;
}

BOOL recievedResponse(CHAR* recvBuf) 
{
    CONST INT SIZE = 1024;
    CHAR command[SIZE]{};
    INT i = 0;
    while (recvBuf[i] != '/') 
    {
        command[i] = recvBuf[i];
        i++;
    }
    if (!strcmp(command, "NOEXIST"))
    {
        return 0;
    }
    if (!strcmp(command, "EXIST"))
    //!res - res == 0
    {
        return 1;
    }
    return -1;
}

BOOL insertDataToLocalDB(CHAR* recvBuf) 
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res) 
    {
        MessageBox(NULL, L"Ошибка подключения к базе данных", L"Ошибка", MB_OK | MB_ICONERROR);
        return FALSE;
    }
    CONST INT SIZE = 2000;
    CONST INT SIZEID = 512;
    INT lastID = 0;
    WCHAR wcID[SIZEID]{};
    CHAR chID[SIZEID]{};
    CHAR senderPhone[SIZEID]{};
    CHAR chMsg[SIZE]{};
    CHAR buffer[SIZE]{};
    CHAR chRecPhone[SIZE]{};
    INT i = 0;
    INT k = 0;
    while (recvBuf[i++] != '*');
    getStringFromArr(i, k, recvBuf, senderPhone);
    sender.setNumberPhone(senderPhone);
    CHAR command[SIZE]{}; 
    sqlite3_stmt* stmt;
    i = 0;
    while (recvBuf[i] != '*') 
    {
        strcpy_s(command,"SELECT COUNT(*) FROM messages");
        if (sqlite3_prepare_v2(db, command, -1, &stmt, NULL) == SQLITE_OK)
        {
            INT nextRow = sqlite3_step(stmt);
            if (nextRow == SQLITE_ROW) 
            {
                lastID = sqlite3_column_int(stmt, 0);
            }
        }
        sqlite3_finalize(stmt);
        getStringFromArr(i, k, recvBuf, chMsg);
        strcpy_s(chRecPhone, userInfo.numberPhone());
        strcpy_s(command, "INSERT INTO messages (message_id, text_field, sender, recipient)VALUES(");
        wsprintf(wcID, L"%d", lastID);
        WideCharToMultiByte(codePage, 0, wcID, wcslen(wcID) + 1, chID, SIZEID, NULL, NULL);
        strcat_s(command, chID);
        strcat_s(command, ", '");
        strcat_s(command, chMsg);
        strcat_s(command, "', (SELECT contact_id FROM contacts as cont WHERE cont.phone = ");
        strcat_s(command, senderPhone);
        strcat_s(command, "), (SELECT user_id FROM users as u WHERE u.phone = ");
        strcat_s(command, chRecPhone);
        strcat_s(command, "));");
        char* msg = NULL;
        try
        {
            res = sqlite3_exec(db, command, NULL, NULL, &msg);         
        }
        catch (...)
        {
            WCHAR errors[SIZE]{};
            size_t n_size;
            mbstowcs_s(&n_size, errors, SIZE, msg, SIZE);
            msg = cleaningMemory(msg);
            writtingDownLog(errors);
            sqlite3_close(db);
            return FALSE;
        }
        //sqlite3_finalize(stmt);
    }
    sqlite3_close(db);
    return TRUE;
}

BOOL showMessages(HWND hwList) 
{
    SendMessage(hwList, LB_RESETCONTENT, NULL, NULL);
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res) 
    {
        MessageBox(NULL, L"Ошибка при подключении к базе данных!", L"Ошибка", MB_OK | MB_ICONERROR);
        return FALSE;
    }
    CONST INT SIZE = 1024;
    CHAR recipPhone[SIZE]{};
    CHAR senderPhone[SIZE]{};
    strcpy_s(recipPhone, userInfo.numberPhone());
    strcpy_s(senderPhone, sender.numberPhone());
    CHAR command[SIZE] = "SELECT text_field FROM messages as m INNER JOIN contacts as cont ON m.sender = cont.contact_id AND cont.phone = '";
    strcat_s(command, senderPhone);
    strcat_s(command, "' INNER JOIN users AS u ON m.recipient = u.user_id AND u.phone = '");
    strcat_s(command, recipPhone);
    strcat_s(command, "';");
    sqlite3_stmt* stmt;
    if(sqlite3_prepare_v2(db, command, -1, &stmt, NULL) == SQLITE_OK) 
    {
        INT nextRow = 0;
        while((nextRow = sqlite3_step(stmt)) == SQLITE_ROW)
        {
            const char* lstMsg = reinterpret_cast<const char*> (sqlite3_column_text(stmt, 0));
            //const char - неизменяемый текст (char массив), const показывает что строку нельзя поменять 
            //или перезаписать
            WCHAR wcLstMsg[SIZE]{};
            MultiByteToWideChar(codePage, 0, lstMsg, strlen(lstMsg)+1, wcLstMsg, SIZE);
            WCHAR toList[SIZE]{};
            wcscpy_s(toList, wcLstMsg);
            SendMessage(hwList, LB_ADDSTRING, 0, LPARAM(toList));
            //LB_ADDSTRING - добавляет строку в listBox
        }
        sqlite3_finalize(stmt);
    }
    sqlite3_close(db);
    return TRUE;
}

INT recievedData(SOCKET clientSocket)
{
    INT iResuslt = 0;
    CONST INT SIZE = 3000;
    CHAR recvBuf[SIZE]{};
    while (iResuslt <= 0)
    {
        iResuslt = recv(clientSocket, recvBuf, SIZE, 0);
        //recv - recieve;
        if (iResuslt < 0)
        {
            MessageBox(NULL, L"Ошибка получения данных", L"Ошибка", MB_OK | MB_ICONERROR);
        }
        INT res = getUrl(recvBuf);
        switch (res)
        {
        case IDS_REGISTRATION: 
        {
            if (recievedRegData(recvBuf)) 
            {
                return 1;
            }
            return 0;
        }
        break;
        case IDS_AUTHORIZATION: 
        {
            if (!recievedResponse(recvBuf))
            {
                return 0;
            }
            return 1;
        }
        break;
        case IDS_RECV_CONTACT_STATUS: 
        {
            if (recievedResponse(recvBuf)) 
            {
                return 1;
            }
            return 0;
        }
        break;
        case IDS_INSERT_DATA_TO_LOCAL:
        {
            if (!insertDataToLocalDB(recvBuf)) 
            {
                return 0;
            }
        }
        break;
        case IDS_WAS_VERIFICATED:
            return 0;
        case IDS_INSERT_LAST_MESSAGE:
        {
            if (!insertDataToLocalDB(recvBuf)) 
            {
                return 0;
            }
        }
        break;
        case IDS_SHOW_LAST_MESSAGE: 
        {
            INT i = 0;
            INT k = 0;
            CONST INT SIZEID = 512;
            CHAR chSenderPhone[SIZE]{};
            //while (recvBuf[i++] == '*'){};
            //Происходит лишняя итерация, и поэтому теряется первая цифра номера телефона
            while (recvBuf[i] == '*') 
            { 
                i++;
            }
            getStringFromArr(i, k, recvBuf, chSenderPhone);
            sender.setNumberPhone(chSenderPhone);
        }
        break;
        default: 
            return 1;
        }       
    }
    return -1;
}

INT CreatingAuthorWindow(HWND hWnd) 
{
    WNDCLASSEX authorWnd;
    ZeroMemory(&authorWnd, sizeof(authorWnd));
    //WNDCLASSEX - в нем можно задать настройки отдельного окна: размер, высоту, расположение и так далее.
    authorWnd.cbSize = sizeof(WNDCLASSEX);
    authorWnd.style = CS_HREDRAW | CS_VREDRAW;
    authorWnd.lpfnWndProc = AboutProgram;
    authorWnd.cbClsExtra = 0;
    //задаёт количество дополнительных байтов памяти, выделяемых для каждого класса окон после структуры класса 
    authorWnd.cbWndExtra = 0;
    //задаёт количество дополнительных байтов памяти, выделяемых для каждого экземпляра окна 
    authorWnd.hInstance = GetModuleHandle(NULL);
    authorWnd.hIcon = LoadIcon(NULL, MAKEINTRESOURCE(IDC_ICON));
    authorWnd.hCursor = LoadCursor(hInst, MAKEINTRESOURCE(IDC_ARROW));
    //адрес на функцию где будет обрабатываться наше событие. Ссылка на сам userWnd.
    //IDC_ARROW - указатель на курсор мышки.
    authorWnd.hbrBackground = (HBRUSH)COLOR_WINDOW;
    authorWnd.lpszMenuName = NULL;
    authorWnd.lpszClassName = szInfoAboutProgram;
    ATOM reg = RegisterClassEx(&authorWnd);
    HWND userClass = CreateWindow(szInfoAboutProgram, L"О Программе", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, INFO_ABOUT_PROGRAM_WIDTH, INFO_ABOUT_PROGRAM_HEIGHT, NULL, NULL, GetModuleHandle(NULL), NULL);
    //WS_OVERLAPPEDWINDOW - добавляет к окну значки закрыть, расширить, свернуть делая окно самостоятельным.
    CreateWindow(L"STATIC", L"Авторы:", WS_VISIBLE | WS_CHILD, ABOUT_AUTHOR_FIELD_POX_X, AUTHOR_FIELD_POS_Y, ABOUT_AUTHOR_FIELD_WIDTH, ABOUT_AUTHOR_FIELD_HEIGHT, userClass, NULL, GetModuleHandle(NULL), NULL);
    CreateWindow(L"LISTBOX", L"", WS_VISIBLE | WS_CHILD | WS_VSCROLL | ES_AUTOVSCROLL | WS_BORDER, AUTHOR_LIST_POS_X, AUTHOR_FIELD_POS_Y, AUTHOR_LIST_POS_WIDTH, AUTHOR_LIST_POS_HEIGHT, userClass, NULL, GetModuleHandle(NULL), NULL);
    //WS_BORDER - ключ благодаря которму задаются границы окна.
    //ES_AUTOVSCROLL - автоматическое пермещение по списку если какой-то добавлен или удалён.
    //LBS_NOTIFY - нужен для работы флага LB_GETCURSEL
    //LB_CURSEL - нужен чтобы получить id пользователя по которму мы можем выводить сообщение
    CreateWindow(L"STATIC", L"Версия:", WS_VISIBLE | WS_CHILD, ABOUT_AUTHOR_FIELD_POX_X, ABOUT_VERSION_FIELD_POX_Y, ABOUT_AUTHOR_FIELD_WIDTH, ABOUT_AUTHOR_FIELD_HEIGHT, userClass, NULL, GetModuleHandle(NULL), NULL);
    CreateWindow(L"BUTTON", L"Закрыть", WS_VISIBLE | WS_CHILD | WS_BORDER, ABOUT_BUTTON_CLOSE_POS_X, ABOUT_BUTTON_CLOSE_POS_Y, ABOUT_BUTTON_CLOSE_POS_WIDTH, ABOUT_BUTTON_CLOSE_POS_HEIGHT, userClass, (HMENU)IDB_ABOUT_PROG_BUTTON_CANCEL, GetModuleHandle(NULL), NULL);
    ShowWindow(userClass, SW_SHOWDEFAULT);
    MSG msg;
    while (IsWindow(userClass))
    {
        if (GetMessage(&msg, userClass, 0, 0))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return 0;
}
INT createExtraAthorizWnd() 
{
    HWND hMain = CreateWindow(szWndAthorizationClass, szAthorizationTitle, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 410, 270, NULL, NULL, hInst, NULL);
    HFONT hFont = CreateFont(FONT_THE_REGISTRATION_WINDOW, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Times New Roman");
    HWND hPhoneDescript = CreateWindow(L"STATIC", L"Номер телефона:", WS_VISIBLE | WS_CHILD, 10, 20, 140, 30, hMain, NULL, GetModuleHandle(NULL), NULL);
    HWND hPhoneInputField = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER, 10, 60, 360, 35, hMain, (HMENU)IDR_EXTRA_REG_INPUT_PHONE_FIELD, GetModuleHandle(NULL), NULL);
    HWND hMailDescript = CreateWindow(L"STATIC", L"Почта:", WS_VISIBLE | WS_CHILD, 10, 100, 70, 30, hMain, NULL, GetModuleHandle(NULL), NULL);
    HWND hMailInputField = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER, 10, 140, 360, 35, hMain, (HMENU)IDR_EXTRA_REG_INPUT_EMAIL_FIELD, GetModuleHandle(NULL), NULL);
    HWND hAccept = CreateWindow(L"Button", L"Войти", WS_VISIBLE | WS_CHILD | WS_BORDER, 280, 190, 80, 35, hMain, (HMENU)IDB_EXTRA_REG_ACCEPT, GetModuleHandle(NULL), NULL);
    SendMessage(hPhoneDescript, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hPhoneInputField, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hMailDescript, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hMailInputField, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hAccept, WM_SETFONT, (WPARAM)hFont, TRUE);
    ShowWindow(hMain, SW_SHOWDEFAULT);
    MSG msg;
    while (IsWindow(hMain)) 
    {
        if (GetMessage(&msg, hMain, 0, 0))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return 0;
}

INT createUserWndProc()
{
   HWND hMain = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, MAIN_WINDOW_POSITION_WIDTH, MAIN_WINDOW_POSITION_HEIGHT, NULL, NULL, hInst, NULL);
   CreateWindow(L"LISTBOX", L"", WS_VISIBLE| WS_CHILD| WS_VSCROLL | ES_AUTOVSCROLL | WS_BORDER | ES_READONLY, DESCRIPT_LIST_FIELD_POS_X, DESCRIPT_LIST_FIELD_POS_Y, DESCRIPT_LIST_FIELD_WIDTH, DESCRIPT_LIST_FIELD_HEIGT, hMain, (HMENU)IDM_MAIN_LIST_OF_MESSAGES, hInst, NULL);
   CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER, MES_FIELD_X, MES_FIELD_Y, MES_FIELD_WIDTH, MES_FIELD_HEIGHT, hMain, (HMENU)IDR_SEDNDING_MES_FIELD, hInst, NULL);
   CreateWindow(L"LISTBOX", L"", WS_VISIBLE | WS_CHILD | WS_VSCROLL | ES_AUTOVSCROLL | WS_BORDER | LBS_NOTIFY, MAIN_LIST_USERS_POS_X, MAIN_LIST_USERS_POS_Y, MAIN_LIST_USERS_WIDTH, MAIN_LIST_USERS_HEIGHT, hMain, (HMENU)IDM_MAIN_USER_LIST, hInst, NULL);
   if (updateList(GetDlgItem(hMain, IDM_MAIN_USER_LIST)) == 1)
   {
       return 1;
   }
   CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER, 10, 450, 240, 20, hMain, (HMENU)IDR_SEARCH_FIELD, hInst, NULL);
   CreateWindow(L"BUTTON", L"Поиск", WS_VISIBLE | WS_CHILD | LBS_NOTIFY | WS_BORDER, SEARCH_BUTTON_POS_X, SEARCH_BUTTON_POS_Y, SEARCH_BUTTON_WIDTH, SEARCH_BUTTON_HEIGHT, hMain, (HMENU)IDB_SEARCH, hInst, NULL);
   CreateWindow(L"BUTTON", L"Добавить", WS_VISIBLE | WS_CHILD | LBS_NOTIFY | WS_BORDER, BUTTON_ADDING_AN_ENTRY_POS_X, BUTTON_ADDING_AN_ENTRY_POS_Y, BUTTON_ADDING_AN_ENTRY_WIDTH, BUTTON_ADDING_AN_ENTRY_HEIGHT, hMain, (HMENU)IDB_ADD_USER, hInst, NULL);
   CreateWindow(L"BUTTON", L"Отправить", WS_VISIBLE | WS_CHILD | LBS_NOTIFY | WS_BORDER, SEND_MES_WINDOW_X, SEND_MES_WINDOW_Y, SEND_MES_WINDOW_WIDTH, SEND_MES_WINDOW_HEIGHT, hMain, (HMENU)IDB_SEND_MES, hInst, NULL);
   //WS-CHILD - не родительское окно
   ShowWindow(hMain, SW_SHOWDEFAULT);
   UpdateWindow(hMain);
   MSG msg;
   while (IsWindow(hMain)) 
   {
       if (GetMessage(&msg, hMain, 0, 0)) 
       {
           TranslateMessage(&msg);
           DispatchMessage(&msg);
       }
   }
   return 0;
}

INT nicknameWindow()
{
    HWND mainWin = CreateWindow(szNicknameClass, L"My Chat", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, NICK_REGISTRATION_WINDOW_WIDTH, NICK_REGISTRATION_WINDOW_HEIGHT, NULL, NULL, GetModuleHandle(NULL), NULL);
    HFONT hFont = CreateFont(FONT_THE_REGISTRATION_WINDOW, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEVICE_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Times New Roman");
    HWND editFirst = CreateWindow(L"STATIC", L"Введите ваше имя: ", WS_VISIBLE | WS_CHILD, NICK_FIELD_POS_X, NICK_FIELD_POS_Y(-10), NICK_FIELD_POS_WIDTH(220), NICK_FIELD_POS_HEIGHT, mainWin, NULL, GetModuleHandle(NULL), NULL);
    HWND inputFirst = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER, NICK_FIELD_POS_X, NICK_FIELD_POS_Y(30), NICK_FIELD_POS_WIDTH(230), NICK_FIELD_POS_HEIGHT, mainWin, (HMENU)IDR_REGSITRATION_FIRSTNAME, GetModuleHandle(NULL), NULL);
    HWND editLast = CreateWindow(L"STATIC", L"Введите вашу фамилию", WS_VISIBLE | WS_CHILD, NICK_FIELD_POS_X, NICK_FIELD_POS_Y(80), NICK_FIELD_POS_WIDTH(220), NICK_FIELD_POS_HEIGHT, mainWin, NULL, GetModuleHandle(NULL), NULL);
    HWND inputLast = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER, NICK_FIELD_POS_X, NICK_FIELD_POS_Y(120), NICK_FIELD_POS_WIDTH(230), NICK_FIELD_POS_HEIGHT, mainWin, (HMENU)IDR_REGSITRATION_LASTNAME, GetModuleHandle(NULL), NULL);
    HWND contunieBut = CreateWindow(L"Button", L"Продолжить", WS_VISIBLE | WS_CHILD, NICK_BUTTON_CONTINUE_POS_X, NICK_BUTTON_CONTINUE_POS_Y, NICK_BUTTON_CONTINUE_POS_WIDTH, NICK_BUTTON_CONTINUE_POS_HEIGHT, mainWin, (HMENU)IDB_REGISTRAT_USERNAME_CONTINUE, GetModuleHandle(NULL), NULL);
    SendMessage(editFirst, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(inputFirst, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(editLast, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(inputLast, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(contunieBut, WM_SETFONT, (WPARAM)hFont, TRUE);
    ShowWindow(mainWin, SW_SHOWDEFAULT);
    MSG msg;
    while (IsWindow(mainWin)) 
    {
        if (GetMessage(&msg, mainWin, 0, 0)) 
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return 0;
}

LRESULT CALLBACK WndNickName(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) 
{
    switch (message) 
    {
        case WM_COMMAND:
        {
            switch (LOWORD(wParam)) 
            {
            case IDB_REGISTRAT_USERNAME_CONTINUE: 
            {
                CONST INT SIZE = 2000;
                WCHAR wcFirstStr[SIZE]{};
                WCHAR wcLastStr[SIZE]{};
                CHAR chFirstStr[SIZE]{};
                CHAR chLastName[SIZE]{};
                GetWindowText(GetDlgItem(hWnd, IDR_REGSITRATION_FIRSTNAME), wcFirstStr, SIZE);
                GetWindowText(GetDlgItem(hWnd, IDR_REGSITRATION_LASTNAME), wcLastStr, SIZE);
                WideCharToMultiByte(codePage, 0, wcFirstStr, wcslen(wcFirstStr)+1, chFirstStr, SIZE, 0, 0);
                WideCharToMultiByte(codePage, 0, wcLastStr, wcslen(wcLastStr)+1, chLastName, SIZE, 0, 0);
                userInfo.setFirstName(chFirstStr);
                userInfo.setLastName(chLastName);
                SendMessage(hWnd, WM_CLOSE, NULL, 0);
                registrationInfo(listenSock);
                if (!recievedData(listenSock)) 
                {
                    if (!insertMainUser())
                    {
                        return FALSE;
                    }
                    MessageBox(NULL, L"Аккаунт успешно создан!\nВойдите в него.", L"Ифно", MB_OK | MB_ICONINFORMATION);
                    createExtraAthorizWnd();
                    
                }

            }
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}
ATOM NicknameClass(HINSTANCE hInstance)
{
    WNDCLASSEX wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndNickName;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MYCHAT));
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = szNicknameClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&wcex);
}

INT registrationInfo(SOCKET lSocket) 
{
    CONST INT SIZE = 1024;
    CHAR numberPhone[SIZE];
    CHAR email[SIZE];
    CHAR firstName[SIZE];
    CHAR lastName[SIZE];
    CHAR day[SIZE];
    CHAR month[SIZE];
    CHAR year[SIZE];
    CHAR regist[SIZE]{};
    strcpy_s(numberPhone, SIZE, userInfo.numberPhone());
    strcpy_s(email, SIZE, userInfo.email());
    strcpy_s(firstName, SIZE, userInfo.firstName());
    strcpy_s(lastName, SIZE, userInfo.lastName());
    strcpy_s(day, SIZE, userInfo.birthdayDay());
    strcpy_s(month, SIZE, userInfo.birthdayMonth());
    strcpy_s(year, SIZE, userInfo.birthdayYear());
    strcpy_s(regist, numberPhone);
    strcat_s(regist, ",");
    if (strcmp(email, "")) 
    {
        strcat_s(regist, email);
        strcat_s(regist, ",");
    }
    strcat_s(regist, firstName);
    strcat_s(regist, ",");
    strcat_s(regist, lastName);
    strcat_s(regist, ",");
    strcat_s(regist, day);
    strcat_s(regist, ",");
    strcat_s(regist, month);
    strcat_s(regist, ",");
    strcat_s(regist, year);
    strcat_s(regist, "/");
    strcat_s(regist,"REGISTRATION");
    INT iResult = send(lSocket, regist, strlen(regist)+1, 0);
    if (iResult == INVALID_SOCKET) 
    {
        MessageBox(NULL, L"Ошибка отправки данных", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    return 0;
}

INT dataLogin(SOCKET lSocket) 
{
    CONST INT SIZE = 1024;
    CHAR numberPhone[SIZE];
    CHAR email[SIZE];
    strcpy_s(numberPhone, SIZE, userInfo.numberPhone());
    //strcpy_s - безопасная функция, мы ставим размер буффера, чтобы корректно 
    //произошло копирования данных при получении зи второго массива в первый
    strcpy_s(email, SIZE, userInfo.email());
    CHAR authoriz[SIZE];
    strcpy_s(authoriz, numberPhone);
    if (!strcmp(email, "")) 
    {
        strcat_s(authoriz, "/");
    }
    else 
    {
        strcat_s(authoriz, ",");
        strcat_s(authoriz, email);
        strcat_s(authoriz, "/");
    }
    strcat_s(authoriz, "LOGIN");
    INT iResult = send(lSocket, authoriz, strlen(authoriz), 0);
    if (iResult == INVALID_SOCKET) 
    //Значение INVALID_SOCKET не является допустимым сокетом. 
    {
        MessageBox(NULL, L"Ошибка отправки даных", L"Ошибка", MB_OK |MB_ICONERROR);
        return 1;
    }
    return 0;
}
BOOL checkingData(CHAR* chDay, CHAR* chMonth) 
{
    INT i = 0;
    while (chDay[i] != '\0') 
    {
        if (isalpha(chDay[i]))
        {
            MessageBox(NULL, L"Был символ вместо числа в поле день!", L"Ошибка", MB_OK | MB_ICONERROR);
            return FALSE;
        }
        i++;
    }
    i = 0;
    while (chMonth[i] != '\0')
    {
        if (isalpha(chMonth[i]))
        {
            MessageBox(NULL, L"Был символ вместо числа в поле месяц!", L"Ошибка", MB_OK | MB_ICONERROR);
            return FALSE;
        }
        i++;
    }
    try 
    {
        INT day = atoi(chDay);
        INT month = atoi(chMonth);
        switch (month)
        {
        case JANUARY:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            case 31: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Январе 31 день!", NULL, MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case FEBRUARY:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Феврале 28 дней!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case MARCH:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            case 31: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Марте 31 день!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case APRIL:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Апреле 30 дней!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case MAY:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            case 31: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Мае 31 день!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case JUNE:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Июне 30 июнь!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case JULY:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            case 31: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Июль 31 день!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case AUGUST:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            case 31: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Августе 31 день!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case SEPTEMBER:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Сентябре 30 дней!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case OCTOBER:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            case 31: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Октябре 31 день!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case NOVEMBER:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Ноябре 30 дней!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        case DECEMBER:
        {
            switch (day) 
            {
            case 1: break;
            case 2: break;
            case 3: break;
            case 4: break;
            case 5: break;
            case 6: break;
            case 7: break;
            case 8: break;
            case 9: break;
            case 10: break;
            case 11: break;
            case 12: break;
            case 13: break;
            case 14: break;
            case 15: break;
            case 16: break;
            case 17: break;
            case 18: break;
            case 19: break;
            case 20: break;
            case 21: break;
            case 22: break;
            case 23: break;
            case 24: break;
            case 25: break;
            case 26: break;
            case 27: break;
            case 28: break;
            case 29: break;
            case 30: break;
            case 31: break;
            default:
                MessageBox(NULL, L"Введён некоректный день,\nв Декабре 31 день!", L"Ошибка", MB_OK | MB_ICONERROR);
                return FALSE;
            }
        }
        break;
        default:
            MessageBox(NULL, L"Введено некоректное число месяцев!", L"Ошибка", MB_OK | MB_ICONERROR);
            return FALSE;
        }
    }
    catch (...) 
    {
        MessageBox(NULL, L"Произошла ошибка при приобразовании даты юзера", L"Ошибка", MB_OK | MB_ICONERROR);
        return FALSE;
    }
}

BOOL accountConfirmation(SOCKET& lSocket) 
{
    CONST INT SIZE = 1024;
    CHAR chPhone[SIZE]{};
    CHAR chEmail[SIZE]{};
    CHAR request[SIZE]{};
    strcpy_s(chPhone, userInfo.numberPhone());
    strcpy_s(chEmail, userInfo.email());
    strcpy_s(request, chPhone);
    strcat_s(request, ";");
    strcat_s(request, chEmail);
    strcat_s(request, "/VERIFICATION_DATA");
    INT iResult = send(lSocket, request, strlen(request) + 1, 0);
    if (iResult == INVALID_SOCKET) 
    {
        MessageBox(NULL, L"Ошибка отправки данных!", L"Ошибка", MB_OK | MB_ICONERROR);
        return FALSE;
    }
    return TRUE;
}

LRESULT CALLBACK WndExtraInfo(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) 
{
    switch (message) 
    {
    case WM_COMMAND: 
    {
        switch (LOWORD(wParam))
        {
        case IDB_ENTERING_EMAIL_SKIP:
        {
            SendMessage(hWnd, WM_CLOSE, NULL, 0);
            nicknameWindow();
        }
        break;
        case IDB_ENTERING_EMAIL_ACCEPT:
        {
            CONST INT SIZE = 1024;
            CHAR chEmail[SIZE];
            CHAR chDays[SIZE];
            CHAR chMonths[SIZE];
            CHAR chYears[SIZE];
            WCHAR wcEmail[SIZE];
            WCHAR wcDays[SIZE];
            WCHAR wcMonths[SIZE];
            WCHAR wcYears[SIZE];
            GetWindowText(GetDlgItem(hWnd, IDR_REGISTRATION_EMAIL), wcEmail, SIZE);
            GetWindowText(GetDlgItem(hWnd, IDC_EXTRA_WIN_COMB_DAYS), wcDays, SIZE);
            GetWindowText(GetDlgItem(hWnd, IDC_EXTRA_WIN_COMB_MONTHS), wcMonths, SIZE);
            WideCharToMultiByte(codePage, 0, wcDays, wcslen(wcDays) + 1, chDays, SIZE, NULL, NULL);
            WideCharToMultiByte(codePage, 0, wcMonths, wcslen(wcMonths) + 1, chMonths, SIZE, NULL, NULL);
            if (!checkingData(chDays, chMonths)) 
            {
                return FALSE;
            }
            GetWindowText(GetDlgItem(hWnd, IDC_EXTRA_WIN_COMB_YEARS), wcYears, SIZE);
            WideCharToMultiByte(codePage, 0, wcEmail, wcslen(wcEmail) + 1, chEmail, SIZE, NULL, NULL);
            if (checkingEMail(chEmail) == 1)
            {
                //MessageBox(NULL, L"Неправильно введена почта!", L"Ошибка", MB_OK | MB_ICONERROR);
                SetWindowText(GetDlgItem(hWnd, IDR_REGISTRATION_EMAIL), L"");
                return FALSE;
            }
            userInfo.setEmail(chEmail);
            if (!accountConfirmation(listenSock)) 
            {
                return FALSE;
            }
            if (recievedData(listenSock)) 
            {
                SendMessage(hWnd, WM_CLOSE, NULL, 0);
                MessageBox(NULL, L"Учетная запись существует!", L"Инфо!", MB_OK | MB_ICONINFORMATION);
                authorizationForm();
            }
            WideCharToMultiByte(codePage, 0, wcYears, wcslen(wcYears) + 1, chYears, SIZE, NULL, NULL);
            userInfo.setBirthdayDay(chDays);
            userInfo.setBirthdayMonth(chMonths);
            userInfo.setBirthdayYear(chYears);
            SendMessage(hWnd, WM_CLOSE, NULL, 0);
            nicknameWindow();
        }
        break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}
CHAR* checkNumber(CHAR* number) 
{
    if(!strcmp(number, "0")) 
    {
        MessageBox(NULL, L"В дате рождения пользователя обнаружен\nбыл ноль день/месяц!", L"Ошибка", MB_OK | MB_ICONERROR);
        return NULL;
    }
    CHAR str[10] = "0";
    INT len = strlen(number);
    if (len < 2) 
    {
        strcat_s(str, number);
        len = strlen(str);
        str[len] = '\0';
        return str;
    }
    return number;
}
BOOL insertMainUser() 
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res) 
    {
        MessageBox(NULL, L"Ошибка подключения к базе данных", L"Ошибка", MB_OK | MB_ICONERROR);
        return FALSE;
    }
    CONST INT SIZE = 1500;
    CONST INT SIZEID = 512;
    INT userID = 0;
    WCHAR wcID[SIZEID]{};
    CHAR chID[SIZEID]{};
    CHAR chLstNm[SIZE]{};
    CHAR chFrstNm[SIZE]{};
    CHAR chPhone[SIZE]{};
    CHAR chEmail[SIZE]{};
    CHAR chDateDay[SIZE]{};
    CHAR chDateMonth[SIZE]{};
    CHAR chDateYear[SIZE]{};
    CHAR buffer[SIZE]{};
    WCHAR wcFrstNm[SIZE]{};
    WCHAR wcLstNm[SIZE]{};
    CHAR command[SIZE] = "SELECT COUNT(*) FROM users;";
    sqlite3_stmt* stmt;
    if(sqlite3_prepare_v2(db, command, -1, &stmt, NULL) == SQLITE_OK)
    {
        INT nextRow = sqlite3_step(stmt);
        if (nextRow == SQLITE_ROW) 
        {
            userID = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);
    strcpy_s(command, "INSERT INTO users(user_id,nickname,phone,email,birthday)VALUES(");
    wsprintf(wcID, L"%d", userID);
    WideCharToMultiByte(codePage, 0, wcID, wcslen(wcID)+1, chID, SIZEID, NULL, NULL);
    size_t n_size;
    //strcpy_s(buffer, userInfo.lastName());
    //mbstowcs_s(&n_size, wcLstNm, buffer, SIZE);
    /*mbstowcs_s(&n_size, wcLstNm, userInfo.lastName(), strlen(userInfo.lastName()));*/
    MultiByteToWideChar(codePage, 0, userInfo.lastName(), strlen(userInfo.lastName()) + 1, wcLstNm, SIZE);
    WideCharToMultiByte(codePage, 0, wcLstNm, wcslen(wcLstNm), chLstNm, SIZE, NULL, NULL);
    MultiByteToWideChar(codePage, 0, userInfo.firstName(), strlen(userInfo.firstName()) + 1, wcFrstNm, SIZE);
    WideCharToMultiByte(codePage, 0, wcFrstNm, wcslen(wcFrstNm) + 1, chFrstNm, SIZE, NULL, NULL);
    strcpy_s(chFrstNm, userInfo.firstName());
    strcpy_s(chPhone, userInfo.numberPhone());
    strcpy_s(chEmail, userInfo.email());
    strcpy_s(chDateYear,userInfo.birthdayYear());
    strcpy_s(chDateMonth, userInfo.birthdayMonth());
    strcpy_s(chDateMonth, checkNumber(chDateMonth));
    strcpy_s(chDateDay, userInfo.birthdayDay());
    strcpy_s(chDateDay, checkNumber(chDateDay));
    strcat_s(command, chID);
    strcat_s(command, ",'");
    strcat_s(command, chFrstNm);
    strcat_s(command, " ");
    strcat_s(command, chLstNm);
    strcat_s(command, "',");
    strcat_s(command, chPhone);
    strcat_s(command, ",'");
    strcat_s(command, chEmail);
    strcat_s(command, "','");
    strcat_s(command, chDateYear);
    strcat_s(command, "-");
    strcat_s(command, chDateMonth);
    strcat_s(command, "-");
    //Дата год, месяц и день разделяется тире (-). Также для коректной вставки, 
    //дату рождения нужно обернуть в одинарные кавычки ('')
    strcat_s(command, chDateDay);
    strcat_s(command, "');");
    //Программа в sqlite3 отображает инфомрацию в окне browse при исполнении sql
    //команд в формате UTF 8, в результате строки в формате кирилицы, может 
    //отображать как BLOB, но берёт из таблицы также в формате строки без ошибок.
    //В результате отображение имени в формате кирилицы в sqlite browse графический 
    //баг, строки в формате латиницы (англиские имена) отображает без ошибок.
    char* msg = NULL;
    try 
    {
        sqlite3_exec(db, command, NULL, NULL, &msg);
        sqlite3_close(db);
        return TRUE;
    }
    catch (...) 
    {
        WCHAR errors[SIZE]{};
        size_t n_size;
        mbstowcs_s(&n_size, errors, msg, SIZE);
        msg = cleaningMemory(msg);
        writtingDownLog(errors);
        sqlite3_close(db);
        return FALSE;
    }
}
LRESULT CALLBACK WndAuthorizationForm(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) 
{
    switch (message) 
    {
    case WM_COMMAND: 
    {
        switch (LOWORD(wParam)) 
        {
        case IDB_EXTRA_REG_ACCEPT:
        {
            CONST INT SIZE = 1024;
            WCHAR wcNumPhone[SIZE]{};
            WCHAR wcEmail[SIZE]{};
            CHAR chNumPhone[SIZE]{};
            CHAR chEmail[SIZE]{};
            GetWindowText(GetDlgItem(hWnd, IDR_EXTRA_REG_INPUT_PHONE_FIELD), wcNumPhone, SIZE);
            GetWindowText(GetDlgItem(hWnd, IDR_EXTRA_REG_INPUT_EMAIL_FIELD), wcEmail, SIZE);
            WideCharToMultiByte(codePage, 0, wcNumPhone, wcslen(wcNumPhone)+1, chNumPhone, SIZE, NULL, NULL);
            WideCharToMultiByte(codePage, 0, wcEmail, wcslen(wcEmail)+1, chEmail, SIZE, NULL, NULL);
            if (!checkingNumberPhone(chNumPhone) || !checkingEMail(chEmail))
            {
                userInfo.setNumberPhone(chNumPhone);
                userInfo.setEmail(chEmail);
                dataLogin(listenSock);
                if (!recievedData(listenSock)) 
                {
                    MessageBox(NULL, L"Такого аккаунта не существует!", L"Ошибка", MB_OK | MB_ICONERROR);
                }
                else 
                {
                    SendMessage(hWnd, WM_CLOSE, 0, NULL);
                    createUserWndProc();
                }
            }

        }
        break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}
INT getIDByPhone(CHAR* numberPhone) 
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res) 
    {
        MessageBox(NULL, L"Ошибка подключения к базе данных", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    CONST INT SIZE = 2000;
    CHAR command[SIZE] = "SELECT user_id FROM users WHERE phone = ";
    strcat_s(command, numberPhone);
    strcat_s(command, ";");
    INT userID = 0;
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, command, -1, &stmt, NULL) == SQLITE_OK) 
    {
        INT nextRow = sqlite3_step(stmt);
        if (nextRow == SQLITE_ROW) 
        {
            userID = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return userID;
}

CHAR* getNumPhoneByID(INT ID) 
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    //sqlite3_open возвращает 0 если открытие базы данных произошло успешно
    if (res)
    {
        MessageBox(NULL, L"База данных не подключена", L"Ошибка", MB_OK | MB_ICONERROR);
        return NULL;
    }
    CONST INT SIZE = 2000;
    CONST INT SIZEID = 512;
    WCHAR wcID[SIZEID]{};
    CHAR chID[SIZEID]{};
    CHAR str[SIZE]{};
    CHAR command[SIZE] = "SELECT phone FROM contacts LIMIT 1 OFFSET ";
    //OFFSET - сдвиг по таблицам
    //LIMIT - выбирает количетсво записей, (в данном случае одну запись).
    wsprintf(wcID, L"%d", ID);
    WideCharToMultiByte(codePage, 0, wcID, wcslen(wcID) + 1, chID, SIZEID, NULL, NULL);
    strcat_s(command, chID);
    strcat_s(command, ";");
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, command, -1, &stmt, NULL) == SQLITE_OK)
    {
        INT nextRow;
        nextRow = sqlite3_step(stmt);
        if (nextRow == SQLITE_ROW)
            //Код результата SQLITE_ROW, возвращаемый функцией sqlite3_step(), 
            //указывает на то, что доступна следующая строка вывода.
        {
            INT64 numPhone = sqlite3_column_int64(stmt, 0);
            //int занимает 4 байта,
            //int64 занимает 8 байт.
            std::string temp = std::to_string(numPhone);
            strcpy_s(str, temp.c_str());
        }
    }
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return str;
}

INT sendMesToServ(HWND hWnd, INT id) 
{
    CONST INT SIZE = 2000;
    CONST INT SIZEID = 512;
    WCHAR wcMesAsStr[SIZE]{};
    WCHAR wcId[SIZEID]{};
    WCHAR wcSenderPhone[SIZE]{};
    CHAR chMesAsStr[SIZE]{};
    CHAR chId[SIZEID]{};
    CHAR chRecipientPhone[SIZE]{};
    CHAR chSenderPhone[SIZE]{};
    WCHAR wcSeconds[SIZE];
    WCHAR wcMinutes[SIZE]{};
    WCHAR wcHours[SIZE]{};
    WCHAR wcDayOfTheMonths[SIZE]{};
    WCHAR wcMonths[SIZE]{};
    WCHAR wcYears[SIZE]{};
    CHAR chSeconds[SIZE]{};
    CHAR chMinutes[SIZE]{};
    CHAR chHours[SIZE]{};
    CHAR chDayOfTheMonths[SIZE]{};
    CHAR chMonths[SIZE]{};
    CHAR chYears[SIZE]{};
    CHAR mes[SIZE]{};
    time_t pTime;
    //time_t - это INT64
    time(&pTime);
    struct tm* mesTime = new struct tm;
    localtime_s(mesTime, &pTime);
    //Функция localtime() возвращает указатель на структуру типа tm, содержащую время в разделенной 
    //на компоненты форме. Время представлено как местное.
    //Функция localtime_s преобразует значение времени, хранящееся в time_t и сохраняет его в структуре tm.
    INT seconds = mesTime->tm_sec;
    INT minutes = mesTime->tm_min;
    INT hours = mesTime->tm_hour;
    INT dayOfTheMonth = mesTime->tm_mday;
    INT months = mesTime->tm_mon;
    INT years = mesTime->tm_year + 1900;
    //Метод tm_year отсчитывает время от 1900 года.
    wsprintf(wcSeconds, L"%d\0", seconds);
    wsprintf(wcMinutes, L"%d\0", minutes);
    wsprintf(wcHours, L"%d\0", hours);
    wsprintf(wcDayOfTheMonths, L"%d\0", dayOfTheMonth);
    wsprintf(wcMonths, L"%d\0", months);
    wsprintf(wcYears, L"%d\0", years);
    WideCharToMultiByte(codePage, 0, wcSeconds, wcslen(wcSeconds) + 1, chSeconds, SIZE, NULL, NULL);
    WideCharToMultiByte(codePage, 0, wcMinutes, wcslen(wcMinutes) + 1, chMinutes, SIZE, NULL, NULL);
    WideCharToMultiByte(codePage, 0, wcHours, wcslen(wcHours) + 1, chHours, SIZE, NULL, NULL);
    WideCharToMultiByte(codePage, 0, wcDayOfTheMonths, wcslen(wcDayOfTheMonths) + 1, chDayOfTheMonths, SIZE, NULL, NULL);
    WideCharToMultiByte(codePage, 0, wcMonths, wcslen(wcMonths) + 1, chMonths, SIZE, NULL, NULL);
    WideCharToMultiByte(codePage, 0, wcYears, wcslen(wcYears) + 1, chYears, SIZE, NULL, NULL);
    GetWindowText(GetDlgItem(hWnd, IDR_SEDNDING_MES_FIELD), wcMesAsStr, SIZE);
    WideCharToMultiByte(codePage, 0, wcMesAsStr, wcslen(wcMesAsStr) + 1, chMesAsStr, SIZE, NULL, NULL);
    strcat_s(mes, chYears);
    strcat_s(mes, "-");
    strcat_s(mes, chMonths);
    strcat_s(mes, "-");
    strcat_s(mes, chDayOfTheMonths);
    strcat_s(mes, "|");
    strcat_s(mes, chHours);
    strcat_s(mes, ":");
    strcat_s(mes, chMinutes);
    strcat_s(mes, ":");
    strcat_s(mes, chSeconds);
    strcat_s(mes, ";");
    strcat_s(mes, chMesAsStr);
    strcat_s(mes, ";");
    strcpy_s(chRecipientPhone, getNumPhoneByID(id));
    strcpy_s(chSenderPhone, userInfo.numberPhone());
    strcat_s(mes, chSenderPhone);
    strcat_s(mes, ";");
    strcat_s(mes, chRecipientPhone);
    strcat_s(mes, "/SEND_MESSAGE");
    INT iResult = send(listenSock, mes, strlen(mes) + 1, 0);
    delete mesTime;
    if (iResult == INVALID_SOCKET)
    {
        MessageBox(NULL, L"Ошибка отправки сообщения от\nпользователя на сервер", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }
    return 0;
}

BOOL getLastMsgFromServ(SOCKET lSocket, INT lstMsgID, INT senderID)
{
    CONST INT SIZE = 1024;
    CONST INT SIZEID = 512;
    WCHAR wcMsgID[SIZEID]{};
    WCHAR wcSender[SIZEID]{};
    CHAR chMsgID[SIZEID]{};
    CHAR chRecipPhone[SIZEID]{};
    CHAR chSenderPhone[SIZEID]{};
    wsprintf(wcMsgID, L"%d", lstMsgID);
    strcpy_s(chSenderPhone, getNumPhoneByID(senderID));
    strcpy_s(chRecipPhone, userInfo.numberPhone());
    WideCharToMultiByte(codePage, 0, wcMsgID, wcslen(wcMsgID), chMsgID, SIZEID, NULL, NULL);
    CHAR request[SIZE]{};
    strcat_s(request, chMsgID);
    strcat_s(request, ";");
    strcat_s(request, chRecipPhone);
    strcat_s(request, ";");
    strcat_s(request, chSenderPhone);
    strcat_s(request, "/GET_LAST_MESSAGE");
    INT iResult = send(lSocket, request, strlen(request) + 1, 0);
    if (iResult == INVALID_SOCKET) 
    {
        MessageBox(NULL, L"Ошибка отправки запроса сообщения на сервер!", L"Ошибка", MB_OK | MB_ICONERROR);
        return FALSE;
    }
    return TRUE;
}

BOOL getMsgFromServ(SOCKET lSocket, INT msgID, INT userID) 
{
    CONST INT SIZE = 1024;
    CONST INT SIZEID = 512;
    WCHAR wcMsgID[SIZEID]{};
    CHAR chMsgID[SIZEID]{};
    CHAR chRecipientPhone[SIZE]{};
    wsprintf(wcMsgID, L"%d", msgID);
    WideCharToMultiByte(codePage, 0, wcMsgID, wcslen(wcMsgID)+1, chMsgID, SIZEID, NULL, NULL);
    CHAR request[SIZE]{};
    strcpy_s(chRecipientPhone, getNumPhoneByID(userID));
    strcpy_s(request, chMsgID);
    strcat_s(request, ";");
    strcat_s(request, chRecipientPhone);
    strcat_s(request, "/GET_MESSAGES");
    INT iResult = send(lSocket, request, strlen(request)+1, 0);
    if (iResult == INVALID_SOCKET)
    //INVALID SOKCET - содержит тип (SOCKET)(~0)
    {
        MessageBox(NULL, L"Ошибка отправки запроса сообщения на сервер!", L"Ошибка", MB_OK | MB_ICONERROR);
        return FALSE;
    }
    return TRUE;
}
//hashFuntcion for creation a password
//INT hashFunc(const char* str, INT length) 
//{
//    INT hash = 5381;
//    for (INT i = 0; str[i] != '\0'; i++) 
//    {
//        hash = hash + (hash << 4) + (int)str[i];
//    }
//
//    return hash;
//}

BOOL removingMsg(SOCKET lSocket, INT idxM, INT idxUC) 
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res) 
    {
        MessageBox(NULL, L"Ошибка подключения к базе данных", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return FALSE;
    }
    CONST INT SIZE = 1500;
    CONST INT SIZEID = 512;
    sqlite3_stmt* stmt;
    WCHAR wcMsgID[SIZEID]{};
    CHAR chSenderPhone[SIZEID]{};
    CHAR chMsgID[SIZEID]{};
    CHAR arrStr[SIZE]{};
    CHAR command[SIZE] = "SELECT message_id FROM messages LIMIT 1 OFFSET ";
    wsprintf(wcMsgID, L"%d\0", idxM);
    WideCharToMultiByte(codePage, 0, wcMsgID, wcslen(wcMsgID) + 1, chMsgID, SIZEID, NULL, NULL);
    strcat_s(command, chMsgID);
    if (sqlite3_prepare_v2(db, command, -1, &stmt, NULL) == SQLITE_OK) 
    {
        INT nextRow = sqlite3_step(stmt);
        if (nextRow == SQLITE_ROW)
        {
            INT msgID = sqlite3_column_int(stmt, 0);
            wsprintf(wcMsgID, L"%d\0", msgID);
            //wprinft - просто выводит сообщение в косноль, как cout\wcout
            //wsprintf - преобразует число страку и пермещает в wide char массив, работая слева на право
            //wsprintf - Записывает форматированные данные в указанный буфер. Все аргументы преобразуются и 
            //копируются в выходной буфер в соответствии с соответствующей спецификацией формата в строке 
            //формата.
            WideCharToMultiByte(codePage, 0, wcMsgID, wcslen(wcMsgID) + 1, chMsgID, SIZEID, NULL, NULL);
            strcpy_s(chSenderPhone, getNumPhoneByID(idxUC));
            strcpy_s(command, "SELECT text_field FROM messages AS m INNER JOIN users AS u ON m.sender = u.user_id WHERE u.phone = ");
            strcat_s(command, chSenderPhone);
            if (sqlite3_prepare_v2(db, command, -1, &stmt, NULL) == SQLITE_OK)
            {
                nextRow = sqlite3_step(stmt);
                if (nextRow == SQLITE_ROW)
                {
                    while (nextRow = (sqlite3_step(stmt)) == SQLITE_ROW)
                    {
                        const char* mes = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
                        //sqlite3_column_text: возвращает строку TEXT в кодировке UTF-8
                        //UTF8 - char строка
                        strcat_s(arrStr, mes);
                        INT len = strlen(arrStr);
                        if (arrStr[len - 1] != ';')
                        {
                            strcat_s(arrStr, ";");
                        }
                        
                    }
                    CHAR request[SIZE]{};
                    strcpy_s(request, chSenderPhone);
                    strcat_s(request, ";");
                    strcat_s(request, chMsgID);
                    strcat_s(request, ";");
                    strcat_s(request, "/REMOVE_MESSAGE");
                    INT iResult = send(lSocket, request, strlen(request) + 1, NULL);
                    if (iResult == INVALID_SOCKET)
                    {
                        MessageBox(NULL, L"Ошибка отправки запроса на\nудаление сообщения!", L"Ошибка", MB_OK | MB_ICONERROR);
                        sqlite3_finalize(stmt);
                        sqlite3_close(db);
                        return FALSE;
                    }
                    //recievedData(lSocket);
                }
            }
        }
    }
    sqlite3_close(db);
    return FALSE;
}

BOOL getLocalMSG(SOCKET lSocket, INT idxM, HWND hWnd) 
{
    sqlite3* db;
    INT res = sqlite3_open("DatabaseMessanger.db", &db);
    if (res) 
    {
        MessageBox(NULL, L"Ошибка подключения к базе данных!", L"Ошибка", MB_OK | MB_ICONERROR);
        sqlite3_close(db);
        return FALSE;
    }
    if (idxM == -1)
    {
        //MessageBox(NULL, L"Пользователь не найден", L"Ошибка",  MB_OK | MB_ICONERROR);
        return FALSE;
    }
    CONST INT SIZE = 2000;
    sqlite3_stmt* stmt;
    WCHAR str[SIZE]{};
    CHAR command[SIZE] = "SELECT COUNT(*) FROM messages;";
    if (sqlite3_prepare_v2(db, command, -1, &stmt, NULL) == SQLITE_OK)
    {
        INT next = sqlite3_step(stmt);
        if (next == SQLITE_ROW)
        {
            INT count = sqlite3_column_int(stmt, 0);
            if (!count) 
            {
                if (!getMsgFromServ(lSocket, count, idxM))
                {
                    sqlite3_finalize(stmt);
                    return FALSE;
                }
                sqlite3_finalize(stmt);
                sqlite3_close(db);
                //нужно закрывать базу данных после использования, чтобы при дальнейшем 
                //открытии и использовании не получить: "database is locked!"
                recievedData(lSocket);
                showMessages(GetDlgItem(hWnd, IDM_MAIN_LIST_OF_MESSAGES));
            }
            else 
            {
                if (!getLastMsgFromServ(lSocket, count, idxM))
                {
                    sqlite3_finalize(stmt);
                    return FALSE;
                }
                sqlite3_finalize(stmt);
                sqlite3_close(db);
                recievedData(lSocket);
                //send(listenSock, "SHOW_MSG_NOW", 1024, NULL);
                showMessages(GetDlgItem(hWnd, IDM_MAIN_LIST_OF_MESSAGES));
            }
        }
    }
    //sqlite3_finalize(stmt);
    sqlite3_close(db);
    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CONTEXTMENU:
    {
    //WM_CONTEXTMENU - оптравляет сообщение (срабатывает), и входит в WM_CONTEXTMENU при клике 
    //правой кнопкой мыши;
    //WM_LBUTTONDOWN - оптправляет сообщение (срабатывает), и входит в WM_LBUTTONUP при нажатии 
    //левой кнопки мыши во время клика;
    //WM_LBUTTONUP - оптравляет сообщение (срабатывает), и входит в WM_LBUTTONUP при отпускании
    //левой кнопки мыши во время клика;
    HWND wmId = (HWND)wParam;
    INT idx = SendMessage(GetDlgItem(hWnd, IDM_MAIN_USER_LIST), LB_GETCURSEL, 0, 0);
    if (wmId == GetDlgItem(hWnd, IDM_MAIN_USER_LIST) && idx != -1)
    //LBN_SELCHANGE - работает когда при выборе мышки мы нажимаем левую кнопку 
    {
        HMENU hMenu = CreatePopupMenu();
        AppendMenu(hMenu, MF_STRING, IDB_MODIFY_USER, L"Изменить");
        //AppendMenu - добавляет список popup menu новые слова
        //hMENU - handle hmenu
        //uFlags - сюда пишем команду которая нужно выполнить
        //uIDNewItem - id объекта
        //lpNewItem - название объекта
        AppendMenu(hMenu, MF_STRING, IDB_DELETE_USER, L"Удалить");
        POINT pos;
        GetCursorPos(&pos);
        //GetCursorPos - сохраняет положение мышки и сохраняет данные в объекте структуры POINT
        SetForegroundWindow(hWnd);
        //SetForegroundWindow - выводит окно POPUP на передний план
        UINT num = TrackPopupMenu(hMenu, TPM_LEFTALIGN | TPM_LEFTBUTTON | TPM_RETURNCMD, pos.x, pos.y, 0, hWnd, NULL);
        //TrackPopupMenu - отображает контекстное POPUP меню 
        //TPM_RETURNCMD - вернуть выбранный номер
        switch (num)
        {
        case IDB_MODIFY_USER:
            classModUserInfo(hWnd, SendMessage(GetDlgItem(hWnd, IDM_MAIN_USER_LIST), LB_GETCURSEL, 0, 0));
             if (updateList(GetDlgItem(hWnd, IDM_MAIN_USER_LIST)) == 1)
             {
                return 1;
             }
             break;
        case IDB_DELETE_USER:
            deleteUser(SendMessage(GetDlgItem(hWnd, IDM_MAIN_USER_LIST), LB_GETCURSEL, 0, 0));
            //SendMessage(GetDlgItem(hWnd, IDM_USER_LIST), LB_GETCURSEL, 0, 0) - конструкция 
            //чтобы получить id/индекс выбранного пользователя
            //LB_GETCURSEL - флаг на получение индекса пользователя из дескриптора и всё это
            //выполняется через SendMessage работающий с системой Windows
            if (updateList(GetDlgItem(hWnd, IDM_MAIN_USER_LIST)) == 1)
            {
                return 1;
            }
            break;
        }
    }
    idx = SendMessage(GetDlgItem(hWnd, IDM_MAIN_LIST_OF_MESSAGES), LB_GETCURSEL, 0, 0);
    //LB_GETCURSEL - возвращает индекс выбранного в данный момент элемента (если таковой имеется) в ListBox;
    if (wmId == GetDlgItem(hWnd, IDM_MAIN_LIST_OF_MESSAGES) && idx != -1) 
    {
        HMENU hMenu = CreatePopupMenu();
        AppendMenu(hMenu, MF_STRING, IDB_MODIFY_MESSAGE, L"Изменить");
        AppendMenu(hMenu, MF_STRING, IDB_REMOVE_MESSAGE, L"Удалить");
        POINT pos;
        GetCursorPos(&pos);
        SetForegroundWindow(hWnd);
        UINT num = TrackPopupMenu(hMenu, TPM_LEFTALIGN | TPM_LEFTBUTTON | TPM_RETURNCMD | TPM_RIGHTBUTTON, pos.x, pos.y, 0, hWnd, NULL);
        switch (num) 
        {
        case IDB_MODIFY_MESSAGE:
            break;
        case IDB_REMOVE_MESSAGE:
            removingMsg(listenSock, SendMessage(GetDlgItem(hWnd, IDM_MAIN_LIST_OF_MESSAGES), LB_GETCURSEL, 0, 0), SendMessage(GetDlgItem(hWnd, IDM_MAIN_USER_LIST), LB_GETCURSEL, 0, 0));
            break;
        }
    }
    }
    break;
    case WM_COMMAND:
    {
    //WM_COMMAND - оптравляет сообщение (срабатывает) при клике на какой либо из элементов 
    //родительского окна, самой формы окна;
        if (MK_LBUTTON & wParam && LOWORD(wParam) == IDM_MAIN_USER_LIST)
        //MK_LBUTTON - define, или же константа для обработки нажатия левой кнопки мыши 
        //LOWORD(wParam) - берёт два нижних байта и сравнивает с номером (id) HMENU Listbox
        {
            getLocalMSG(listenSock, SendMessage(GetDlgItem(hWnd, IDM_MAIN_USER_LIST), LB_GETCURSEL, 0, 0), hWnd);
        }
        WORD notificationCode = HIWORD(wParam);
        //WORD - unsigned short
        WORD controlID = LOWORD(wParam);
        if (notificationCode == EN_CHANGE) 
        {
            switch (controlID) 
            {
            case IDR_SEARCH_FIELD:
                accountSearch(GetDlgItem(hWnd, IDR_SEARCH_FIELD), GetDlgItem(hWnd, IDM_MAIN_USER_LIST));
            break;
            }
        }
        switch (LOWORD(wParam))
        {
        case IDB_ABOUT_PROGRAM:
            CreatingAuthorWindow(hWnd);
        break;
        case IDB_EXIT:
            DestroyWindow(hWnd);
        break;
        case IDB_ADD_USER:
            addUser();
        if (updateList(GetDlgItem(hWnd, IDM_MAIN_USER_LIST)) == 1) 
        {
            return 1;
        }
        break;
        case IDB_SEND_MES: 
        {
            sendMesToServ(hWnd, SendMessage(GetDlgItem(hWnd, IDM_MAIN_USER_LIST), LB_GETCURSEL, 0, 0));
            recievedData(listenSock);
            if (!getLocalMSG(listenSock, SendMessage(GetDlgItem(hWnd, IDM_MAIN_USER_LIST), LB_GETCURSEL, 0, 0), hWnd)) 
            {
                return FALSE;
            }
            //showMessages(GetDlgItem(hWnd, IDM_MAIN_LIST_OF_MESSAGES));
        }
        break;
        case IDB_REGISTER_REGIST:
        {
            WCHAR wcPhone[USERSIZE];
            CHAR buffer[USERSIZE];
            if (connectToServ()) 
            {
                return 1;
            }
            GetWindowText(GetDlgItem(hWnd, IDR_REGISTRATION_PHONE), wcPhone, USERSIZE);
            WideCharToMultiByte(codePage, 0, wcPhone, wcslen(wcPhone) + 1, buffer, USERSIZE, NULL, NULL);
            if (checkingNumberPhone(buffer) == 1)
            {
                MessageBox(NULL, L"Пользователь ввёл неправелный номер", L"Ошибка", MB_OK | MB_ICONERROR);
                SetWindowText(GetDlgItem(hWnd, IDR_REGISTRATION_PHONE), L"");
            }
            else 
            {
                INT len = strlen(buffer);
                userInfo.setNumberPhone(buffer);
                SendMessage(hWnd, WM_CLOSE, 0, NULL);
                addAdditionalInfo();
            }
        }
        break;
        case IDB_REGISTER_ATHORIZ_ACCEPT: 
        {
            if (connectToServ()) 
            {
                return 1;
            }
            CONST INT SIZE = 1024;
            WCHAR wcNumPhone[SIZE];
            WCHAR wcEMAIL[SIZE];
            CHAR chNumPhone[SIZE];
            CHAR chEMAIL[SIZE];
            GetWindowText(GetDlgItem(hWnd, IDR_LOGIN_PHONE), wcNumPhone, SIZE);
            GetWindowText(GetDlgItem(hWnd, IDR_LOGIN_EMAIL), wcEMAIL, SIZE);
            WideCharToMultiByte(codePage, 0, wcNumPhone, wcslen(wcNumPhone)+1, chNumPhone, SIZE, NULL, NULL);
            WideCharToMultiByte(codePage, 0, wcEMAIL, wcslen(wcEMAIL)+1, chEMAIL, SIZE, NULL, NULL);
            if (!checkingNumberPhone(chNumPhone) || !checkingEMail(chEMAIL))
            {
                userInfo.setNumberPhone(chNumPhone);
                userInfo.setEmail(chEMAIL);
                dataLogin(listenSock);
                if (!recievedData(listenSock)) 
                {
                    MessageBox(NULL, L"Такого аккаунта не существует.\nСоздайте аккаунт пожалуйста.", L"Ошибка", MB_OK | MB_ICONERROR);
                }
                else 
                {
                    SendMessage(hWnd, WM_CLOSE, 0, NULL);
                    createUserWndProc();
                }
            }
        }
        break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_NOTIFY: 
    {
        HWND tabCtrl = GetDlgItem(hWnd, IDB_REGISTER_TABCONTROL);
        INT num = TabCtrl_GetCurSel(tabCtrl);
        if (num == 0)
        {
            ShowWindow(GetDlgItem(hWnd, IDM_REGISTER_PHONE), SW_SHOW);
            ShowWindow(GetDlgItem(hWnd, IDM_REGISTER_EMAIL), SW_HIDE);
            ShowWindow(GetDlgItem(hWnd, IDB_REGISTER_REGIST), SW_SHOW);
            ShowWindow(GetDlgItem(hWnd, IDB_REGISTER_ATHORIZ_ACCEPT), SW_HIDE);
            ShowWindow(GetDlgItem(hWnd, IDR_REGISTRATION_PHONE), SW_SHOW);
            ShowWindow(GetDlgItem(hWnd, IDR_LOGIN_PHONE), SW_HIDE);
            ShowWindow(GetDlgItem(hWnd, IDR_LOGIN_EMAIL), SW_HIDE);
        }
        else
        {
            ShowWindow(GetDlgItem(hWnd, IDM_REGISTER_PHONE), SW_SHOW);
            ShowWindow(GetDlgItem(hWnd, IDM_REGISTER_EMAIL), SW_SHOW);
            ShowWindow(GetDlgItem(hWnd, IDB_REGISTER_REGIST), SW_HIDE);
            ShowWindow(GetDlgItem(hWnd, IDB_REGISTER_ATHORIZ_ACCEPT), SW_SHOW);
            ShowWindow(GetDlgItem(hWnd, IDR_REGISTRATION_PHONE), SW_HIDE);
            ShowWindow(GetDlgItem(hWnd, IDR_LOGIN_PHONE), SW_SHOW);
            ShowWindow(GetDlgItem(hWnd, IDR_LOGIN_EMAIL), SW_SHOW);
        }
    }
    break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Обработчик сообщений для окна "О программе".
LRESULT CALLBACK AboutProgram(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) 
//LRESULT — это целочисленное значение, которое программа возвращает в Windows. Он содержит 
//ответ вашей программы на определенное сообщение. Значение этого значения зависит от кода 
//сообщения. 
{
    switch (message) 
    {
        case WM_COMMAND:
            switch (LOWORD(wParam)) 
            {
            case IDB_ABOUT_PROG_BUTTON_CANCEL:
                SendMessage(hWnd, WM_CLOSE, 0, NULL);
                //Msg (второй параметр) - вписываем нужную команду сообщение 
                //Список комманд - в Windows Notifications
                break;
            }
        break;
        default: 
        {
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    return 0;
}
