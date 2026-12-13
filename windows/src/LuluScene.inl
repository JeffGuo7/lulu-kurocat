// Included inside CatRenderer, so Lulu uses the same peripherals and effects as native pets.
// The existing 192x208 Lulu frames are embedded in the executable (see lulu/LICENSE.txt).
// Keep only the expression strip in premultiplied memory and close the decoder before releasing its stream.
static std::unique_ptr<Gdiplus::Bitmap>& luluArt() {
    using namespace Gdiplus;
    static auto strip = []() -> std::unique_ptr<Bitmap> {
        HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(201), MAKEINTRESOURCEW(10));
        if (!res) return {};
        DWORD n = SizeofResource(nullptr, res);
        const void* bytes = LockResource(LoadResource(nullptr, res));
        if (!bytes || !n) return {};
        IStream* stream = nullptr;
        if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &stream))) return {};
        std::unique_ptr<Bitmap> result;
        LARGE_INTEGER zero{};
        if (SUCCEEDED(stream->Write(bytes, n, nullptr)) && SUCCEEDED(stream->Seek(zero, STREAM_SEEK_SET, nullptr))) {
            Bitmap source(stream);
            if (source.GetWidth() >= 768 && source.GetHeight() >= 208)
                result.reset(source.Clone(0,0,768,208,PixelFormat32bppPARGB));
        }
        stream->Release();
        return result;
    }();
    return strip;
}

struct LuluPose {
    float x, y, angle, shoulderX, shoulderY, lift, doze;
};

static LuluPose luluPose(const CatPhysics& p) {
    const float lift = std::clamp(p.scruffDrag.value,0.f,1.f);
    const float nap = std::clamp(std::max(p.sleepiness, p.lieIntensity.value),0.f,1.f)*(1-lift);
    const float sway = p.scruffSwing.value*lift;
    const float lean = std::clamp(p.bodyShiftX.value,-15.f,15.f);
    const float breath = p.breathingOffset();
    const float nod = std::sin(p.musicPhase)*p.musicIntensity;
    const float tilt = std::clamp(p.headTilt.value,-.26f,.26f)*47.f;
    const float bob = std::clamp(p.headOffsetY.value,-11.f,11.f);
    return {
        184.f + lean + 6.f*p.headYaw.value - 8.f*sway,
        111.f + breath + bob + 2.8f*p.headPitch.value + nap*47.f - 7.f*lift + 2.1f*nod,
        tilt + 3.f*p.headYaw.value + 7.f*nap + 5.f*sway + 2.f*nod + p.dizzyIntensity.value*9.f*std::sin(p.dizzyPhase),
        184.f + lean*.74f + 8.f*sway,
        175.f + breath*.65f + nap*24.f - 9.f*lift + bob*.35f,
        lift, nap
    };
}

static CatHitZone luluHitTest(Pt pt, const CatPhysics& p) {
    auto a = luluPose(p);
    const float angle = a.angle * .017453293f;
    float dx = pt.x-a.x, dy = pt.y-a.y;
    float x = dx*std::cos(angle)+dy*std::sin(angle);
    float y = dy*std::cos(angle)-dx*std::sin(angle);
    if (std::hypot(x/73.f,(y+1.f)/58.f)<1 || std::hypot(x/21.f,(y+64.f)/17.f)<1)
        return CatHitZone::Head;
    if (std::hypot((pt.x-a.shoulderX)/67.f,(pt.y-201.f)/51.f)<1)
        return CatHitZone::Body;
    return CatHitZone::None;
}

