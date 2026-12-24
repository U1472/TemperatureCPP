// TemperatureCPP.cpp : Определяет точку входа для приложения.
//

#include "framework.h"
#include "TemperatureCPP.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include <climits>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <sstream>
#include <unordered_map>
#include <fstream>
#include <iomanip>
#include <limits>
#include "parser.h"

#define MAX_LOADSTRING 100

#define IDC_EDIT_TSTART     1001
#define IDC_EDIT_TEND       1002
#define IDC_EDIT_LAMBDA     1003
#define IDC_EDIT_C          1004
#define IDC_EDIT_N          1005
#define IDC_EDIT_LENGHT     1006
#define IDC_EDIT_EPSILON    1007
#define IDC_EDIT_TMAX       1008
#define IDC_EDIT_XCOORD     1009
#define IDC_BTN_START       1010
#define IDC_BTN_DRAW        1011
#define IDC_BTN_DRAW_COORD  1012
#define IDC_CHK_WATCHTMAX   1013
#define IDC_CHK_JACOBI      1014
#define IDC_RADIO_TRIPLE    1015
#define IDC_RADIO_QUAD      1016
#define IDC_RADIO_QUINT     1017
#define IDC_LABEL_STEPS     1018
#define IDC_LABEL_DELTAX    1019
#define IDC_BTN_SAVE_META   1020
#define IDC_BTN_SAVE_HIST   1021
#define IDC_STATIC_BASE     1200

#define DRAW_X 280
#define DRAW_Y 10
#define DRAW_W 660
#define DRAW_H 620

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

HWND hEditTStart, hEditTEnd, hEditLambda, hEditC, hEditN, hEditLength, hEditEpsilon, hEditTMax, hEditXCoord;
HWND hBtnStart, hBtnDraw, hBtnDrawCoord;
HWND hBtnSaveMeta, hBtnSaveHist;
HWND hChkWatchTMax, hChkJacobi;
HWND hRadioTriple, hRadioQuad, hRadioQuint;
HWND hLabelSteps, hLabelDeltaX;

std::vector<double>      g_pieces;
bool                     g_hasResult = false;
int                      g_lastSteps = 0;
int                      g_maxSnapshots = 1000;
int                      whichDraw = -1;
std::vector<std::vector<double>> g_snapshots;
std::vector<double> g_snapshotTimes;

ATOM                MyRegisterClass(HINSTANCE);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

static void CreateControls(HWND hWnd, HINSTANCE hInstance);
static void DoCalculation(HWND hWnd);
static void PaintBars(HWND hWnd, HDC hdc);

static bool GetDbl(HWND h, double& out) {
    wchar_t buf[64];
    GetWindowTextW(h, buf, 64);
    wchar_t* end = nullptr;
    out = wcstod(buf, &end);
    return end != buf;
}

static bool GetInt(HWND h, int& out) {
    wchar_t buf[64];
    GetWindowTextW(h, buf, 64);
    wchar_t* end = nullptr;
    long v = wcstol(buf, &end, 10);
    if (end == buf) return false;
    out = (int)v;
    return true;
}

static bool GetString(HWND h, std::wstring& out) {
    int len = GetWindowTextLengthW(h);
    if (len <= 0) {
        out.clear();
        return false;
    }
    out.resize(len + 1);
    int copied = GetWindowTextW(h, &out[0], len + 1);
    out.resize(copied);

    return copied > 0;
}

static void SetDbl(HWND h, double v) {
    wchar_t buf[64];
    swprintf_s(buf, L"%.6g", v);
    SetWindowTextW(h, buf);
}

static void UpdateDeltaXLabel() {
    double n, len;
    if (GetDbl(hEditN, n) && GetDbl(hEditLength, len)) {
        wchar_t buf[64];
        swprintf_s(buf, L"%.6g м.", len / n);
        SetWindowTextW(hLabelDeltaX, buf);
    }
}

static std::string WStringToString(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0,
        wstr.c_str(), (int)wstr.size(),
        nullptr, 0, nullptr, nullptr);
    std::string result(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0,
        wstr.c_str(), (int)wstr.size(),
        &result[0], size_needed, nullptr, nullptr);
    return result;
}

static std::wstring Utf8ToString(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0,
        str.c_str(), (int)str.size(),
        nullptr, 0);
    std::wstring result(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0,
        str.c_str(), (int)str.size(),
        &result[0], size_needed);
    return result;
}


int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_TEMPERATURECPP, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow)) {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_TEMPERATURECPP));
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex{};
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_TEMPERATURECPP));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);   // как в WinForms
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_TEMPERATURECPP);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&wcex);
}

