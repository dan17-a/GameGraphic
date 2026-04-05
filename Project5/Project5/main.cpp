#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <vector>

#pragma comment(linker, "/entry:WinMainCRTStartup /subsystem:windows")

// ===================== 글로벌 =====================
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
IDXGISwapChain* g_swapChain = nullptr;
ID3D11RenderTargetView* g_rtv = nullptr;

ID3D11VertexShader* g_vs = nullptr;
ID3D11PixelShader* g_ps = nullptr;
ID3D11InputLayout* g_layout = nullptr;
ID3D11Buffer* g_vb = nullptr;

bool g_fullscreen = false;
HWND g_hwnd;

// ===================== 구조 =====================
struct Vertex {
    float x, y, z;
    float r, g, b, a;
};

struct GameObject;

struct Component {
    GameObject* owner = nullptr;
    virtual void Update(float dt) {}
    virtual void Render() {}
};

struct GameObject {
    float x = 0, y = 0;
    std::vector<Component*> comps;

    void Add(Component* c) {
        c->owner = this;
        comps.push_back(c);
    }

    void Update(float dt) {
        for (auto c : comps) c->Update(dt);
    }

    void Render() {
        for (auto c : comps) c->Render();
    }
};

// ===================== Input =====================
struct InputComponent : Component {
    bool arrow;
    float speed = 1.0f;

    InputComponent(bool a) : arrow(a) {}

    void Update(float dt) override {
        float m = speed * dt;

        if (arrow) {
            if (GetAsyncKeyState(VK_LEFT) & 0x8000) owner->x -= m;
            if (GetAsyncKeyState(VK_RIGHT) & 0x8000) owner->x += m;
            if (GetAsyncKeyState(VK_UP) & 0x8000) owner->y += m;
            if (GetAsyncKeyState(VK_DOWN) & 0x8000) owner->y -= m;
        }
        else {
            if (GetAsyncKeyState('A') & 0x8000) owner->x -= m;
            if (GetAsyncKeyState('D') & 0x8000) owner->x += m;
            if (GetAsyncKeyState('W') & 0x8000) owner->y += m;
            if (GetAsyncKeyState('S') & 0x8000) owner->y -= m;
        }

        // 🔥 화면 밖 방지
        if (owner->x > 0.9f) owner->x = 0.9f;
        if (owner->x < -0.9f) owner->x = -0.9f;
        if (owner->y > 0.9f) owner->y = 0.9f;
        if (owner->y < -0.9f) owner->y = -0.9f;
    }
};

// ===================== Renderer =====================
struct Renderer : Component {
    float offsetX[3];
    float offsetY[3];
    float r, g, b;

    Renderer(float* ox, float* oy, float cr, float cg, float cb) {
        for (int i = 0; i < 3; i++) {
            offsetX[i] = ox[i];
            offsetY[i] = oy[i];
        }
        r = cr; g = cg; b = cb;
    }

    void Render() override {
        Vertex v[3];

        for (int i = 0; i < 3; i++) {
            v[i].x = owner->x + offsetX[i];
            v[i].y = owner->y + offsetY[i];
            v[i].z = 0;
            v[i].r = r;
            v[i].g = g;
            v[i].b = b;
            v[i].a = 1;
        }

        g_context->UpdateSubresource(g_vb, 0, nullptr, v, 0, 0);
        g_context->Draw(3, 0);
    }
};

// ===================== 셰이더 =====================
const char* shader = R"(
struct VS_IN { float3 pos : POSITION; float4 col : COLOR; };
struct PS_IN { float4 pos : SV_POSITION; float4 col : COLOR; };

PS_IN VS(VS_IN i){
    PS_IN o;
    o.pos = float4(i.pos,1);
    o.col = i.col;
    return o;
}
float4 PS(PS_IN i) : SV_Target { return i.col; }
)";

// ===================== WinProc =====================
LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_DESTROY) PostQuitMessage(0);
    return DefWindowProc(h, m, w, l);
}

// ===================== DX Init =====================
void InitDX() {
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = g_hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;

    D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &g_swapChain, &g_device, nullptr, &g_context);

    ID3D11Texture2D* bb;
    g_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
    g_device->CreateRenderTargetView(bb, nullptr, &g_rtv);
    bb->Release();

    ID3DBlob* vsb, * psb;
    D3DCompile(shader, strlen(shader), 0, 0, 0, "VS", "vs_4_0", 0, 0, &vsb, 0);
    D3DCompile(shader, strlen(shader), 0, 0, 0, "PS", "ps_4_0", 0, 0, &psb, 0);

    g_device->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), 0, &g_vs);
    g_device->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), 0, &g_ps);

    D3D11_INPUT_ELEMENT_DESC ied[] = {
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0}
    };

    g_device->CreateInputLayout(ied, 2, vsb->GetBufferPointer(), vsb->GetBufferSize(), &g_layout);

    vsb->Release(); psb->Release();

    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = sizeof(Vertex) * 3;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    g_device->CreateBuffer(&bd, nullptr, &g_vb);
}

// ===================== WinMain =====================
int WINAPI WinMain(HINSTANCE h, HINSTANCE, LPSTR, int n) {

    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = h;
    wc.lpszClassName = L"DX";

    RegisterClass(&wc);

    g_hwnd = CreateWindow(wc.lpszClassName, L"DX11",
        WS_OVERLAPPEDWINDOW, 100, 100, 800, 600,
        0, 0, h, 0);

    ShowWindow(g_hwnd, n);

    InitDX();

    // 삼각형
    float ox[3] = { 0, 0.1f, -0.1f };
    float oy[3] = { 0.1f, -0.1f, -0.1f };

    GameObject p1, p2;
    p1.x = -0.5f;
    p2.x = 0.5f;

    p1.Add(new InputComponent(true));
    p2.Add(new InputComponent(false));

    p1.Add(new Renderer(ox, oy, 1, 0, 0));
    p2.Add(new Renderer(ox, oy, 0, 1, 1));

    LARGE_INTEGER freq, prev, curr;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);

    MSG msg = {};
    while (msg.message != WM_QUIT) {

        if (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else {
            QueryPerformanceCounter(&curr);
            float dt = (float)(curr.QuadPart - prev.QuadPart) / freq.QuadPart;
            prev = curr;

            if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) break;

            // F 토글
            if (GetAsyncKeyState('F') & 0x0001) {
                g_fullscreen = !g_fullscreen;
                g_swapChain->SetFullscreenState(g_fullscreen, nullptr);
            }

            p1.Update(dt);
            p2.Update(dt);

            float c[4] = { 0,0,0,1 };
            g_context->ClearRenderTargetView(g_rtv, c);
            g_context->OMSetRenderTargets(1, &g_rtv, 0);

            D3D11_VIEWPORT vp = { 0,0,800,600,0,1 };
            g_context->RSSetViewports(1, &vp);

            UINT s = sizeof(Vertex);
            UINT o = 0;
            g_context->IASetVertexBuffers(0, 1, &g_vb, &s, &o);
            g_context->IASetInputLayout(g_layout);
            g_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            g_context->VSSetShader(g_vs, 0, 0);
            g_context->PSSetShader(g_ps, 0, 0);

            p1.Render();
            p2.Render();

            g_swapChain->Present(1, 0);
        }
    }

    return 0;
}