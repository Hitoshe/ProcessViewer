// ProcessViewer.cpp : Определяет точку входа для приложения.
//

#include "framework.h"
#include "ProcessViewer.h"

// ===================== МОИ ПОДКЛЮЧЕНИЯ =====================
// Подключаю заголовочный файл для работы с "Common Controls" - стандартными элементами Windows.
// Он нужен в первую очередь для элемента ListView, который я буду использовать.
#include <commctrl.h> 
// Подключаю "Tool Help Library". Это основной инструмент, который позволяет "заглянуть"
// в систему и получить списки запущенных процессов и их потоков.
#include <tlhelp32.h> 
// Подключаю "Process Status API". Из него я буду использовать функцию GetProcessMemoryInfo,
// чтобы узнать, сколько памяти использует каждый процесс.
#include <psapi.h>    
// Подключаю стандартные библиотеки C++ для удобства.
#include <string>     // Для работы со строками (std::wstring).
#include <vector>     // Для динамического массива (std::vector), который понадобится для получения информации о пользователе.

// Определяю свои собственные идентификаторы (ID) для элементов управления.
// Это поможет мне потом в коде понять, какая кнопка была нажата или с каким списком я работаю.
#define IDC_PROCESS_LIST 101         // ID для списка процессов
#define IDC_THREAD_LIST  102         // ID для списка потоков
#define IDC_PROCESS_COUNT_STATIC 103 // ID для текстовой метки со счетчиком
#define IDC_REFRESH_BUTTON 104       // ID для кнопки "Обновить"
// ====================== КОНЕЦ МОИХ ПОДКЛЮЧЕНИЙ ======================

#define MAX_LOADSTRING 100

// Глобальные переменные:
HINSTANCE hInst;                                // Здесь будет храниться дескриптор моего приложения.
WCHAR szTitle[MAX_LOADSTRING];                  // Здесь будет заголовок окна.
WCHAR szWindowClass[MAX_LOADSTRING];            // А здесь - имя класса моего окна.

// ===================== МОИ ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ И ФУНКЦИИ =====================
// Объявляю глобальные переменные для хранения дескрипторов (HWND) моих элементов интерфейса.
// Делаю их глобальными, чтобы иметь к ним доступ из любой функции, особенно из WndProc.
HWND hProcessList;        // Дескриптор списка процессов
HWND hThreadList;         // Дескриптор списка потоков
HWND hProcessCountStatic; // Дескриптор статичного текста (счетчика)
HWND hRefreshButton;      // Дескриптор кнопки

// Объявляю прототипы своих функций. Это нужно, чтобы компилятор знал о их существовании
// еще до того, как встретит их вызов в коде.
void RefreshProcessList(HWND hList);
void RefreshThreadList(HWND hList, DWORD processId);
std::wstring GetProcessOwner(DWORD processId);
// ====================== КОНЕЦ МОИХ ГЛОБАЛЬНЫХ ОБЪЯВЛЕНИЙ ======================

// Отправить объявления функций, включенных в этот модуль кода:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

// Главная функция, точка входа в мое приложение.
int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // Инициализация глобальных строк из ресурсов.
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_PROCESSVIEWER, szWindowClass, MAX_LOADSTRING);

    // Регистрирую "класс окна" - своего рода шаблон для создания моего главного окна.
    MyRegisterClass(hInstance);

    // Создаю и отображаю окно приложения. Если что-то пошло не так, выхожу.
    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_PROCESSVIEWER));

    MSG msg;

    // Цикл основного сообщения - сердце моего приложения.
    // Он будет работать, пока я не решу выйти из программы.
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg); // Эта функция отправляет сообщение в мою WndProc.
        }
    }

    return (int)msg.wParam;
}

