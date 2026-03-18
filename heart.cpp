#include <windows.h>
#include <math.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cstring>

int screenW, screenH;
void* bufferMemory;

const int palette[4] = {
    0xff0000, 
    0xff77fc, 
    0xff77ae, 
    0xff1775  
};

struct SparkPoint {
    float baseX, baseY;
    float n1, n2;
    int color;
};

std::vector<SparkPoint> spikes;

float randomFloat(float min, float max) {
    return min + (max - min) * (rand() / (float)RAND_MAX);
}

void initParticles() {
    for (int i = 0; i < 35000; ++i) { 
        float t = randomFloat(0, 2 * 3.14159265f);        
        float x = 16.0f * pow(sin(t), 3);
        float y = 13.0f * cos(t) - 5.0f * cos(2 * t) - 2.0f * cos(3 * t) - cos(4 * t);        
        x /= 16.0f;
        y /= 16.0f;           
        float dist = randomFloat(0, 1);
        float fatness = 0.10f * dist * dist; 
        float angle = randomFloat(0, 2 * 3.14159265f);
        x += cos(angle) * fatness;
        y += sin(angle) * fatness;

        SparkPoint p;
        p.baseX = x;
        p.baseY = y;
        p.color = palette[rand() % 4];         
        p.n1 = sin(x * 10.0f) * cos(y * 10.0f) * 0.5f + 1.5f;         
        p.n2 = (randomFloat(-1.0f, 1.0f) + randomFloat(-1.0f, 1.0f) + randomFloat(-1.0f, 1.0f)) / 3.0f + 1.0f; 
        
        spikes.push_back(p);
    }
}

inline void drawPoint(int x, int y, int color) {
    if (x >= 0 && x < screenW && y >= 0 && y < screenH) {
        unsigned int* pixel = (unsigned int*)bufferMemory + y * screenW + x;
        unsigned int bg = *pixel;
        
        int r1 = (color >> 16) & 0xFF;
        int g1 = (color >> 8) & 0xFF;
        int b1 = color & 0xFF;
        
        r1 = (int)(r1 * 0.82f);
        g1 = (int)(g1 * 0.82f);
        b1 = (int)(b1 * 0.82f);

        int r2 = (bg >> 16) & 0xFF;
        int g2 = (bg >> 8) & 0xFF;
        int b2 = bg & 0xFF;
        
        r2 += r1; if (r2 > 255) r2 = 255;
        g2 += g1; if (g2 > 255) g2 = 255;
        b2 += b1; if (b2 > 255) b2 = 255;
        
        *pixel = (r2 << 16) | (g2 << 8) | b2;
    }
}

void drawRect(int px, int py, int color, int size) {
    for (int i = 0; i < size; ++i) {
        for (int j = 0; j < size; ++j) {
            drawPoint(px + j, py + i, color);
        }
    }
}

void updateAndRender(float time) {
    memset(bufferMemory, 0, screenW * screenH * 4);     
    float t_cycle = fmod(time, 1.5f);
    float beat_a = 0.0f;
    if (t_cycle < 0.3f) {
        beat_a = 0.0f;
    } else if (t_cycle < 0.9f) {
        float p = (t_cycle - 0.3f) / 0.6f;
        beat_a = 0.5f * (p * p); 
    } else {
        float p = (t_cycle - 0.9f) / 0.6f;
        float inv = 1.0f - p;
        beat_a = 0.5f * (inv * inv * inv); 
    }

    float scale = screenH / 5.0f; 
    int cx = screenW / 2;
    int cy = screenH / 2 + (int)(scale * 0.18f); 

    for (size_t i = 0; i < spikes.size(); ++i) {
        SparkPoint& p = spikes[i];        
        float scale1 = 1.01f + p.n2 * 0.15f * beat_a; 
        float oneX = p.baseX * scale1;
        float oneY = p.baseY * scale1;
        
        float scale2 = 1.0f + p.n2 * (beat_a + 0.3f) - beat_a * 1.2f;
        float twoX = p.baseX * scale2;
        float twoY = p.baseY * scale2;
        
        int px1 = cx + (int)(oneX * scale);
        int py1 = cy - (int)(oneY * scale); 
        
        int px2 = cx + (int)(twoX * scale);
        int py2 = cy - (int)(twoY * scale);

        drawPoint(px1, py1, p.color);       
        drawPoint(px2, py2, p.color);
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_KEYDOWN) {
        if (wParam == 'Q' || wParam == 'q' || wParam == VK_ESCAPE) {
            PostQuitMessage(0);
            return 0;
        }
    } else if (uMsg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR cmdLine, int nCmdShow) {
    srand((unsigned int)time(NULL));
    
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "HeartWindow";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClass(&wc);

    screenW = GetSystemMetrics(SM_CXSCREEN);
    screenH = GetSystemMetrics(SM_CYSCREEN);

    HWND hwnd = CreateWindowEx(
        WS_EX_TOPMOST,
        wc.lpszClassName,
        "",
        WS_POPUP | WS_VISIBLE, 
        0, 0, screenW, screenH,
        NULL, NULL, hInstance, NULL
    );

    HDC hdc = GetDC(hwnd);
    
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
    bmi.bmiHeader.biWidth = screenW;
    bmi.bmiHeader.biHeight = -screenH; 
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC hdcMem = CreateCompatibleDC(hdc);
    HBITMAP hBitmap = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bufferMemory, NULL, 0);
    SelectObject(hdcMem, hBitmap);

    initParticles();
    ShowCursor(FALSE); 

    MSG msg;
    bool running = true;
    DWORD startTime = GetTickCount();

    while (running) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running = false;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        float t = (GetTickCount() - startTime) / 1000.0f;
        updateAndRender(t);
        
        BitBlt(hdc, 0, 0, screenW, screenH, hdcMem, 0, 0, SRCCOPY);
        Sleep(16); 
    }
    
    ShowCursor(TRUE);
    return 0;
}