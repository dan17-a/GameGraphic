#pragma comment(linker, "/entry:WinMainCRTStartup /subsystem:console")

#include <windows.h>

#define WIDTH 800
#define HEIGHT 600

float x = 400;
float y = 300;
float speed = 5;

bool keyA = false, keyS = false, keyD = false, keyW = false;

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_KEYDOWN:
        if (wParam == 'A' || wParam == 'a') keyA = true;
        if (wParam == 'S' || wParam == 's') keyS = true;
        if (wParam == 'D' || wParam == 'd') keyD = true;
        if (wParam == 'W' || wParam == 'w') keyW = true;
        break;

    case WM_KEYUP:
        if (wParam == 'A' || wParam == 'a') keyA = false;
        if (wParam == 'S' || wParam == 's') keyS = false;
        if (wParam == 'D' || wParam == 'd') keyD = false;
        if (wParam == 'W' || wParam == 'w') keyW = false;
        break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        // 🔥 잔상 제거
        FillRect(hdc, &ps.rcPaint, (HBRUSH)(COLOR_WINDOW + 1));

        float size = 50.0f;

        POINT t1[3];
        POINT t2[3];

        // ▲ 정삼각형
        t1[0] = { (LONG)x, (LONG)(y - size) };
        t1[1] = { (LONG)(x - size * 0.866f), (LONG)(y + size / 2) };
        t1[2] = { (LONG)(x + size * 0.866f), (LONG)(y + size / 2) };

        // ▼ 역삼각형
        t2[0] = { (LONG)x, (LONG)(y + size) };
        t2[1] = { (LONG)(x - size * 0.866f), (LONG)(y - size / 2) };
        t2[2] = { (LONG)(x + size * 0.866f), (LONG)(y - size / 2) };

        SelectObject(hdc, GetStockObject(NULL_BRUSH));

        Polygon(hdc, t1, 3);
        Polygon(hdc, t2, 3);

        EndPaint(hWnd, &ps);
    }
    break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"Game";

    RegisterClass(&wc);

    HWND hWnd = CreateWindow(
        L"Game",
        L"Hexagram",
        WS_OVERLAPPEDWINDOW,
        100, 100,
        WIDTH, HEIGHT,
        NULL, NULL,
        hInstance,
        NULL
    );

    ShowWindow(hWnd, nCmdShow);

    MSG msg;

    // 🔥 게임 루프
    while (true)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                break;

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else
        {
            // 이동
            if (keyA) x -= speed;
            if (keyD) x += speed;
            if (keyS) y += speed;
            if (keyW) y -= speed;

            InvalidateRect(hWnd, NULL, TRUE);
            Sleep(16);
        }
    }

    return 0;
}