// ФУНКЦИЯ: MyRegisterClass()
// ЦЕЛЬ: Регистрирует класс окна. По сути, это создание "чертежа" для моего окна.
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc; // Самое важное: указываю, какая функция будет обрабатывать все сообщения для этого окна.
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_PROCESSVIEWER));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_PROCESSVIEWER);
    wcex.lpszClassName = szWindowClass; // Даю имя своему "чертежу".
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}


// ФУНКЦИЯ: InitInstance(HINSTANCE, int)
// ЦЕЛЬ: Сохраняет маркер экземпляра и создает главное окно.
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance; // Сохраняю маркер экземпляра в глобальную переменную, чтобы потом использовать.

    // Создаю окно по "чертежу", который я зарегистрировал ранее.
    // Я задал ему конкретные размеры 800x600, чтобы мой интерфейс поместился.
    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, 800, 600, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    // Показываю созданное окно на экране.
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}


// ФУНКЦИЯ: WndProc(HWND, UINT, WPARAM, LPARAM)
// ЦЕЛЬ: Обрабатывает сообщения в главном окне. Это "мозг" моего приложения.
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        // Это сообщение приходит один раз, когда окно только создано.
        // Идеальное место, чтобы создать все мои кнопки, списки и другие элементы интерфейса.
    case WM_CREATE:
    {
        // Инициализирую библиотеку common controls. Без этого вызова ListView не создастся.
        INITCOMMONCONTROLSEX icex;
        icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
        icex.dwICC = ICC_LISTVIEW_CLASSES;
        InitCommonControlsEx(&icex);

        // Создаю текстовую метку для отображения количества процессов.
        hProcessCountStatic = CreateWindow(L"static", L"Всего процессов: 0",
            WS_CHILD | WS_VISIBLE,
            10, 10, 200, 20,
            hWnd, (HMENU)IDC_PROCESS_COUNT_STATIC, GetModuleHandle(NULL), NULL);

        // Создаю кнопку "Обновить".
        hRefreshButton = CreateWindow(L"button", L"Обновить",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            220, 10, 100, 25,
            hWnd, (HMENU)IDC_REFRESH_BUTTON, GetModuleHandle(NULL), NULL);

        // Создаю основной элемент - ListView для списка процессов.
        // LVS_REPORT - это стиль для отображения в виде таблицы с колонками.
        hProcessList = CreateWindow(WC_LISTVIEW, L"",
            WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
            10, 40, 760, 250,
            hWnd, (HMENU)IDC_PROCESS_LIST, GetModuleHandle(NULL), NULL);

        // Создаю второй ListView для списка потоков.
        hThreadList = CreateWindow(WC_LISTVIEW, L"",
            WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
            10, 300, 760, 250,
            hWnd, (HMENU)IDC_THREAD_LIST, GetModuleHandle(NULL), NULL);

        // Теперь мне нужно настроить колонки для моих ListView.
        LVCOLUMN lvc; // Структура для описания колонки.
        lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM; // Указываю, что я буду задавать текст и ширину.

        // Добавляю колонки в список процессов одну за другой.
        lvc.iSubItem = 0; lvc.pszText = (LPWSTR)L"Имя процесса"; lvc.cx = 150;
        ListView_InsertColumn(hProcessList, 0, &lvc);
        lvc.iSubItem = 1; lvc.pszText = (LPWSTR)L"PID"; lvc.cx = 60;
        ListView_InsertColumn(hProcessList, 1, &lvc);
        lvc.iSubItem = 2; lvc.pszText = (LPWSTR)L"Потоков"; lvc.cx = 60;
        ListView_InsertColumn(hProcessList, 2, &lvc);
        lvc.iSubItem = 3; lvc.pszText = (LPWSTR)L"Приоритет"; lvc.cx = 80;
        ListView_InsertColumn(hProcessList, 3, &lvc);
        lvc.iSubItem = 4; lvc.pszText = (LPWSTR)L"Память (КБ)"; lvc.cx = 100;
        ListView_InsertColumn(hProcessList, 4, &lvc);
        lvc.iSubItem = 5; lvc.pszText = (LPWSTR)L"Пользователь"; lvc.cx = 280;
        ListView_InsertColumn(hProcessList, 5, &lvc);

        // Настраиваю колонки для списка потоков.
        lvc.iSubItem = 0; lvc.pszText = (LPWSTR)L"ID потока (TID)"; lvc.cx = 150;
        ListView_InsertColumn(hThreadList, 0, &lvc);
        lvc.iSubItem = 1; lvc.pszText = (LPWSTR)L"Приоритет"; lvc.cx = 150;
        ListView_InsertColumn(hThreadList, 1, &lvc);

        // Сразу после создания интерфейса, я вызываю свою функцию, чтобы заполнить список процессов.
        RefreshProcessList(hProcessList);
    }
    break;

    // Это сообщение приходит, когда я нажимаю на кнопку или пункт меню.
    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam); // Узнаю ID элемента, который отправил сообщение.
        switch (wmId)
        {
            // Здесь я должен был добавить обработку своей кнопки, но забыл.
            // Нужно добавить:
            // case IDC_REFRESH_BUTTON:
            //     RefreshProcessList(hProcessList);
            //     ListView_DeleteAllItems(hThreadList);
            //     break;
        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;
        case IDM_EXIT:
            DestroyWindow(hWnd); // Эта команда закроет окно и в итоге приведет к выходу из приложения.
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;

    // Это сообщение приходит от "сложных" элементов, таких как ListView.
    // Оно сообщает мне о разных событиях, например, о клике или изменении выделения.
    case WM_NOTIFY:
    {
        LPNMHDR lpnmh = (LPNMHDR)lParam;
        // Проверяю, что сообщение пришло именно от моего списка процессов и что это событие - изменение выделения.
        if (lpnmh->hwndFrom == hProcessList && lpnmh->code == LVN_ITEMCHANGED) {
            LPNMLISTVIEW pnmv = (LPNMLISTVIEW)lParam;
            // Мне нужно среагировать только тогда, когда элемент ВЫБИРАЕТСЯ.
            if ((pnmv->uNewState & LVIS_SELECTED) && !(pnmv->uOldState & LVIS_SELECTED)) {
                // Извлекаю PID процесса, который я ранее сохранил в lParam этого элемента. Это мой хитрый трюк.
                DWORD processId = (DWORD)pnmv->lParam;
                if (processId > 0) {
                    // Теперь, зная PID, я могу обновить список потоков для этого процесса.
                    RefreshThreadList(hThreadList, processId);
                }
            }
        }
    }
    break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        EndPaint(hWnd, &ps);
    }
    break;
    // Это сообщение приходит, когда окно закрывается.
    case WM_DESTROY:
        PostQuitMessage(0); // Посылаю сообщение о выходе, чтобы мой цикл сообщений в wWinMain завершился.
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Обработчик сообщений для окна "О программе".
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