// Rounded palm and short fingers. Blend the ellipsoids in depth so the thumb joins
// the palm without a dark outline. Bake once, then rotate the hand about the wrist.
static std::unique_ptr<Gdiplus::Bitmap>& luluHand() {
    using namespace Gdiplus;
    static auto bmp=[] {
        constexpr int size=128;
        auto b=std::make_unique<Bitmap>(size,size,PixelFormat32bppPARGB);
        auto height=[](float x,float y) {
            auto sphere=[&](float cx,float cy,float rx,float ry,float rz) {
                float dx=(x-cx)/rx,dy=(y-cy)/ry;
                return (1-dx*dx-dy*dy)*rz*rz;
            };
            float h=sphere(0,-2,12.25f,12,10);
            auto join=[&](float z,float k) {
                float u=std::max(0.f,1.f-std::fabs(h-z)/k);
                h=std::max(h,z)+k*u*u*.25f;
            };
            for(int j=-1;j<=1;j++) join(sphere(6.75f*j,j?5.f:6.6f,4.95f,6.7f,6.5f),27);
            join(sphere(9.8f,.8f,4.9f,6.2f,6.8f),30);
            return std::sqrt(std::max(0.f,h));
        };
        for(int i=0;i<size;i++) for(int j=0;j<size;j++){
            float x=(i+.5f)*.25f-16,y=(j+.5f)*.25f-16;
            float h=height(x,y);
            if(h<=0) continue;
            float nx=height(x-.5f,y)-height(x+.5f,y);
            float ny=height(x,y-.5f)-height(x,y+.5f);
            float light=std::clamp((1-.28f*nx-.5f*ny)/std::sqrt(1+nx*nx+ny*ny),0.f,1.f);
            float fade=std::clamp((y+13.f)/11.f,0.f,1.f);
            b->SetPixel(i,j,Color((BYTE)(255*fade),(BYTE)(238+17*light),
                                 (BYTE)(155+69*light),(BYTE)(51+59*light)));
        }
        return b;
    }();
    return bmp;
}

// Shade a bent arm across its width. The wrist follows the existing key/mouse spring,
// while the shoulder stays attached to the torso. The fingers turn towards the active key.
static void luluArm(Gdiplus::Graphics& g, Pt root, Pt hand, float side, float press, bool mouse) {
    using namespace Gdiplus;
    const auto state = g.Save();
    const float dx = hand.x-root.x, dy = hand.y-root.y;
    const float len = std::max(1.f, std::hypot(dx,dy));
    // Keep the upper arm alongside the ribs. The forearm pivots around
    // a rounded elbow, folding further inward over the centre keys.
    const float outward = side*dx;
    const float fold = std::clamp((65.f-len)/35.f,0.f,1.f);
    const float elbowX = root.x + side*(4.f + fold + .48f*std::max(0.f,outward)
                                       + .22f*std::min(0.f,outward));
    const float elbowY = root.y + .50f*dy + std::clamp(1.f-outward*.20f,-5.f,8.f);
    const float turn = -std::atan2(hand.x-elbowX,std::max(10.f,hand.y-elbowY))*57.29578f;
    auto stroke = [&](float x, float y, float radius, Color c) {
        Pen upper(c,2*radius+1.6f), lower(c,2*radius);
        upper.SetStartCap(LineCapRound);
        upper.SetEndCap(LineCapRound);
        lower.SetStartCap(LineCapRound);
        lower.SetEndCap(LineCapRound);
        const float ex=elbowX+x, ey=elbowY+y;
        g.DrawBezier(&upper,root.x+x,root.y+y,root.x+x+side*5.f,root.y+y+5.f,
                     ex-dx*.16f,ey-dy*.19f,ex,ey);
        g.DrawBezier(&lower,ex,ey,ex+dx*.16f,ey+dy*.19f,
                     hand.x+x+(elbowX-hand.x)*.20f,hand.y+y-6.f,hand.x+x,hand.y+y);
    };
    stroke(-side*1.2f,1.7f,10.f,Color(36,110,51,10));
    stroke(0,0,9.7f,Color(255,233,157,49));
    for (int j=0;j<14;++j) {
        float u = j/13.f, t = std::sqrt(u);
        stroke(-u*1.5f, -u*1.6f, 9.6f-7.4f*u,
               Color(255,(BYTE)(242+13*t),(BYTE)(169+56*t),(BYTE)(55+58*t)));
    }
    g.TranslateTransform(hand.x,hand.y);
    g.RotateTransform(std::clamp(turn*(mouse?.28f:.46f),-26.f,26.f));
    g.ScaleTransform(1.f+.07f*press,1.f-.13f*press);
    g.ScaleTransform(-side*.88f,.9f);
    g.DrawImage(luluHand().get(),RectF(-16,-15,32,32));
    g.Restore(state);
}