static void CreateControls(HWND hWnd, HINSTANCE hInstance)
{
    struct FieldDef {
        const wchar_t* label;
        int            editId;
        HWND* edit;
        const wchar_t* defVal;
    };

    FieldDef fields[] = {
        { L"T start:",  IDC_EDIT_TSTART,  &hEditTStart,  L"300"                                 },
        { L"T end:",    IDC_EDIT_TEND,    &hEditTEnd,    L"400"                                 },
        { L"lambda:",   IDC_EDIT_LAMBDA,  &hEditLambda,  L"1"                                   },
        { L"c:",        IDC_EDIT_C,       &hEditC,       L"T^3*0 + T^2*0.00001 + T*0.003 + 10"  },
        { L"n:",        IDC_EDIT_N,       &hEditN,       L"10"                                  },
        { L"lenght:",   IDC_EDIT_LENGHT,  &hEditLength,  L"1"                                   },
        { L"epsilon:",  IDC_EDIT_EPSILON, &hEditEpsilon, L"0.01"                                },
        { L"t max:",    IDC_EDIT_TMAX,    &hEditTMax,    L"1000000"                             },
        { L"x coord:",  IDC_EDIT_XCOORD,  &hEditXCoord,  L"0.5"                                 },
    };

    int y = 10;
    for (auto& fd : fields) {
        CreateWindowW(L"STATIC", fd.label,
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            10, y + 4, 110, 20, hWnd, nullptr, hInstance, nullptr);

        *fd.edit = CreateWindowW(L"EDIT", fd.defVal,
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_LEFT,
            130, y, 60, 22, hWnd,
            (HMENU)(INT_PTR)fd.editId, hInstance, nullptr);
        y += 28;
    }

    // Радиокнопки
    y += 8;
    hRadioTriple = CreateWindowW(L"BUTTON", L"deltaT = 0.001",
        WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP,
        10, y, 240, 22, hWnd, (HMENU)IDC_RADIO_TRIPLE, hInstance, nullptr);
    y += 25;
    hRadioQuad = CreateWindowW(L"BUTTON", L"deltaT = 0.0001",
        WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
        10, y, 240, 22, hWnd, (HMENU)IDC_RADIO_QUAD, hInstance, nullptr);
    y += 25;
    hRadioQuint = CreateWindowW(L"BUTTON", L"deltaT = 0.00001",
        WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
        10, y, 240, 22, hWnd, (HMENU)IDC_RADIO_QUINT, hInstance, nullptr);
    y += 30;

    // Чекбоксы
    hChkWatchTMax = CreateWindowW(L"BUTTON", L"Ограничить t max",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_GROUP,
        10, y, 240, 22, hWnd, (HMENU)IDC_CHK_WATCHTMAX, hInstance, nullptr);
    y += 25;
    hChkJacobi = CreateWindowW(L"BUTTON", L"Использовать явную схему",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        10, y, 240, 22, hWnd, (HMENU)IDC_CHK_JACOBI, hInstance, nullptr);
    y += 30;

    // Кнопки
    hBtnStart = CreateWindowW(L"BUTTON", L"Старт",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        10, y, 180, 32, hWnd, (HMENU)IDC_BTN_START, hInstance, nullptr);
    y += 37;
    hBtnDraw = CreateWindowW(L"BUTTON", L"Рисовать тепловую карту",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        10, y, 180, 32, hWnd, (HMENU)IDC_BTN_DRAW, hInstance, nullptr);
    y += 37;
    hBtnDrawCoord = CreateWindowW(L"BUTTON", L"Рисовать по координате",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        10, y, 180, 32, hWnd, (HMENU)IDC_BTN_DRAW_COORD, hInstance, nullptr);
    y += 40;

    // Счётчик шагов
    CreateWindowW(L"STATIC", L"Шагов:",
        WS_CHILD | WS_VISIBLE,
        10, y + 2, 60, 20, hWnd, nullptr, hInstance, nullptr);
    hLabelSteps = CreateWindowW(L"STATIC", L"0",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        75, y + 2, 200, 20, hWnd, (HMENU)IDC_LABEL_STEPS, hInstance, nullptr);
    y += 20;

    // Длина шага
    CreateWindowW(L"STATIC", L"Шаг:",
        WS_CHILD | WS_VISIBLE,
        10, y + 2, 60, 20, hWnd, nullptr, hInstance, nullptr);
    hLabelDeltaX = CreateWindowW(L"STATIC", L"0",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        75, y + 2, 200, 20, hWnd, (HMENU)IDC_LABEL_DELTAX, hInstance, nullptr);

    // Кнопки сохранения результатов
    y += 30;
    hBtnSaveMeta = CreateWindowW(L"BUTTON", L"Сохранить метаданные",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        10, y, 240, 32, hWnd, (HMENU)IDC_BTN_SAVE_META, hInstance, nullptr);
    y += 37;
    hBtnSaveHist = CreateWindowW(L"BUTTON", L"Сохранить историю результата",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        10, y, 240, 32, hWnd, (HMENU)IDC_BTN_SAVE_HIST, hInstance, nullptr);

    // Радиокнопки по умолчанию
    SendMessage(hRadioTriple, BM_SETCHECK, BST_CHECKED, 0);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    HWND hWnd = CreateWindowW(szWindowClass, szTitle,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, 0, 1020, 760,
        nullptr, nullptr, hInstance, nullptr);

    if (!hWnd) return FALSE;

    CreateControls(hWnd, hInstance);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
    UpdateDeltaXLabel();
    return TRUE;
}