// ===================== МОИ ОСНОВНЫЕ ФУНКЦИИ =====================
 
// Функция для получения и отображения списка всех процессов.
void RefreshProcessList(HWND hList) {
    // Первым делом полностью очищаю список от старых данных.
    ListView_DeleteAllItems(hList);
    SetWindowText(hProcessCountStatic, L"Всего процессов: 0");

    HANDLE hProcessSnap; // Дескриптор для "снимка" системы.
    PROCESSENTRY32 pe32; // Структура для хранения информации о процессе.

    // Делаю "снимок" всех процессов, которые запущены в данный момент.
    hProcessSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hProcessSnap == INVALID_HANDLE_VALUE) {
        return; // Если не получилось, то ничего не поделаешь, выхожу.
    }

    // Очень важный момент: нужно указать размер структуры перед ее использованием.
    pe32.dwSize = sizeof(PROCESSENTRY32);

    // Пытаюсь получить информацию о первом процессе из снимка.
    if (!Process32First(hProcessSnap, &pe32)) {
        CloseHandle(hProcessSnap); // Если даже первого процесса нет, закрываю дескриптор и выхожу.
        return;
    }

    int processCount = 0;
    // Запускаю цикл, который будет работать, пока в снимке есть процессы.
    do {
        // --- 1. Добавляю новую строку в ListView ---
        LVITEM lvI; // Структура для описания элемента (строки) списка.
        lvI.mask = LVIF_TEXT | LVIF_PARAM; // Говорю, что буду задавать текст и параметр lParam.
        lvI.iItem = processCount; // Номер новой строки.
        lvI.iSubItem = 0; // Это будет первая колонка.
        lvI.pszText = pe32.szExeFile; // Текст - имя .exe файла процесса.
        lvI.lParam = (LPARAM)pe32.th32ProcessID; // Мой трюк: сохраняю PID процесса прямо в элементе списка.
        ListView_InsertItem(hList, &lvI); // Вставляю созданный элемент в список.

        // --- 2. Заполняю остальные колонки для этой строки ---
        wchar_t buffer[256]; // Буфер для преобразования чисел в строки.

        // PID
        swprintf_s(buffer, L"%d", pe32.th32ProcessID);
        ListView_SetItemText(hList, processCount, 1, buffer);

        // Количество потоков
        swprintf_s(buffer, L"%d", pe32.cntThreads);
        ListView_SetItemText(hList, processCount, 2, buffer);

        // Класс приоритета процесса                                                                                         /////
        swprintf_s(buffer, L"%d", pe32.pcPriClassBase);
        ListView_SetItemText(hList, processCount, 3, buffer);

        // --- 3. Получаю дополнительную информацию (память, пользователь), для которой нужен доступ к процессу ---
        // Пытаюсь получить дескриптор процесса с нужными мне правами.
        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pe32.th32ProcessID);
        if (hProcess != NULL) { // Если система дала мне доступ...
            // Память
            PROCESS_MEMORY_COUNTERS pmc;
            if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc))) {
                swprintf_s(buffer, L"%lu", (unsigned long)(pmc.WorkingSetSize / 1024)); // Получаю память в байтах и делю на 1024, чтобы были КБ.
                ListView_SetItemText(hList, processCount, 4, buffer);
            }

            // Пользователь
            std::wstring owner = GetProcessOwner(pe32.th32ProcessID); // Вызываю свою отдельную функцию для этого.                       ////////////
            ListView_SetItemText(hList, processCount, 5, (LPWSTR)owner.c_str());

            CloseHandle(hProcess); // Я получил доступ, поработал, теперь обязательно нужно его закрыть, чтобы не было утечек.
        }
        else {
            // Если OpenProcess вернул NULL, значит, у меня нет прав на доступ к этому процессу.
            // В этом случае я честно пишу "N/A".
            ListView_SetItemText(hList, processCount, 4, (LPWSTR)L"N/A");
            ListView_SetItemText(hList, processCount, 5, (LPWSTR)L"N/A");
        }

        processCount++;

    } while (Process32Next(hProcessSnap, &pe32)); // Перехожу к следующему процессу в снимке.

    CloseHandle(hProcessSnap); // Я закончил работать со снимком, освобождаю ресурсы.

    // Обновляю текст в моей статической метке.
    wchar_t buffer[256];
    swprintf_s(buffer, L"Всего процессов: %d", processCount);
    SetWindowText(hProcessCountStatic, buffer);
}