// Local coordinates here are in original sprite pixels. Draw the original smile or the
// open-mouth expression; the eyes are articulated separately so gaze never jumps frames.
static void luluFace(Gdiplus::Graphics& g, Gdiplus::Bitmap& art, const CatPhysics& p, const LuluPose& a) {
    using namespace Gdiplus;
    auto state = g.Save();
    g.ScaleTransform(1.2f,1.2f);
    g.TranslateTransform(-96.f,-69.f);
    const float close = std::max(p.effectiveEyeClosure(),a.doze);
    const bool happy = p.petHeadIntensity>.25f || p.yawnAmount>.2f || a.lift>.36f || p.petBodyIntensity>.45f;
    GraphicsPath cap;
    cap.AddLine(20.f,0.f,172.f,0.f);
    cap.AddLine(172.f,0.f,172.f,93.f);
    cap.AddBezier(172.f,93.f,141.f,128.f,51.f,128.f,20.f,93.f);
    cap.CloseFigure();
    g.SetClip(&cap,CombineModeIntersect);
    const bool blink=close>.32f;
    g.DrawImage(&art,RectF(0,0,192,132),blink?192.f:(happy?576.f:0.f),0.f,192.f,132.f,UnitPixel);
    if (blink && happy) {
        auto smile = g.Save();
        GraphicsPath mouth;
        mouth.AddEllipse(75.f,88.f,42.f,25.f);
        g.SetClip(&mouth,CombineModeIntersect);
        g.DrawImage(&art,RectF(74,87,44,27),650.f,87.f,44.f,27.f,UnitPixel);
        g.Restore(smile);
    }
    const Pt gaze=p.eyeGaze.point();
    for (float sign : {-1.f,1.f}) {
        const float x=96.f+sign*24.f;
        const float y=50.8f;
        auto eye=g.Save();
        g.TranslateTransform(x,y);
        if (close<.82f) {
            g.ScaleTransform(1.f,blink?1.f-.84f*close:1.f);
            GraphicsPath rim;
            rim.AddEllipse(-8.65f,-7.5f,17.3f,15.f);
            LinearGradientBrush white(PointF(0,-8),PointF(0,8),Color(255,220,216,202),Color(255,255,254,248));
            g.FillPath(&white,&rim);
            g.SetClip(&rim,CombineModeIntersect);
            const float gx=-sign*1.15f+3.3f*gaze.x, gy=.5f+2.35f*gaze.y;
            const float r=5.6f*std::clamp(p.pupilScale.value,.85f,1.21f);
            LinearGradientBrush iris(PointF(0,gy-r),PointF(0,gy+r),Color(255,23,20,38),Color(255,66,111,177));
            g.FillEllipse(&iris,gx-r,gy-r,2*r,2*r);
            g.FillEllipse(cachedBrush(Color(255,20,16,29)),gx-.74f*r,gy-.78f*r,1.48f*r,1.48f*r);
            g.FillEllipse(cachedBrush(Color(255,255,255,255)),gx+1.f,gy-4.1f,2.9f,2.9f);
            g.FillEllipse(cachedBrush(Color(210,217,247,255)),gx-3.1f,gy+.55f,1.2f,1.2f);
        }
        g.Restore(eye);
    }
    g.Restore(state);
}