static void RecordSnapshot(const std::vector<double>& state, int t,
    int& snapshotStep, int& snapshotInterval)
{
    snapshotStep++;

    if (g_snapshots.size() >= g_maxSnapshots) {
        std::vector<std::vector<double>> kept;
        std::vector<double> keptTimes;
        for (size_t i = 1; i < g_snapshots.size(); i += 2) {
            kept.push_back(std::move(g_snapshots[i]));
            keptTimes.push_back(g_snapshotTimes[i]);
        }
        g_snapshots = std::move(kept);
        g_snapshotTimes = std::move(keptTimes);
        snapshotInterval *= 2;
    }

    if (snapshotStep == snapshotInterval) {
        g_snapshots.push_back(state);
        g_snapshotTimes.push_back(t);
        snapshotStep = 0;
    }
}

static void DoCalculation(HWND hWnd)
{
    Parser parser;
    g_snapshots.clear();   // иначе история копится между запусками
    g_snapshotTimes.clear();

    double temperatureStart, temperatureEnd, lenght, accuracy;
    std::wstring cStr, lambdaStr;
    int intervalCount = 0;

    if (!GetString(hEditC, cStr) || !GetString(hEditLambda, lambdaStr) ||
        !GetDbl(hEditTStart, temperatureStart) || !GetDbl(hEditTEnd, temperatureEnd) ||
        !GetDbl(hEditLength, lenght) || !GetDbl(hEditEpsilon, accuracy) ||
        !GetInt(hEditN, intervalCount) || intervalCount <= 1 || lenght <= 0.0) {
        MessageBoxW(hWnd, L"Некорректные входные данные.", L"Ошибка",
            MB_OK | MB_ICONERROR);
        return;
    }

    std::function<double(double)> findC, findLambda;
    try {
        findC = parser.compileRPN(parser.shuntingYard(WStringToString(cStr)));
        findLambda = parser.compileRPN(parser.shuntingYard(WStringToString(lambdaStr)));
    }
    catch (const std::exception& ex) {
        // Ошибка парсинга не должна ронять приложение — показываем её в окне
        std::wstring err = L"Некорректное выражение для c или lambda:\n" + Utf8ToString(ex.what());
        MessageBoxW(hWnd, err.c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }

    double deltaX = lenght / intervalCount;
    double deltaT = 0.0;
    if (IsDlgButtonChecked(hWnd, IDC_RADIO_TRIPLE) == BST_CHECKED)      deltaT = 0.001;
    else if (IsDlgButtonChecked(hWnd, IDC_RADIO_QUAD) == BST_CHECKED) deltaT = 0.0001;
    else if (IsDlgButtonChecked(hWnd, IDC_RADIO_QUINT) == BST_CHECKED) deltaT = 0.00001;
    else {
        MessageBoxW(hWnd, L"Не выбрана точность по времени (deltaT).", L"Ошибка",
            MB_OK | MB_ICONERROR);
        return;
    }

    bool isExplicit = true;

    if (IsDlgButtonChecked(hWnd, IDC_CHK_JACOBI) != BST_CHECKED) {
        isExplicit = false;
    }

    double C_min = findC(temperatureStart);
    double lambda_min = findLambda(temperatureStart);

    if (C_min <= 1e-10) C_min = 1e-10;
    if (lambda_min <= 1e-10) lambda_min = 1e-10;

    std::vector<double> pieces(intervalCount + 1);

    pieces[0] = temperatureEnd;
    for (int i = 1; i <= intervalCount; ++i) pieces[i] = temperatureStart;

    int tMax = INT_MAX;
    if (IsDlgButtonChecked(hWnd, IDC_CHK_WATCHTMAX) == BST_CHECKED) {
        int tmp = 1000000;
        GetInt(hEditTMax, tmp);
        tMax = tmp;
    }

    int t = 0;
    if (isExplicit)
    {
        double deltaT_max = 0.5 * C_min * deltaX * deltaX / lambda_min;
        if (deltaT > deltaT_max) {
            wchar_t msg[512];
            swprintf_s(msg,
                L"Внимание! Выбранный deltaT = %g превышает максимально допустимый для устойчивости: %g.\nРешение может быть неустойчивым.",
                deltaT, deltaT_max);
            MessageBoxW(hWnd, msg, L"Предупреждение", MB_OK | MB_ICONWARNING);
        }

        std::vector<double> next(intervalCount + 1);
        int snapshotInterval = 1;
        int snapshotStep = 0;
        while (fabs(pieces[intervalCount] - temperatureEnd) > accuracy && tMax >= t) {
            next[0] = pieces[0];

            for (int i = 1; i < intervalCount; ++i) {
                double C = findC(pieces[i]);
                next[i] = pieces[i]
                    + findLambda(pieces[i]) * deltaT
                    * (pieces[i + 1] - 2 * pieces[i] + pieces[i - 1])
                    / (deltaX * deltaX * C);
            }

            int last = intervalCount;
            double C = findC(pieces[last]);
            double lambda = findLambda(pieces[last]);
            next[last] = pieces[last]
                + deltaT * lambda * 2 * (pieces[last - 1] - pieces[last])
                / (deltaX * deltaX * C);

            pieces.swap(next);
            ++t;

            RecordSnapshot(pieces, t, snapshotStep, snapshotInterval);
        }
    }
    else
    {
        std::vector<double> next(intervalCount + 1);

        std::vector<double> lower(intervalCount + 1);
        std::vector<double> diag(intervalCount + 1);
        std::vector<double> upper(intervalCount + 1);
        std::vector<double> rhs(intervalCount + 1);

        std::vector<double> cPrime(intervalCount + 1);
        std::vector<double> dPrime(intervalCount + 1);

        const int N = intervalCount;
        int snapshotInterval = 1;
        int snapshotStep = 0;

        while (fabs(pieces[N] - temperatureEnd) > accuracy && t < tMax)
        {
            std::vector<double> prevIter = pieces;
            std::vector<double> curIter(intervalCount + 1);

            const int maxPicard = 50;
            double diff = 1e30;

            for (int picard = 0; picard < maxPicard && diff > 1e-10; ++picard)
            {
                auto lambda_face = [&](int i, int j) {
                    double li = findLambda(prevIter[i]);
                    double lj = findLambda(prevIter[j]);
                    return 2.0 * li * lj / (li + lj);
                    };

                for (int i = 1; i <= N; ++i) {
                    double C = findC(prevIter[i]);
                    double lam_im = (i > 1) ? lambda_face(i, i - 1) : 0.0;
                    double lam_ip = (i < N) ? lambda_face(i, i + 1) : 0.0;

                    double a_im = deltaT * lam_im / (deltaX * deltaX * C);
                    double a_ip = deltaT * lam_ip / (deltaX * deltaX * C);

                    lower[i] = -a_im;
                    diag[i] = 1.0 + a_im + a_ip;
                    upper[i] = -a_ip;
                    rhs[i] = pieces[i];
                }

                {
                    double C1 = findC(prevIter[1]);
                    double lam_0 = findLambda(temperatureEnd);
                    double lam_1 = findLambda(prevIter[1]);
                    double lam_face_0 = 2.0 * lam_0 * lam_1 / (lam_0 + lam_1);
                    double a_0 = deltaT * lam_face_0 / (deltaX * deltaX * C1);

                    lower[1] = 0.0;
                    diag[1] += a_0;
                    rhs[1] += a_0 * temperatureEnd;
                }
                {
                    double C_N = findC(prevIter[N]);
                    double lam_face = lambda_face(N, N - 1);
                    double a_im = deltaT * lam_face / (deltaX * deltaX * C_N);

                    lower[N] = -2.0 * a_im;
                    upper[N] = 0.0;
                    diag[N] = 1.0 + 2.0 * a_im;
                }

                cPrime[1] = upper[1] / diag[1];
                dPrime[1] = rhs[1] / diag[1];
                for (int i = 2; i <= N; ++i) {
                    double denom = diag[i] - lower[i] * cPrime[i - 1];
                    cPrime[i] = upper[i] / denom;
                    dPrime[i] = (rhs[i] - lower[i] * dPrime[i - 1]) / denom;
                }
                curIter[N] = dPrime[N];
                for (int i = N - 1; i >= 1; --i)
                    curIter[i] = dPrime[i] - cPrime[i] * curIter[i + 1];
                curIter[0] = pieces[0];

                diff = 0.0;
                for (int i = 1; i <= N; ++i)
                    diff = (((diff) > (fabs(curIter[i] - prevIter[i]))) ? (diff) : (fabs(curIter[i] - prevIter[i])));

                prevIter.swap(curIter);
            }

            pieces.swap(prevIter);
            ++t;

            RecordSnapshot(pieces, t, snapshotStep, snapshotInterval);
        }
    }


    g_pieces = std::move(pieces);
    g_hasResult = true;
    g_lastSteps = t;

    wchar_t buf[64];
    swprintf_s(buf, L"%d", t);
    SetWindowTextW(hLabelSteps, buf);
}

static void TemperatureToRGB(double value, int& r, int& g, int& b)
{
    value = (value < 0.0) ? 0.0 : (value > 1.0 ? 1.0 : value);
    if (value < 0.33333) {
        r = 0;
        g = (int)(255.0 * value * 3.0);
        b = 255;
    }
    else if (value < 0.66666) {
        r = (int)(255.0 * (value - 0.33333) * 3.0);
        g = 255;
        b = (int)(255.0 * (1.0 - (value - 0.33333) * 3.0));
    }
    else {
        r = 255;
        g = (int)(255.0 * (1.0 - (value - 0.66666) * 3.0));
        b = 0;
    }
    r = (r < 0) ? 0 : (r > 255 ? 255 : r);
    g = (g < 0) ? 0 : (g > 255 ? 255 : g);
    b = (b < 0) ? 0 : (b > 255 ? 255 : b);
}

// Параметры прогона, перечитываемые из GUI в момент сохранения
struct RunParams {
    std::wstring cStr, lambdaStr;
    double temperatureStart = 0.0, temperatureEnd = 0.0;
    double lenght = 0.0, accuracy = 0.0, deltaT = 0.0, deltaX = 0.0;
    int intervalCount = 0;
};

static bool ReadRunParams(HWND hWnd, RunParams& p) {
    if (!GetString(hEditC, p.cStr) || !GetString(hEditLambda, p.lambdaStr) ||
        !GetDbl(hEditTStart, p.temperatureStart) || !GetDbl(hEditTEnd, p.temperatureEnd) ||
        !GetDbl(hEditLength, p.lenght) || !GetDbl(hEditEpsilon, p.accuracy) ||
        !GetInt(hEditN, p.intervalCount) || p.intervalCount <= 1 || p.lenght <= 0.0) {
        MessageBoxW(hWnd, L"Некорректные входные данные.", L"Ошибка",
            MB_OK | MB_ICONERROR);
        return false;
    }

    p.deltaX = p.lenght / p.intervalCount;
    if (IsDlgButtonChecked(hWnd, IDC_RADIO_TRIPLE) == BST_CHECKED)      p.deltaT = 0.001;
    else if (IsDlgButtonChecked(hWnd, IDC_RADIO_QUAD) == BST_CHECKED) p.deltaT = 0.0001;
    else if (IsDlgButtonChecked(hWnd, IDC_RADIO_QUINT) == BST_CHECKED) p.deltaT = 0.00001;
    else {
        MessageBoxW(hWnd, L"Не выбрана точность по времени (deltaT).", L"Ошибка",
            MB_OK | MB_ICONERROR);
        return false;
    }
    return true;
}

// Первый свободный файл вида base0.csv, base1.csv, ... — нумерация с 0, без перезаписи
static std::string FirstFreeFileName(const std::string& base) {
    for (int i = 0; ; ++i) {
        std::string name = base + std::to_string(i) + ".csv";
        if (GetFileAttributesA(name.c_str()) == INVALID_FILE_ATTRIBUTES) {
            return name;
        }
    }
}

// Уведомление об успехе с полным путём к файлу
static void ReportSaved(HWND hWnd, const std::string& fileName) {
    std::wstring wname(fileName.begin(), fileName.end());   // имя только ASCII
    wchar_t full[MAX_PATH] = {};
    GetFullPathNameW(wname.c_str(), MAX_PATH, full, nullptr);
    std::wstring msg = L"Сохранено:\n" + std::wstring(full);
    MessageBoxW(hWnd, msg.c_str(), L"Готово", MB_OK | MB_ICONINFORMATION);
}

// Общая шапка метаданных для profile.csv и history.csv
static void WriteRunHeader(std::ostream& out, const std::string& schemeName,
    const RunParams& p, int t_lastStep)
{
    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    out << "# scheme=" << schemeName << '\n';
    out << "# c_expr=" << WStringToString(p.cStr) << '\n';
    out << "# lambda_expr=" << WStringToString(p.lambdaStr) << '\n';
    out << "# T_start=" << p.temperatureStart << '\n';
    out << "# T_end=" << p.temperatureEnd << '\n';
    out << "# n=" << p.intervalCount << '\n';
    out << "# length=" << p.lenght << '\n';
    out << "# deltaT=" << p.deltaT << '\n';
    out << "# deltaX=" << p.deltaX << '\n';
    out << "# epsilon=" << p.accuracy << '\n';
    out << "# steps=" << t_lastStep << '\n';
    out << "# t_phys=" << (double)t_lastStep * p.deltaT << '\n';
}

// Сохраняет метаданные прогона и финальный профиль T(x) в profileN.csv
static void SaveProfile(HWND hWnd, const std::string& schemeName, int t_lastStep) {
    if (!g_hasResult || g_pieces.empty()) {
        MessageBoxW(hWnd, L"Нет результатов расчёта — сначала нажмите «Старт».",
            L"Ошибка", MB_OK | MB_ICONWARNING);
        return;
    }

    RunParams p;
    if (!ReadRunParams(hWnd, p)) return;

    std::string fileName = FirstFreeFileName("profile");
    std::ofstream result(fileName);
    if (!result.is_open()) {
        std::wstring msg = L"Не удалось открыть файл для записи: " + Utf8ToString(fileName);
        MessageBoxW(hWnd, msg.c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }

    WriteRunHeader(result, schemeName, p, t_lastStep);
    result << "x,T\n";
    for (size_t i = 0; i < g_pieces.size(); ++i) {
        result << p.deltaX * i << ',' << g_pieces[i] << '\n';
    }
    result.close();

    ReportSaved(hWnd, fileName);
}

// Сохраняет историю снапшотов T(x,t) в historyN.csv
// (широкий формат: строка — момент времени, столбцы — узлы сетки)
static void SaveHistory(HWND hWnd, const std::string& schemeName, int t_lastStep) {
    if (g_snapshots.empty() || g_snapshotTimes.empty() ||
        g_snapshots.size() != g_snapshotTimes.size()) {
        MessageBoxW(hWnd, L"Нет истории расчёта для сохранения.",
            L"Ошибка", MB_OK | MB_ICONWARNING);
        return;
    }

    RunParams p;
    if (!ReadRunParams(hWnd, p)) return;

    std::string fileName = FirstFreeFileName("history");
    std::ofstream result(fileName);
    if (!result.is_open()) {
        std::wstring msg = L"Не удалось открыть файл для записи: " + Utf8ToString(fileName);
        MessageBoxW(hWnd, msg.c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }

    WriteRunHeader(result, schemeName, p, t_lastStep);
    result << "# snapshots=" << g_snapshots.size() << '\n';
    result << "# time_units=steps\n";

    result << "t";
    for (size_t i = 0; i < g_snapshots[0].size(); ++i) {
        result << ",x" << i;
    }
    result << '\n';

    for (size_t s = 0; s < g_snapshots.size(); ++s) {
        result << g_snapshotTimes[s];
        for (double v : g_snapshots[s]) {
            result << ',' << v;
        }
        result << '\n';
    }
    result.close();

    ReportSaved(hWnd, fileName);
}

static void PaintBars(HWND hWnd, HDC hdc)
{
    if (!g_hasResult) return;

    // Выбираем источник строк: снапшоты, иначе — финальный срез (одна строка)
    const std::vector<std::vector<double>>* rows = nullptr;
    std::vector<std::vector<double>> fallback;
    if (!g_snapshots.empty()) {
        rows = &g_snapshots;
    }
    else if (!g_pieces.empty()) {
        fallback.push_back(g_pieces);
        rows = &fallback;
    }
    else {
        return;
    }

    double temperatureStart = 0.0, temperatureEnd = 0.0;
    if (!GetDbl(hEditTStart, temperatureStart) || !GetDbl(hEditTEnd, temperatureEnd))
        return;
    double denom = temperatureEnd - temperatureStart;

    RECT area = { DRAW_X, DRAW_Y, DRAW_X + DRAW_W, DRAW_Y + DRAW_H };
    HBRUSH hWhite = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(hdc, &area, hWhite);
    DeleteObject(hWhite);

    int numRows = (int)rows->size();       // число снапшотов (время)
    int numCols = (int)(*rows)[0].size();  // число узлов (пространство)
    if (numRows == 0 || numCols == 0) return;

    double cellW = (double)DRAW_W / numCols;
    double cellH = (double)DRAW_H / numRows;

    // Кэш кисти: пересоздаём только при смене цвета
    COLORREF lastColor = 0xFFFFFFFF;
    HBRUSH lastBrush = nullptr;

    for (int s = 0; s < numRows; ++s) {
        // t = 0 (snapshot 0) внизу, растёт вверх
        int top = DRAW_Y + DRAW_H - (int)(cellH * (s + 1));
        int bottom = DRAW_Y + DRAW_H - (int)(cellH * s);

        const auto& snap = (*rows)[s];
        for (int col = 0; col < numCols; ++col) {
            double v = (denom != 0.0) ? (snap[col] - temperatureStart) / denom : 0.0;
            int r, g, b;
            TemperatureToRGB(v, r, g, b);
            COLORREF color = RGB(r, g, b);

            RECT rc;
            rc.left = DRAW_X + (int)(cellW * col);
            rc.right = DRAW_X + (int)(cellW * (col + 1));
            rc.top = top;
            rc.bottom = bottom;

            if (color != lastColor) {
                if (lastBrush) DeleteObject(lastBrush);
                lastBrush = CreateSolidBrush(color);
                lastColor = color;
            }
            FillRect(hdc, &rc, lastBrush);
        }
    }
    if (lastBrush) DeleteObject(lastBrush);

    FrameRect(hdc, &area, (HBRUSH)GetStockObject(BLACK_BRUSH));
}

static void PaintGraph(HWND hWnd, HDC hdc, double x_coord)
{
    if (!g_hasResult || g_snapshots.empty()) return;
    if (g_snapshots.size() != g_snapshotTimes.size()) return;

    // ── Параметры задачи ─────────────────────────────────────────────
    double temperatureStart, temperatureEnd, length;
    int n;
    if (!GetDbl(hEditTStart, temperatureStart) ||
        !GetDbl(hEditTEnd, temperatureEnd) ||
        !GetDbl(hEditLength, length) ||
        !GetInt(hEditN, n) || n < 1 || length <= 0.0)
        return;

    const int numPoints = (int)g_snapshots[0].size();
    const int intervals = numPoints - 1;
    const double deltaX = length / intervals;

    // ── Индексы сетки для x_coord ─────────────────────────────────────
    double xi = x_coord / deltaX;
    if (xi < 0.0)        xi = 0.0;
    if (xi > intervals)  xi = intervals;

    int    i0 = (int)std::floor(xi);
    int    i1 = (std::min)(i0 + 1, intervals);
    double f = xi - i0;                  // f=0.5 → ровно середина
    if (i0 == i1) f = 0.0;

    // ── Извлекаем T(t) ───────────────────────────────────────────────
    const int numSnap = (int)g_snapshots.size();
    std::vector<double> temps(numSnap);
    for (int s = 0; s < numSnap; ++s) {
        const auto& snap = g_snapshots[s];
        temps[s] = (1.0 - f) * snap[i0] + f * snap[i1];   // среднее / интерполяция
    }

    // ── Диапазоны осей ───────────────────────────────────────────────
    double Tmin = (std::min)(temperatureStart, temperatureEnd);
    double Tmax = (std::max)(temperatureStart, temperatureEnd);
    if (Tmax - Tmin < 1e-12) Tmax = Tmin + 1.0;

    double tMin = (double)g_snapshotTimes.front();
    double tMax = (double)g_snapshotTimes.back();
    if (tMax - tMin < 1e-12) tMax = tMin + 1.0;

    // 5% отступа по краям, чтобы точки не «прилипали» к рамке
    const double TPad = (Tmax - Tmin) * 0.05;
    const double tPad = (tMax - tMin) * 0.05;
    Tmin -= TPad; Tmax += TPad;
    tMin -= tPad; tMax += tPad;

    // ── Очистка области ──────────────────────────────────────────────
    RECT area = { DRAW_X, DRAW_Y, DRAW_X + DRAW_W, DRAW_Y + DRAW_H };
    HBRUSH hWhite = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(hdc, &area, hWhite);
    DeleteObject(hWhite);

    // ── Отображение координат → пиксели ──────────────────────────────
    auto toPx = [&](double t) {
        return DRAW_X + (int)((t - tMin) / (tMax - tMin) * DRAW_W);
        };
    auto toPy = [&](double T) {
        return DRAW_Y + DRAW_H - (int)((T - Tmin) / (Tmax - Tmin) * DRAW_H);
        };

    // ── Сетка ────────────────────────────────────────────────────────
    HPEN hGrid = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
    HPEN hOld = (HPEN)SelectObject(hdc, hGrid);

    for (int k = 0; k <= 4; ++k) {                  // вертикальные линии = время
        int px = toPx(tMin + (tMax - tMin) * k / 4.0);
        MoveToEx(hdc, px, DRAW_Y, nullptr);
        LineTo(hdc, px, DRAW_Y + DRAW_H);
    }
    for (int k = 0; k <= 4; ++k) {                  // горизонтальные линии = температура
        int py = toPy(Tmin + (Tmax - Tmin) * k / 4.0);
        MoveToEx(hdc, DRAW_X, py, nullptr);
        LineTo(hdc, DRAW_X + DRAW_W, py);
    }

    // ── Кривая T(t): по X — время, по Y — температура ────────────────
    HPEN hCurve = CreatePen(PS_SOLID, 2, RGB(0, 0, 200));
    SelectObject(hdc, hCurve);
    for (int s = 0; s < numSnap; ++s) {
        int px = toPx((double)g_snapshotTimes[s]);   // было: toPx(temps[s])
        int py = toPy(temps[s]);                     // было: toPy(snapshotTimes[s])
        if (s == 0) MoveToEx(hdc, px, py, nullptr);
        else        LineTo(hdc, px, py);
    }

    // Маркеры
    for (int s = 0; s < numSnap; ++s) {
        int px = toPx((double)g_snapshotTimes[s]);
        int py = toPy(temps[s]);
        Rectangle(hdc, px - 2, py - 2, px + 3, py + 3);
    }

    SelectObject(hdc, hOld);
    DeleteObject(hCurve);
    DeleteObject(hGrid);

    // ── Подписи осей (тоже меняются местами) ─────────────────────────
    wchar_t buf[128];

    // Снизу — подписи ВРЕМЕНИ (ось X)
    swprintf_s(buf, L"%f", g_snapshotTimes.front());
    TextOutW(hdc, DRAW_X + 2, DRAW_Y + DRAW_H + 4, buf, (int)wcslen(buf));
    swprintf_s(buf, L"%f", g_snapshotTimes.back());
    int tw = (int)wcslen(buf) * 8;
    TextOutW(hdc, DRAW_X + DRAW_W - tw, DRAW_Y + DRAW_H + 4, buf, (int)wcslen(buf));

    // Слева — подписи ТЕМПЕРАТУРЫ (ось Y)
    // Верхняя подпись (Tmax)
    swprintf_s(buf, L"%.1f", Tmax - TPad);
    TextOutW(hdc, DRAW_X - 35, DRAW_Y + 2, buf, (int)wcslen(buf));

    // Нижняя подпись (Tmin) — сдвинем чуть выше, чтобы не обрезалась
    swprintf_s(buf, L"%.1f", Tmin + TPad);
    TextOutW(hdc, DRAW_X - 35, DRAW_Y + DRAW_H - 16, buf, (int)wcslen(buf));

    // Заголовок
    SetBkMode(hdc, OPAQUE);
    SetBkColor(hdc, RGB(255, 255, 255)); // Белый фон под текстом
    swprintf_s(buf, L"T(t), x = %.3f м", x_coord);
    TextOutW(hdc, DRAW_X + 10, DRAW_Y + 10, buf, (int)wcslen(buf));
    SetBkMode(hdc, TRANSPARENT); // Вернуть прозрачный фон для остальных надписей

    FrameRect(hdc, &area, (HBRUSH)GetStockObject(BLACK_BRUSH));
}


LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        int wmEvent = HIWORD(wParam);

        if (wmId == IDC_BTN_START && wmEvent == BN_CLICKED) {
            DoCalculation(hWnd);
            return 0;
        }

        if (wmId == IDC_EDIT_N && wmEvent == EN_CHANGE) {
            UpdateDeltaXLabel();
            return 0;
        }

        if (wmId == IDC_EDIT_LENGHT && wmEvent == EN_CHANGE) {
            UpdateDeltaXLabel();
            return 0;
        }

        if (wmId == IDC_BTN_DRAW && wmEvent == BN_CLICKED) {
            whichDraw = 1;
            InvalidateRect(hWnd, nullptr, TRUE);
            return 0;
        }

        if (wmId == IDC_BTN_DRAW_COORD && wmEvent == BN_CLICKED) {
            whichDraw = 2;
            InvalidateRect(hWnd, nullptr, TRUE);
            return 0;
        }

        if (wmId == IDC_BTN_SAVE_META && wmEvent == BN_CLICKED) {
            SaveProfile(hWnd,
                IsDlgButtonChecked(hWnd, IDC_CHK_JACOBI) == BST_CHECKED ? "explicit" : "implicit",
                g_lastSteps);
            return 0;
        }

        if (wmId == IDC_BTN_SAVE_HIST && wmEvent == BN_CLICKED) {
            SaveHistory(hWnd,
                IsDlgButtonChecked(hWnd, IDC_CHK_JACOBI) == BST_CHECKED ? "explicit" : "implicit",
                g_lastSteps);
            return 0;
        }

        switch (wmId) {
        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;
        case IDM_EXIT:
            DestroyWindow(hWnd);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        double xCoord;
        GetDbl(hEditXCoord, xCoord);

        switch (whichDraw)
        {
        case 1:
        {
            PaintBars(hWnd, hdc);
        }
        break;
        case 2:
        {
            double xCoord;
            GetDbl(hEditXCoord, xCoord);
            PaintGraph(hWnd, hdc, xCoord);
        }
        break;
        default:
        {

        }
        break;
        }
        
        EndPaint(hWnd, &ps);
    }
    break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}