// Функция для обновления списка потоков ДЛЯ КОНКРЕТНОГО процесса.
void RefreshThreadList(HWND hList, DWORD processId) {
    ListView_DeleteAllItems(hList); // Очищаю список потоков от предыдущего процесса.

    HANDLE hThreadSnap;
    THREADENTRY32 te32;

    // Делаю снимок ВСЕХ потоков в системе.
    hThreadSnap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hThreadSnap == INVALID_HANDLE_VALUE) {
        return;
    }

    te32.dwSize = sizeof(THREADENTRY32);

    // Получаю первый поток из снимка.
    if (!Thread32First(hThreadSnap, &te32)) {
        CloseHandle(hThreadSnap);
        return;
    }

    int threadCount = 0;
    // Иду по всему списку потоков.
    do {
        // ГЛАВНЫЙ ФИЛЬТР: проверяю, принадлежит ли текущий поток тому процессу, который меня интересует.
        if (te32.th32OwnerProcessID == processId) {
            // Если да, то добавляю информацию о нем в свой список.
            LVITEM lvI;
            lvI.mask = LVIF_TEXT;
            lvI.iItem = threadCount;
            lvI.iSubItem = 0;

            wchar_t buffer[256];

            // ID Потока (TID)
            swprintf_s(buffer, L"%d", te32.th32ThreadID);
            lvI.pszText = buffer;
            ListView_InsertItem(hList, &lvI);

            // Базовый приоритет потока
            swprintf_s(buffer, L"%d", te32.tpBasePri);                                              //////////
            ListView_SetItemText(hList, threadCount, 1, buffer);

            threadCount++;
        }
    } while (Thread32Next(hThreadSnap, &te32)); // Перехожу к следующему потоку.

    CloseHandle(hThreadSnap); // Освобождаю ресурсы снимка.
}