static void drawLulu(Gdiplus::Graphics& g, const CatPhysics& p, const SkinSpec& skin,
                     const KeyboardSkinSpec& kb, const CatSettings& s) {
    using namespace Gdiplus;
    auto& art = luluArt();
    if (!art) return;
    const auto a=luluPose(p);
    const bool pad=skin.supportsGamepad() && p.holdsGamepad();
    const float seat=184.f+p.bodyShiftX.value;
    const float swing=a.lift*p.scruffSwing.value;
    const float travel=-9.f*a.lift;
    const auto body=g.Save();
    g.TranslateTransform(a.shoulderX,a.shoulderY);
    g.RotateTransform(p.bodyTilt.value*8.f);
    g.ScaleTransform(1.26f,(254.f+travel-a.shoulderY)/56.f);
    g.TranslateTransform(-96.f,-129.f);
    GraphicsPath torso;
    torso.AddBezier(68.f,107.f,46.f,124.f,37.f,155.f,55.f,185.f);
    torso.AddLine(55.f,185.f,137.f,185.f);
    torso.AddBezier(137.f,185.f,155.f,155.f,146.f,124.f,124.f,107.f);
    torso.CloseFigure();
    g.SetClip(&torso,CombineModeIntersect);
    g.DrawImage(art.get(),RectF(42,106,108,82),57.f,106.f,78.f,82.f,UnitPixel);
    // Round off the sides where the original arms used to cast a shadow.
    for (float side : {-1.f,1.f}) {
        LinearGradientBrush shading(PointF(96.f+side*26.f,0.f),PointF(96.f+side*52.f,0.f),
                                    Color(0,152,68,2),Color(74,152,68,2));
        g.FillRectangle(&shading, side<0?46.f:124.f,109.f,22.f,76.f);
    }
    g.Restore(body);

    const auto desk=g.Save();
    g.TranslateTransform(24.f*swing,travel);
    if (pad) {
        drawGamepad(g,seat,p,whiteOutlineEnabled());
        if(s.showKeyBadges) drawGamepadBadges(g,seat,p,s.flipHorizontal);
    } else {
        if (p.isTabletActive) {
            drawTablet(g,p,s.keyboardTheme,s.eyeTheme);
            if(!p.leftPawOnMouse) drawParkedStylus(g,s.keyboardTheme,s.eyeTheme);
        } else drawMouse(g,p,kb);
        drawKeyboard(g,p,kb,s.eyeTheme,s.showKeyLegends,s.showsKeyboardMarquee(),s.flipHorizontal,true);
    }
    g.Restore(desk);

    for (float side : {-1.f,1.f}) {
        const bool left=side<0;
        Pt wrist=left?p.leftPaw.point():p.rightPaw.point();
        const bool mouse=left&&p.leftPawOnMouse;
        const auto& spring=left?p.leftPaw:p.rightPaw;
        const float speed=std::hypot(spring.x.velocity,spring.y.velocity);
        const float reach=std::clamp(std::abs(wrist.x-184.f)/100.f,0.f,1.f);
        float press=mouse?std::max(p.mousePressLeft.value,p.mousePressRight.value):std::clamp((wrist.y-235.f)/16.f,0.f,1.f);
        // Lift during the flight between keys, settle onto the keycap on contact.
        if (pad) {
            const kuropad::Board board(p.gamepad,p.time,seat);
            auto pt=kuropad::paw(board,p.gamepad,left,left?p.gamepad.leftLift:p.gamepad.rightLift,seat,226.f);
            wrist={pt.x,pt.y};
        } else {
            const float extension=std::clamp((wrist.y-235.f)/11.f,0.f,1.f);
            // The simulator targets the contact point. Lulu's fingertip is about
            // 13 canvas pixels below the wrist, unlike the stock cat's round paw.
            wrist.y-=std::min(7.f,speed*.012f)+(mouse?3.f:8.f+5.5f*extension);
            wrist.x+=(184.f+side*27.f-wrist.x)*a.lift+24.f*swing;
            wrist.y+=(236.f-wrist.y)*a.lift+travel;
        }
        // Anchor at the side of the ribcage, below the chin even while nodding.
        const float stretch = std::clamp((wrist.y-226.f)/36.f,0.f,1.f);
        // Follow the wrist instead of toggling the shoulder when the mouse
        // becomes active. The outside reach starts low on the rounded flank.
        float across = left ? std::clamp((a.shoulderX-59.f-wrist.x)/31.f,0.f,1.f) : 0.f;
        across = across*across*(3.f-2.f*across)*(1.f-a.lift);
        Pt root{a.shoulderX+side*(48.f+reach*3.f+across*4.f),
                a.shoulderY+18.f+stretch*6.f+across*6.f-a.doze*6.f};
        g.FillEllipse(cachedBrush(Color(48,74,33,3)),wrist.x-13.f,wrist.y+5.f,27.f,10.f);
        luluArm(g,root,wrist,side,press,mouse);
        // Blend the upper arm into the flank instead of outlining a detached ball joint.
        GraphicsPath joint;
        joint.AddEllipse(root.x-side*6.f-17.f,root.y-20.f,34.f,33.f);
        PathGradientBrush fur(&joint);
        fur.SetCenterPoint(PointF(root.x-side*5.f,root.y-5.f));
        fur.SetCenterColor(Color(255,255,217,100));
        Color edge(0,255,212,92);
        INT count=1;
        fur.SetSurroundColors(&edge,&count);
        fur.SetFocusScales(.44f,.4f);
        g.FillPath(&fur,&joint);
    }
    if (p.isTabletActive && p.leftPawOnMouse && !pad) drawHeldStylus(g,p,s.keyboardTheme,s.eyeTheme);
    auto face=g.Save();
    g.TranslateTransform(a.x,a.y);
    g.RotateTransform(a.angle);
    luluFace(g,*art,p,a);
    if (p.musicIntensity>.01f) drawMusicHeadphones(g,{0,-1},p,s.eyeTheme,skin);
    g.Restore(face);
    drawSparkles(g,p,s.eyeTheme,s.flipHorizontal);
}
