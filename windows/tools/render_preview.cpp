// 离屏渲染预览：直接调 CatRenderer::draw 输出一张 PNG，不经过窗口。
// 用途：调骨架参数时快速看效果，不受窗口位置/DPI/多屏影响。
// 用法: render_preview.exe <out.png> [skin.kurocat] [w] [h] [idle|keys|mouse|sleep|lift|pet|demo]

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef WINVER
#define WINVER 0x0601
#endif
#define NOMINMAX
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <algorithm>
using std::min;
using std::max;
#include <objidl.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <cstdio>

#pragma comment(lib, "gdiplus.lib")

#include "../../windows/src/CatPhysics.hpp"
#include "../../windows/src/CatRenderer.hpp"
#include "../../shared/SkinSpec.hpp"

using namespace Gdiplus;

static int GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0, size = 0;
    GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    std::vector<BYTE> buf(size);
    ImageCodecInfo* codecs = (ImageCodecInfo*)buf.data();
    GetImageEncoders(num, size, codecs);
    for (UINT i = 0; i < num; ++i)
        if (wcscmp(codecs[i].MimeType, format) == 0) { *pClsid = codecs[i].Clsid; return (int)i; }
    return -1;
}

static std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

static int render(int argc, wchar_t** argv) {

    std::wstring out = argc > 1 ? argv[1] : L"preview.png";
    std::wstring skinPath = argc > 2 ? argv[2] : L"";
    int W = argc > 3 ? _wtoi(argv[3]) : 360;
    int H = argc > 4 ? _wtoi(argv[4]) : 320;

    // 皮肤：有文件就读，否则内置黑猫
    SkinSpec skin;
    bool haveSkin = false;
    if (!skinPath.empty()) {
        FILE* f = _wfopen(skinPath.c_str(), L"rb");
        if (f) {
            fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
            std::string bytes(sz, 0);
            fread(&bytes[0], 1, sz, f);
            fclose(f);
            std::string err;
            if (SkinSpec::parse(bytes, skin, err)) haveSkin = true;
            else wprintf(L"skin parse error: %hs\n", err.c_str());
        } else {
            wprintf(L"cannot open skin file\n");
        }
    }
    if (!haveSkin && !skinPath.empty()) return 1;
    if (!haveSkin) skin = builtInSkin(CatCoatTheme::ClassicBlack);

    CatSettings settings;
    settings.scale = 1.0f;
    settings.whiteOutline = true;

    CatPhysics physics;
    if (skin.shape.build==SkinBuild::Capybara) {
        physics.leftPaw=Spring2D(CatPhysics::LuluLeftRest);
        physics.rightPaw=Spring2D(CatPhysics::LuluRightRest);
    }
    const std::wstring pose = argc > 5 ? argv[5] : L"idle";
    if (pose == L"keys") {
        physics.leftPawTyping = physics.rightPawTyping = true;
        physics.leftPaw = Spring2D(KeyboardLayout::canvasPointForKey(PhysicalKey::O));
        physics.rightPaw = Spring2D(KeyboardLayout::canvasPointForKey(PhysicalKey::A));
        physics.eyeGaze.y.value = .9f;
        physics.headOffsetY.value = 3.5f;
        physics.keyGlow[PhysicalKey::A] = physics.keyGlow[PhysicalKey::O] = 1.f;
    } else if (pose == L"mouse") {
        physics.leftPawOnMouse = true;
        physics.leftPaw = Spring2D({CatPhysics::MouseBaseCenter.x+2,CatPhysics::MouseBaseCenter.y-3});
        physics.eyeGaze.x.value = physics.headYaw.value = -.90f;
        physics.bodyShiftX.value = -14.f;
        physics.rightPaw = Spring2D({CatPhysics::LuluRightRest.x-14.f*.66f,CatPhysics::LuluRightRest.y});
    } else if (pose == L"sleep") {
        physics.sleepiness = 1.f;
    } else if (pose == L"lift") {
        physics.scruffDrag.value = 1.f;
        physics.scruffSwing.value = .6f;
        physics.musicIntensity = 1.f;
        physics.musicPhase = 2.1f;
    } else if (pose == L"pet") {
        physics.petHeadIntensity = 1.f;
    }

    int w = W * 2, h = H * 2;   // 2x 超采样
    Bitmap bmp(w, h, PixelFormat32bppPARGB);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.Clear(Color(0, 0, 0, 0));
    g.ScaleTransform((float)w / CatPhysics::CanvasWidth, (float)h / CatPhysics::CanvasHeight);

    static const KeyboardSkinSpec kb = KeyboardSkinSpec::builtInTheme(0);
    CLSID png;
    if (GetEncoderClsid(L"image/png", &png) < 0) { wprintf(L"no png encoder\n"); return 1; }
    if (pose == L"demo") {
        // Use the same key dispatch, springs and draw path as the app, with a local
        // input state. No hooks or OS key injection are used by this preview.
        InputEngine input;
        settings.tabletMode=2;
        input.lastKeyActivityTime=nowSeconds();
        const PhysicalKey keys[]={PhysicalKey::L,PhysicalKey::U,PhysicalKey::L,PhysicalKey::U,
            PhysicalKey::Space,PhysicalKey::F,PhysicalKey::J,PhysicalKey::A,PhysicalKey::O,
            PhysicalKey::S,PhysicalKey::K,PhysicalKey::E,PhysicalKey::I,PhysicalKey::W,PhysicalKey::P};
        const int starts[]={30,45,60,75,90,111,120,129,138,147,156,165,174,183,192};
        const double start=nowSeconds();
        bool left=false,right=false,mouse=false,rest=false;
        for (int f=0;f<360;f++) {
            double lag=start+f/60.-nowSeconds();
            if (lag>0) Sleep((DWORD)(1000*lag));
            GetCursorPos(&input.lastCursorPos);
            input.activeKeys.clear();
            input.pressedOrder.clear();
            for(int i=0;i<15;++i) {
                if(f>=starts[i] && f<starts[i]+9) {
                    input.activeKeys.insert(keys[i]);
                    input.pressedOrder.push_back(keys[i]);
                    input.lastKeyActivityTime=nowSeconds();
                    if(f==starts[i]) physics.triggerKeyDown(keys[i],settings,false,&input.activeKeys);
                }
            }
            bool moving=f>=232 && f<312;
            input.lastMouseMoveTime=moving?nowSeconds():nowSeconds()-10;
            float t=(f-232)*.055f;
            input.mouseVelocity={moving?460.f*std::cos(t):0.f,moving?-200.f*std::sin(t):0.f};
            if(f==268||f==277) {
                input.leftMouseDown=f==268;
                physics.triggerMouseClick(0,input.leftMouseDown,settings);
            }
            LONG x=input.lastCursorPos.x-184-(moving?(LONG)(210*std::cos(t)):0);
            LONG y=input.lastCursorPos.y-124+(moving?(LONG)(170*std::sin(t)):0);
            physics.step(1.f/60.f,{x,y,x+360,y+320},input,settings,
                         false,false,false,false,skin.shape.build==SkinBuild::Capybara);
            left |= physics.leftPawTyping && physics.leftPaw.y.value>248;
            right |= physics.rightPawTyping && physics.rightPaw.y.value>248;
            mouse |= physics.leftPawOnMouse && physics.leftPaw.x.value<95;
            rest |= f>352 && std::abs(physics.leftPaw.x.value-CatPhysics::LuluLeftRest.x)<1 &&
                   std::abs(physics.rightPaw.x.value-CatPhysics::LuluRightRest.x)<1;
            if (f%2==1) continue;
            g.Clear(Color(255,245,244,239));
            CatRenderer::draw(g,physics,settings,skin,kb);
            g.Flush(FlushIntentionSync);
            wchar_t file[1024];
            swprintf_s(file,L"%ls%03d.png",out.c_str(),f/2);
            if (bmp.Save(file,&png,nullptr)!=Ok) return 2;
        }
        wprintf(L"left=%d right=%d mouse=%d rest=%d\n",left,right,mouse,rest);
        return left&&right&&mouse&&rest?0:3;
    }
    CatRenderer::draw(g, physics, settings, skin, kb);
    g.Flush(FlushIntentionSync);
    Status st = bmp.Save(out.c_str(), &png, nullptr);
    wprintf(L"saved %s size=%dx%d status=%d skin=%ls\n", out.c_str(), w, h, (int)st,
            haveSkin ? widen(skin.name).c_str() : L"(builtin black)");

    return st==Ok?0:1;
}

int wmain(int argc, wchar_t** argv) {
    GdiplusStartupInput input;
    ULONG_PTR token;
    if (GdiplusStartup(&token, &input, nullptr) != Ok) return 1;
    int rc = render(argc,argv);
    CatRenderer::cleanupGdiplusCaches();
    GdiplusShutdown(token);
    return rc;
}