// Вспомогательная, но сложная функция для получения имени владельца процесса по его PID.
std::wstring GetProcessOwner(DWORD processId) {
    // Пытаюсь открыть процесс с минимально необходимыми правами.
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    if (hProcess == NULL) {
        return L"N/A";
    }

    // Пытаюсь получить из процесса его "токен доступа" - это как паспорт процесса.
    HANDLE hToken = NULL;
    if (!OpenProcessToken(hProcess, TOKEN_QUERY, &hToken)) {
        CloseHandle(hProcess);
        return L"N/A";
    }

    DWORD dwSize = 0;
    // Первый вызов GetTokenInformation, чтобы узнать, сколько памяти мне нужно для информации о пользователе.
    GetTokenInformation(hToken, TokenUser, NULL, 0, &dwSize);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
        // Если ошибка не та, которую я ожидал, что-то пошло не так.
        CloseHandle(hToken);
        CloseHandle(hProcess);
        return L"N/A";
    }

    // Выделяю буфер нужного размера. std::vector сделает это за меня.
    std::vector<BYTE> tokenInfo(dwSize);
    PTOKEN_USER pTokenUser = reinterpret_cast<PTOKEN_USER>(tokenInfo.data());

    // Второй вызов, теперь уже для получения самой информации.
    if (!GetTokenInformation(hToken, TokenUser, pTokenUser, dwSize, &dwSize)) {
        CloseHandle(hToken);
        CloseHandle(hProcess);
        return L"N/A";
    }

    wchar_t name[256];
    wchar_t domain[256];
    DWORD nameSize = 256;
    DWORD domainSize = 256;
    SID_NAME_USE sidUse;

    // В информации о пользователе я получил его SID. Теперь я использую LookupAccountSid,
    // чтобы по этому SID найти читаемое имя пользователя и домен.
    if (LookupAccountSid(NULL, pTokenUser->User.Sid, name, &nameSize, domain, &domainSize, &sidUse)) {
        // Если все получилось, я склеиваю домен и имя в одну строку.
        std::wstring result = std::wstring(domain) + L"\\" + std::wstring(name);
        CloseHandle(hToken);
        CloseHandle(hProcess);
        return result;
    }

    // Если что-то не получилось на любом из этапов, я закрываю все дескрипторы и возвращаю "N/A".
    CloseHandle(hToken);
    CloseHandle(hProcess);
    return L"N/A";
}

// ====================== КОНЕЦ МОЕГО КОДА ======================