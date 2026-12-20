#include "../include/CollageArt.h"
#include <cmath>
#include <vector>

namespace FocusFlow {

namespace {

const float kPi = 3.14159265f;

// 线性同余伪随机数：保证撕纸边缘等“手作感”元素每帧完全一致，不会闪烁
struct Lcg {
    unsigned state;
    explicit Lcg(unsigned seed) : state(seed * 2654435761u + 12345u) {}
    float next01() {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>((state >> 8) & 0xFFFF) / 65535.0f;
    }
};

bool familyAvailable(const wchar_t* name) {
    Gdiplus::FontFamily ff(name);
    return ff.GetLastStatus() == Gdiplus::Ok && ff.IsAvailable();
}

std::unique_ptr<Gdiplus::PrivateFontCollection> g_pfc;
std::vector<HANDLE> g_gdiFontHandles;
bool g_hasSmiley  = false;
bool g_hasKuaiLe  = false;
bool g_hasXiaoWei = false;

bool loadEmbeddedOrDiskFont(UINT resId, const std::wstring& diskPath) {
    HRSRC hr = FindResourceW(nullptr, MAKEINTRESOURCEW(resId), RT_RCDATA);
    if (hr) {
        HGLOBAL hg = LoadResource(nullptr, hr);
        DWORD sz   = SizeofResource(nullptr, hr);
        const void* ptr = hg ? LockResource(hg) : nullptr;
        if (ptr && sz > 0 && g_pfc) {
            g_pfc->AddMemoryFont(ptr, static_cast<INT>(sz));
            DWORD nFonts = 0;
            HANDLE h = AddFontMemResourceEx(const_cast<void*>(ptr), sz, nullptr, &nFonts);
            if (h) g_gdiFontHandles.push_back(h);
            return true;
        }
    }
    DWORD attr = GetFileAttributesW(diskPath.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY) && g_pfc) {
        g_pfc->AddFontFile(diskPath.c_str());
        AddFontResourceExW(diskPath.c_str(), FR_PRIVATE, 0);
        return true;
    }
    return false;
}

Gdiplus::PointF rotatePt(const Gdiplus::PointF& p, const Gdiplus::PointF& c, float deg) {
    float rad = deg * kPi / 180.0f;
    float cs = std::cos(rad);
    float sn = std::sin(rad);
    float dx = p.X - c.X;
    float dy = p.Y - c.Y;
    return Gdiplus::PointF(c.X + dx * cs - dy * sn, c.Y + dx * sn + dy * cs);
}

} // namespace

// ==================== 基础几何 ====================

void CollageArt::addRoundRect(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& rc, float radius) {
    float d = radius * 2.0f;
    if (d > rc.Width)  d = rc.Width;
    if (d > rc.Height) d = rc.Height;
    if (d <= 0.5f) {
        path.AddRectangle(rc);
        return;
    }
    path.AddArc(rc.X, rc.Y, d, d, 180.0f, 90.0f);
    path.AddArc(rc.X + rc.Width - d, rc.Y, d, d, 270.0f, 90.0f);
    path.AddArc(rc.X + rc.Width - d, rc.Y + rc.Height - d, d, d, 0.0f, 90.0f);
    path.AddArc(rc.X, rc.Y + rc.Height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

void CollageArt::fillRound(Gdiplus::Graphics& g, const Gdiplus::Brush& br, const Gdiplus::RectF& rc, float radius) {
    Gdiplus::GraphicsPath p;
    addRoundRect(p, rc, radius);
    g.FillPath(&br, &p);
}

void CollageArt::strokeRound(Gdiplus::Graphics& g, const Gdiplus::Pen& pen, const Gdiplus::RectF& rc, float radius) {
    Gdiplus::GraphicsPath p;
    addRoundRect(p, rc, radius);
    g.DrawPath(&pen, &p);
}

// ==================== 苹果风质感 ====================

void CollageArt::softShadow(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float radius, float spread, BYTE alpha) {
    // 轻量 3 层同心圆角矩形叠加，保持 macOS 弥散投影质感同时避免 7 层路径光栅化卡顿
    const int layers = 3;
    for (int i = layers; i >= 1; --i) {
        float k = static_cast<float>(i) / layers;
        float grow = spread * k;
        BYTE a = static_cast<BYTE>(alpha * (1.0f - k * 0.72f) * 0.65f + 1);
        Gdiplus::SolidBrush br(Gdiplus::Color(a, 20, 20, 40));
        Gdiplus::RectF r(rc.X - grow * 0.6f, rc.Y - grow * 0.3f + spread * 0.35f,
                         rc.Width + grow * 1.2f, rc.Height + grow * 1.0f);
        fillRound(g, br, r, radius + grow * 0.6f);
    }
}

void CollageArt::frostedCard(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float radius, BYTE whiteAlpha) {
    softShadow(g, rc, radius, 14.0f, 60);
    Gdiplus::SolidBrush body(Gdiplus::Color(whiteAlpha, 255, 255, 255));
    fillRound(g, body, rc, radius);
    // 顶部一道极淡的高光渐变，营造玻璃的厚度感
    Gdiplus::RectF hi(rc.X, rc.Y, rc.Width, rc.Height * 0.45f);
    Gdiplus::LinearGradientBrush hiBr(
        Gdiplus::PointF(0.0f, hi.Y), Gdiplus::PointF(0.0f, hi.Y + hi.Height + 1.0f),
        Gdiplus::Color(70, 255, 255, 255), Gdiplus::Color(0, 255, 255, 255));
    Gdiplus::GraphicsState st = g.Save();
    Gdiplus::GraphicsPath clip;
    addRoundRect(clip, rc, radius);
    g.SetClip(&clip, Gdiplus::CombineModeIntersect);
    g.FillRectangle(&hiBr, hi);
    g.Restore(st);
    Gdiplus::Pen rim(Gdiplus::Color(150, 255, 255, 255), 1.2f);
    strokeRound(g, rim, rc, radius);
    Gdiplus::Pen hair(Gdiplus::Color(22, 0, 0, 0), 1.0f);
    strokeRound(g, hair, Gdiplus::RectF(rc.X - 0.5f, rc.Y - 0.5f, rc.Width + 1.0f, rc.Height + 1.0f), radius + 0.5f);
}

void CollageArt::iosSwitch(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float knob01, const Gdiplus::Color& onColor) {
    float k = clamp01(knob01);
    Gdiplus::Color track = lerp(Gdiplus::Color(255, 226, 226, 232), onColor, k);
    Gdiplus::SolidBrush trackBr(track);
    fillRound(g, trackBr, rc, rc.Height * 0.5f);
    float pad = 2.0f;
    float d = rc.Height - pad * 2.0f;
    float x = rc.X + pad + (rc.Width - pad * 2.0f - d) * k;
    Gdiplus::SolidBrush sh(Gdiplus::Color(40, 0, 0, 0));
    g.FillEllipse(&sh, x, rc.Y + pad + 1.5f, d, d);
    Gdiplus::SolidBrush knob(Gdiplus::Color(255, 255, 255, 255));
    g.FillEllipse(&knob, x, rc.Y + pad, d, d);
}

// ==================== 字体回退与 Pinterest 开源中文字体 ====================

void CollageArt::initFonts(const std::wstring& exeDir) {
    shutdownFonts();
    g_pfc = std::make_unique<Gdiplus::PrivateFontCollection>();

    loadEmbeddedOrDiskFont(101, exeDir + L"\\fonts\\SmileySans-Oblique.ttf");
    loadEmbeddedOrDiskFont(102, exeDir + L"\\fonts\\ZCOOLKuaiLe-Regular.ttf");
    loadEmbeddedOrDiskFont(103, exeDir + L"\\fonts\\ZCOOLXiaoWei-Regular.ttf");

    INT count = g_pfc->GetFamilyCount();
    if (count > 0) {
        std::vector<Gdiplus::FontFamily> fams(static_cast<size_t>(count));
        INT found = 0;
        if (g_pfc->GetFamilies(count, fams.data(), &found) == Gdiplus::Ok) {
            wchar_t fname[LF_FACESIZE] = {0};
            for (INT i = 0; i < found; ++i) {
                if (fams[static_cast<size_t>(i)].GetFamilyName(fname) == Gdiplus::Ok) {
                    std::wstring name(fname);
                    if (name.find(L"Smiley Sans") != std::wstring::npos) g_hasSmiley = true;
                    else if (name.find(L"KuaiLe") != std::wstring::npos) g_hasKuaiLe = true;
                    else if (name.find(L"XiaoWei") != std::wstring::npos) g_hasXiaoWei = true;
                }
            }
        }
    }
}

void CollageArt::shutdownFonts() {
    for (HANDLE h : g_gdiFontHandles) {
        if (h) RemoveFontMemResourceEx(h);
    }
    g_gdiFontHandles.clear();
    g_pfc.reset();
    g_hasSmiley = g_hasKuaiLe = g_hasXiaoWei = false;
}

const wchar_t* CollageArt::bubbleFamily() {
    static const wchar_t* chosen = nullptr;
    if (!chosen) {
        const wchar_t* candidates[] = {L"Cooper Black", L"Arial Rounded MT Bold", L"Arial Black", L"Segoe UI Black"};
        chosen = L"Arial";
        for (const wchar_t* c : candidates) {
            if (familyAvailable(c)) { chosen = c; break; }
        }
    }
    return chosen;
}

const wchar_t* CollageArt::displayFamily() {
    static const wchar_t* chosen = nullptr;
    if (!chosen) {
        const wchar_t* candidates[] = {L"Segoe UI Variable Display", L"Segoe UI"};
        chosen = L"Arial";
        for (const wchar_t* c : candidates) {
            if (familyAvailable(c)) { chosen = c; break; }
        }
    }
    return chosen;
}

const wchar_t* CollageArt::cjkFamily(FontRole role) {
    if (role == FontRole::Poster) {
        if (g_hasSmiley) return L"Smiley Sans Oblique";
        static const wchar_t* posterFallback = nullptr;
        if (!posterFallback) {
            const wchar_t* cands[] = {L"Source Han Serif SC Heavy", L"Noto Sans SC Black", L"STHupo", L"Noto Sans SC", L"YouYuan"};
            posterFallback = L"Microsoft YaHei UI";
            for (const wchar_t* c : cands) { if (familyAvailable(c)) { posterFallback = c; break; } }
        }
        return posterFallback;
    }
    if (role == FontRole::Sticker) {
        if (g_hasKuaiLe) return L"ZCOOL KuaiLe";
        static const wchar_t* stickerFallback = nullptr;
        if (!stickerFallback) {
            const wchar_t* cands[] = {L"STHupo", L"YouYuan", L"Source Han Serif SC Heavy", L"Noto Sans SC"};
            stickerFallback = L"Microsoft YaHei UI";
            for (const wchar_t* c : cands) { if (familyAvailable(c)) { stickerFallback = c; break; } }
        }
        return stickerFallback;
    }
    if (g_hasXiaoWei) return L"ZCOOL XiaoWei";
    static const wchar_t* editorialFallback = nullptr;
    if (!editorialFallback) {
        const wchar_t* cands[] = {L"Noto Serif SC SemiBold", L"Noto Serif SC", L"STZhongsong", L"SimSun"};
        editorialFallback = L"Microsoft YaHei UI";
        for (const wchar_t* c : cands) { if (familyAvailable(c)) { editorialFallback = c; break; } }
    }
    return editorialFallback;
}

const Gdiplus::FontCollection* CollageArt::cjkCollection(FontRole role) {
    if (role == FontRole::Poster && g_hasSmiley) return g_pfc.get();
    if (role == FontRole::Sticker && g_hasKuaiLe) return g_pfc.get();
    if (role == FontRole::Editorial && g_hasXiaoWei) return g_pfc.get();
    return nullptr;
}

std::unique_ptr<Gdiplus::Font> CollageArt::createCjkFont(FontRole role, float px, int style) {
    return std::make_unique<Gdiplus::Font>(cjkFamily(role), px, style, Gdiplus::UnitPixel, cjkCollection(role));
}

const wchar_t* CollageArt::gdiFontName(FontRole role) {
    return cjkFamily(role);
}

// ==================== 美式拼贴元素 ====================

static Gdiplus::RectF bubbleTextBoundsInternal(const std::wstring& text,
                                               const wchar_t* family,
                                               int style,
                                               float emSize,
                                               const Gdiplus::FontCollection* fontColl) {
    Gdiplus::GraphicsPath path;
    Gdiplus::FontFamily ff(family, fontColl);
    Gdiplus::StringFormat fmt;
    path.AddString(text.c_str(), -1, &ff, style, emSize, Gdiplus::PointF(0.0f, 0.0f), &fmt);
    Gdiplus::RectF b;
    path.GetBounds(&b);
    return b;
}

Gdiplus::RectF CollageArt::bubbleTextBounds(const std::wstring& text, const wchar_t* family, int style, float emSize) {
    return bubbleTextBoundsInternal(text, family, style, emSize, nullptr);
}

void CollageArt::bubbleText(Gdiplus::Graphics& g, const std::wstring& text, const wchar_t* family, int style,
                            float emSize, const Gdiplus::PointF& center, float angleDeg,
                            const Gdiplus::Color& fill, const Gdiplus::Color& outline, float outlineW,
                            const Gdiplus::Color& shadow, const Gdiplus::PointF& shadowOffset,
                            float maxWidth, const Gdiplus::FontCollection* fontColl) {
    if (text.empty()) return;
    float size = emSize;
    if (maxWidth > 1.0f) {
        Gdiplus::RectF b0 = bubbleTextBoundsInternal(text, family, style, emSize, fontColl);
        float need = b0.Width + outlineW * 2.0f;
        if (need > maxWidth && need > 1.0f) {
            size = emSize * (maxWidth / need);
        }
    }

    Gdiplus::GraphicsPath path;
    Gdiplus::FontFamily ff(family, fontColl);
    Gdiplus::StringFormat fmt;
    path.AddString(text.c_str(), -1, &ff, style, size, Gdiplus::PointF(0.0f, 0.0f), &fmt);
    Gdiplus::RectF b;
    path.GetBounds(&b);

    Gdiplus::Matrix m;
    m.Translate(-(b.X + b.Width * 0.5f), -(b.Y + b.Height * 0.5f), Gdiplus::MatrixOrderAppend);
    m.Rotate(angleDeg, Gdiplus::MatrixOrderAppend);
    m.Translate(center.X, center.Y, Gdiplus::MatrixOrderAppend);
    path.Transform(&m);

    float ow = outlineW * size / (emSize > 1.0f ? emSize : 1.0f);
    if (ow < 1.0f) ow = 1.0f;

    // 1. 错位实色投影（美式贴纸字的灵魂：硬投影而不是模糊阴影）
    if (shadow.GetA() > 0) {
        Gdiplus::GraphicsPath* sh = path.Clone();
        Gdiplus::Matrix ms;
        ms.Translate(shadowOffset.X, shadowOffset.Y);
        sh->Transform(&ms);
        Gdiplus::Pen shPen(shadow, ow * 2.0f);
        shPen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&shPen, sh);
        Gdiplus::SolidBrush shBr(shadow);
        g.FillPath(&shBr, sh);
        delete sh;
    }
    // 2. 粗描边
    Gdiplus::Pen pen(outline, ow * 2.0f);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&pen, &path);
    // 3. 填充
    Gdiplus::SolidBrush fb(fill);
    g.FillPath(&fb, &path);
    // 4. 细高光，让字有一点“塑料贴纸”的光泽
    Gdiplus::GraphicsPath* hi = path.Clone();
    Gdiplus::Matrix mh;
    mh.Translate(-size * 0.025f, -size * 0.03f);
    hi->Transform(&mh);
    Gdiplus::GraphicsState st = g.Save();
    g.SetClip(&path, Gdiplus::CombineModeIntersect);
    Gdiplus::Pen hiPen(Gdiplus::Color(70, 255, 255, 255), (std::max)(1.0f, size * 0.03f));
    g.DrawPath(&hiPen, hi);
    g.Restore(st);
    delete hi;
}

void CollageArt::starburst(Gdiplus::Graphics& g, const Gdiplus::PointF& c, float rOuter, float rInner, int points,
                           float rotDeg, const Gdiplus::Color& fill, const Gdiplus::Color& outline, float outlineW) {
    if (points < 3) points = 3;
    std::vector<Gdiplus::PointF> pts;
    pts.reserve(static_cast<size_t>(points) * 2);
    for (int i = 0; i < points * 2; ++i) {
        float r = (i % 2 == 0) ? rOuter : rInner;
        float ang = (rotDeg - 90.0f) * kPi / 180.0f + i * kPi / points;
        pts.push_back(Gdiplus::PointF(c.X + std::cos(ang) * r, c.Y + std::sin(ang) * r));
    }
    Gdiplus::SolidBrush sh(Gdiplus::Color(static_cast<BYTE>(outline.GetA() * 0.9f), outline.GetR(), outline.GetG(), outline.GetB()));
    std::vector<Gdiplus::PointF> shPts = pts;
    for (auto& p : shPts) { p.X += outlineW * 1.4f; p.Y += outlineW * 1.6f; }
    g.FillPolygon(&sh, shPts.data(), static_cast<INT>(shPts.size()));
    Gdiplus::SolidBrush br(fill);
    g.FillPolygon(&br, pts.data(), static_cast<INT>(pts.size()));
    if (outlineW > 0.1f) {
        Gdiplus::Pen pen(outline, outlineW);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPolygon(&pen, pts.data(), static_cast<INT>(pts.size()));
    }
}

void CollageArt::tape(Gdiplus::Graphics& g, const Gdiplus::PointF& c, float w, float h, float angleDeg,
                      const Gdiplus::Color& col) {
    // 和纸胶带：两端锯齿撕口 + 半透明 + 细条纹
    std::vector<Gdiplus::PointF> pts;
    float x0 = c.X - w * 0.5f, x1 = c.X + w * 0.5f;
    float y0 = c.Y - h * 0.5f, y1 = c.Y + h * 0.5f;
    pts.push_back(Gdiplus::PointF(x0, y0));
    pts.push_back(Gdiplus::PointF(x1, y0));
    const int teeth = 5;
    for (int i = 1; i <= teeth; ++i) {
        float yy = y0 + h * i / teeth;
        float xx = x1 + ((i % 2) ? -3.0f : 0.0f);
        pts.push_back(Gdiplus::PointF(xx, yy));
    }
    pts.push_back(Gdiplus::PointF(x0, y1));
    for (int i = teeth - 1; i >= 1; --i) {
        float yy = y0 + h * i / teeth;
        float xx = x0 + ((i % 2) ? 3.0f : 0.0f);
        pts.push_back(Gdiplus::PointF(xx, yy));
    }
    for (auto& p : pts) p = rotatePt(p, c, angleDeg);

    Gdiplus::SolidBrush br(col);
    g.FillPolygon(&br, pts.data(), static_cast<INT>(pts.size()));

    Gdiplus::GraphicsState st = g.Save();
    Gdiplus::GraphicsPath clip;
    clip.AddPolygon(pts.data(), static_cast<INT>(pts.size()));
    g.SetClip(&clip, Gdiplus::CombineModeIntersect);
    Gdiplus::Pen stripe(Gdiplus::Color(45, 255, 255, 255), 2.0f);
    for (float off = -w; off < w; off += 8.0f) {
        Gdiplus::PointF a = rotatePt(Gdiplus::PointF(c.X + off, y0 - 4.0f), c, angleDeg);
        Gdiplus::PointF b = rotatePt(Gdiplus::PointF(c.X + off + h, y1 + 4.0f), c, angleDeg);
        g.DrawLine(&stripe, a, b);
    }
    g.Restore(st);
}

void CollageArt::tornPaper(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float angleDeg, const Gdiplus::Color& col,
                           unsigned seed, bool withShadow) {
    Lcg rng(seed);
    std::vector<Gdiplus::PointF> pts;
    const float step = 7.0f;
    float jag = 3.2f;
    for (float x = rc.X; x < rc.GetRight(); x += step)
        pts.push_back(Gdiplus::PointF(x, rc.Y + (rng.next01() - 0.5f) * jag));
    for (float y = rc.Y; y < rc.GetBottom(); y += step)
        pts.push_back(Gdiplus::PointF(rc.GetRight() + (rng.next01() - 0.5f) * jag, y));
    for (float x = rc.GetRight(); x > rc.X; x -= step)
        pts.push_back(Gdiplus::PointF(x, rc.GetBottom() + (rng.next01() - 0.5f) * jag));
    for (float y = rc.GetBottom(); y > rc.Y; y -= step)
        pts.push_back(Gdiplus::PointF(rc.X + (rng.next01() - 0.5f) * jag, y));

    Gdiplus::PointF c(rc.X + rc.Width * 0.5f, rc.Y + rc.Height * 0.5f);
    for (auto& p : pts) p = rotatePt(p, c, angleDeg);

    if (withShadow) {
        std::vector<Gdiplus::PointF> sp = pts;
        for (auto& p : sp) { p.X += 2.5f; p.Y += 4.0f; }
        Gdiplus::SolidBrush sh(Gdiplus::Color(42, 10, 10, 30));
        g.FillPolygon(&sh, sp.data(), static_cast<INT>(sp.size()));
    }
    Gdiplus::SolidBrush br(col);
    g.FillPolygon(&br, pts.data(), static_cast<INT>(pts.size()));
}

void CollageArt::gridPaper(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float spacing, const Gdiplus::Color& line) {
    Gdiplus::Pen pen(line, 1.0f);
    for (float x = rc.X; x <= rc.GetRight(); x += spacing) g.DrawLine(&pen, x, rc.Y, x, rc.GetBottom());
    for (float y = rc.Y; y <= rc.GetBottom(); y += spacing) g.DrawLine(&pen, rc.X, y, rc.GetRight(), y);
}

void CollageArt::halftone(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float spacing, float dotR,
                          const Gdiplus::Color& dot) {
    Gdiplus::SolidBrush br(dot);
    int row = 0;
    for (float y = rc.Y; y <= rc.GetBottom(); y += spacing, ++row) {
        float off = (row % 2) ? spacing * 0.5f : 0.0f;
        for (float x = rc.X + off; x <= rc.GetRight(); x += spacing) {
            g.FillEllipse(&br, x - dotR, y - dotR, dotR * 2.0f, dotR * 2.0f);
        }
    }
}

void CollageArt::stripes(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float bandW, float angleDeg,
                         const Gdiplus::Color& col) {
    Gdiplus::GraphicsState st = g.Save();
    g.SetClip(rc, Gdiplus::CombineModeIntersect);
    Gdiplus::SolidBrush br(col);
    Gdiplus::PointF c(rc.X + rc.Width * 0.5f, rc.Y + rc.Height * 0.5f);
    float diag = std::sqrt(rc.Width * rc.Width + rc.Height * rc.Height);
    for (float off = -diag; off < diag; off += bandW * 2.0f) {
        Gdiplus::PointF quad[4] = {
            rotatePt(Gdiplus::PointF(c.X + off, c.Y - diag), c, angleDeg),
            rotatePt(Gdiplus::PointF(c.X + off + bandW, c.Y - diag), c, angleDeg),
            rotatePt(Gdiplus::PointF(c.X + off + bandW, c.Y + diag), c, angleDeg),
            rotatePt(Gdiplus::PointF(c.X + off, c.Y + diag), c, angleDeg)
        };
        g.FillPolygon(&br, quad, 4);
    }
    g.Restore(st);
}

void CollageArt::checker(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float cell,
                         const Gdiplus::Color& a, const Gdiplus::Color& b) {
    Gdiplus::GraphicsState st = g.Save();
    g.SetClip(rc, Gdiplus::CombineModeIntersect);
    Gdiplus::SolidBrush ba(a), bb(b);
    int r = 0;
    for (float y = rc.Y; y < rc.GetBottom(); y += cell, ++r) {
        int col = 0;
        for (float x = rc.X; x < rc.GetRight(); x += cell, ++col) {
            g.FillRectangle(((r + col) % 2 == 0) ? &ba : &bb, x, y, cell + 0.5f, cell + 0.5f);
        }
    }
    g.Restore(st);
}

void CollageArt::pushPin(Gdiplus::Graphics& g, const Gdiplus::PointF& p, const Gdiplus::Color& head) {
    Gdiplus::SolidBrush sh(Gdiplus::Color(60, 0, 0, 0));
    g.FillEllipse(&sh, p.X - 6.0f + 3.0f, p.Y - 6.0f + 5.0f, 13.0f, 9.0f);
    Gdiplus::GraphicsPath gp;
    gp.AddEllipse(p.X - 8.0f, p.Y - 8.0f, 16.0f, 16.0f);
    Gdiplus::PathGradientBrush pg(&gp);
    pg.SetCenterPoint(Gdiplus::PointF(p.X - 3.0f, p.Y - 3.0f));
    pg.SetCenterColor(lerp(head, Gdiplus::Color(255, 255, 255, 255), 0.55f));
    Gdiplus::Color sur[1] = {darker(head, 0.75f)};
    int n = 1;
    pg.SetSurroundColors(sur, &n);
    g.FillPath(&pg, &gp);
    Gdiplus::Pen ring(Dopamine::Ink(160), 1.2f);
    g.DrawEllipse(&ring, p.X - 8.0f, p.Y - 8.0f, 16.0f, 16.0f);
}

void CollageArt::sparkle(Gdiplus::Graphics& g, const Gdiplus::PointF& c, float r, const Gdiplus::Color& col) {
    Gdiplus::PointF pts[8];
    for (int i = 0; i < 8; ++i) {
        float rr = (i % 2 == 0) ? r : r * 0.28f;
        float ang = -kPi / 2.0f + i * kPi / 4.0f;
        pts[i] = Gdiplus::PointF(c.X + std::cos(ang) * rr, c.Y + std::sin(ang) * rr);
    }
    Gdiplus::SolidBrush br(col);
    g.FillPolygon(&br, pts, 8);
}

void CollageArt::labelSticker(Gdiplus::Graphics& g, const Gdiplus::PointF& c, const std::wstring& text, float angleDeg,
                              const Gdiplus::Color& bg, const Gdiplus::Color& ink, float fontPx) {
    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(c.X, c.Y);
    g.RotateTransform(angleDeg);
    auto f = createCjkFont(FontRole::Sticker, fontPx + 1.0f, Gdiplus::FontStyleRegular);
    Gdiplus::RectF m;
    g.MeasureString(text.c_str(), -1, f.get(), Gdiplus::PointF(0.0f, 0.0f), &m);
    float w = m.Width + fontPx * 0.95f;
    float h = fontPx * 1.85f;
    Gdiplus::RectF rc(-w * 0.5f, -h * 0.5f, w, h);
    Gdiplus::SolidBrush sh(Dopamine::Ink(230));
    fillRound(g, sh, Gdiplus::RectF(rc.X + 2.0f, rc.Y + 2.5f, rc.Width, rc.Height), h * 0.32f);
    Gdiplus::SolidBrush b(bg);
    fillRound(g, b, rc, h * 0.32f);
    Gdiplus::Pen pen(Dopamine::Ink(), 1.6f);
    strokeRound(g, pen, rc, h * 0.32f);
    Gdiplus::SolidBrush tb(ink);
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(text.c_str(), -1, f.get(), rc, &fmt, &tb);
    g.Restore(st);
}

void CollageArt::floorShadow(Gdiplus::Graphics& g, float cx, float floorY, float rx, float ry, BYTE strength) {
    const float scales[5] = {1.32f, 1.14f, 0.96f, 0.76f, 0.52f};
    for (int i = 0; i < 5; ++i) {
        float w = rx * 2.0f * scales[i];
        float h = ry * 2.0f * scales[i];
        BYTE a = static_cast<BYTE>(strength * (i + 1) / 6);
        Gdiplus::SolidBrush sb(Gdiplus::Color(a, 15, 18, 30));
        g.FillEllipse(&sb, cx - w * 0.5f, floorY - h * 0.5f, w, h);
    }
}

// ==================== 矢量图标 ====================

void CollageArt::icon(Gdiplus::Graphics& g, Icon which, const Gdiplus::RectF& box, const Gdiplus::Color& col,
                      float stroke) {
    float s = (std::min)(box.Width, box.Height);
    float cx = box.X + box.Width * 0.5f;
    float cy = box.Y + box.Height * 0.5f;
    float u = s / 24.0f; // 以 24×24 设计网格为基准
    auto P = [&](float x, float y) { return Gdiplus::PointF(cx + (x - 12.0f) * u, cy + (y - 12.0f) * u); };

    Gdiplus::Pen pen(col, stroke);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    Gdiplus::SolidBrush br(col);

    switch (which) {
        case Icon::Play: {
            Gdiplus::PointF t[3] = {P(8.0f, 5.0f), P(19.0f, 12.0f), P(8.0f, 19.0f)};
            g.FillPolygon(&br, t, 3);
            break;
        }
        case Icon::Pause: {
            fillRound(g, br, Gdiplus::RectF(P(6.5f, 5.0f).X, P(6.5f, 5.0f).Y, 4.0f * u, 14.0f * u), 1.4f * u);
            fillRound(g, br, Gdiplus::RectF(P(13.5f, 5.0f).X, P(13.5f, 5.0f).Y, 4.0f * u, 14.0f * u), 1.4f * u);
            break;
        }
        case Icon::Next: {
            Gdiplus::PointF t[3] = {P(5.0f, 6.0f), P(15.0f, 12.0f), P(5.0f, 18.0f)};
            g.FillPolygon(&br, t, 3);
            fillRound(g, br, Gdiplus::RectF(P(16.0f, 6.0f).X, P(16.0f, 6.0f).Y, 3.0f * u, 12.0f * u), 1.0f * u);
            break;
        }
        case Icon::Prev: {
            Gdiplus::PointF t[3] = {P(19.0f, 6.0f), P(9.0f, 12.0f), P(19.0f, 18.0f)};
            g.FillPolygon(&br, t, 3);
            fillRound(g, br, Gdiplus::RectF(P(5.0f, 6.0f).X, P(5.0f, 6.0f).Y, 3.0f * u, 12.0f * u), 1.0f * u);
            break;
        }
        case Icon::Check: {
            Gdiplus::PointF pl[3] = {P(5.0f, 12.5f), P(10.0f, 17.5f), P(19.0f, 7.0f)};
            g.DrawLines(&pen, pl, 3);
            break;
        }
        case Icon::Reset: {
            g.DrawArc(&pen, P(5.0f, 5.0f).X, P(5.0f, 5.0f).Y, 14.0f * u, 14.0f * u, -60.0f, 290.0f);
            Gdiplus::PointF ar[3] = {P(15.5f, 3.5f), P(19.5f, 6.5f), P(15.0f, 9.0f)};
            g.DrawLines(&pen, ar, 3);
            break;
        }
        case Icon::Note: {
            g.FillEllipse(&br, P(4.0f, 15.0f).X, P(4.0f, 15.0f).Y, 6.5f * u, 5.0f * u);
            g.FillEllipse(&br, P(13.5f, 13.0f).X, P(13.5f, 13.0f).Y, 6.5f * u, 5.0f * u);
            Gdiplus::Pen stem(col, stroke * 0.9f);
            g.DrawLine(&stem, P(10.0f, 17.0f), P(10.0f, 5.0f));
            g.DrawLine(&stem, P(19.5f, 15.0f), P(19.5f, 3.5f));
            Gdiplus::PointF beam[4] = {P(10.0f, 5.0f), P(19.5f, 3.0f), P(19.5f, 6.0f), P(10.0f, 8.0f)};
            g.FillPolygon(&br, beam, 4);
            break;
        }
        case Icon::Plus: {
            g.DrawLine(&pen, P(12.0f, 5.0f), P(12.0f, 19.0f));
            g.DrawLine(&pen, P(5.0f, 12.0f), P(19.0f, 12.0f));
            break;
        }
        case Icon::Trash: {
            g.DrawLine(&pen, P(4.5f, 7.0f), P(19.5f, 7.0f));
            g.DrawLine(&pen, P(9.5f, 7.0f), P(10.0f, 4.5f));
            g.DrawLine(&pen, P(10.0f, 4.5f), P(14.0f, 4.5f));
            g.DrawLine(&pen, P(14.0f, 4.5f), P(14.5f, 7.0f));
            Gdiplus::PointF body[4] = {P(6.5f, 7.0f), P(7.5f, 19.5f), P(16.5f, 19.5f), P(17.5f, 7.0f)};
            g.DrawLines(&pen, body, 4);
            break;
        }
        case Icon::Clock: {
            g.DrawEllipse(&pen, P(4.0f, 4.0f).X, P(4.0f, 4.0f).Y, 16.0f * u, 16.0f * u);
            g.DrawLine(&pen, P(12.0f, 12.0f), P(12.0f, 7.5f));
            g.DrawLine(&pen, P(12.0f, 12.0f), P(15.5f, 14.0f));
            break;
        }
        case Icon::Calendar: {
            strokeRound(g, pen, Gdiplus::RectF(P(4.0f, 5.5f).X, P(4.0f, 5.5f).Y, 16.0f * u, 14.5f * u), 3.0f * u);
            g.DrawLine(&pen, P(4.5f, 10.0f), P(19.5f, 10.0f));
            g.DrawLine(&pen, P(8.5f, 3.5f), P(8.5f, 7.0f));
            g.DrawLine(&pen, P(15.5f, 3.5f), P(15.5f, 7.0f));
            g.FillEllipse(&br, P(14.0f, 13.5f).X, P(14.0f, 13.5f).Y, 3.0f * u, 3.0f * u);
            break;
        }
        case Icon::Tomato: {
            g.FillEllipse(&br, P(4.0f, 6.5f).X, P(4.0f, 6.5f).Y, 16.0f * u, 14.5f * u);
            Gdiplus::SolidBrush leaf(Gdiplus::Color(255, 255, 255, 255));
            Gdiplus::PointF lf[5] = {P(12.0f, 4.0f), P(14.5f, 7.0f), P(17.0f, 7.5f), P(12.5f, 9.0f), P(8.0f, 7.0f)};
            g.FillPolygon(&leaf, lf, 5);
            break;
        }
        case Icon::Door: {
            Gdiplus::GraphicsPath dp;
            dp.AddLine(P(6.0f, 20.0f), P(6.0f, 9.0f));
            dp.AddArc(P(6.0f, 3.5f).X, P(6.0f, 3.5f).Y, 12.0f * u, 11.0f * u, 180.0f, 180.0f);
            dp.AddLine(P(18.0f, 9.0f), P(18.0f, 20.0f));
            g.DrawPath(&pen, &dp);
            g.DrawLine(&pen, P(4.0f, 20.0f), P(20.0f, 20.0f));
            g.FillEllipse(&br, P(14.5f, 12.5f).X, P(14.5f, 12.5f).Y, 2.4f * u, 2.4f * u);
            break;
        }
        case Icon::Speaker:
        case Icon::SpeakerMute: {
            Gdiplus::PointF sp[6] = {P(4.0f, 9.5f), P(8.0f, 9.5f), P(13.0f, 5.0f), P(13.0f, 19.0f), P(8.0f, 14.5f), P(4.0f, 14.5f)};
            g.FillPolygon(&br, sp, 6);
            if (which == Icon::Speaker) {
                g.DrawArc(&pen, P(11.0f, 8.0f).X, P(11.0f, 8.0f).Y, 6.0f * u, 8.0f * u, -55.0f, 110.0f);
                g.DrawArc(&pen, P(11.0f, 5.0f).X, P(11.0f, 5.0f).Y, 10.0f * u, 14.0f * u, -55.0f, 110.0f);
            } else {
                g.DrawLine(&pen, P(15.5f, 9.0f), P(20.5f, 15.0f));
                g.DrawLine(&pen, P(20.5f, 9.0f), P(15.5f, 15.0f));
            }
            break;
        }
        case Icon::List: {
            for (int i = 0; i < 3; ++i) {
                float y = 7.0f + i * 5.0f;
                g.FillEllipse(&br, P(4.0f, y - 1.2f).X, P(4.0f, y - 1.2f).Y, 2.4f * u, 2.4f * u);
                g.DrawLine(&pen, P(9.0f, y), P(20.0f, y));
            }
            break;
        }
        case Icon::Export: {
            g.DrawLine(&pen, P(12.0f, 4.0f), P(12.0f, 15.0f));
            Gdiplus::PointF ah[3] = {P(8.0f, 8.0f), P(12.0f, 4.0f), P(16.0f, 8.0f)};
            g.DrawLines(&pen, ah, 3);
            Gdiplus::PointF tray[4] = {P(5.0f, 13.0f), P(5.0f, 19.5f), P(19.0f, 19.5f), P(19.0f, 13.0f)};
            g.DrawLines(&pen, tray, 4);
            break;
        }
        case Icon::ChevronLeft: {
            Gdiplus::PointF pl[3] = {P(15.0f, 5.0f), P(8.0f, 12.0f), P(15.0f, 19.0f)};
            g.DrawLines(&pen, pl, 3);
            break;
        }
        case Icon::ChevronRight: {
            Gdiplus::PointF pl[3] = {P(9.0f, 5.0f), P(16.0f, 12.0f), P(9.0f, 19.0f)};
            g.DrawLines(&pen, pl, 3);
            break;
        }
        case Icon::Sparkle: {
            sparkle(g, Gdiplus::PointF(cx, cy), 9.0f * u, col);
            break;
        }
        case Icon::Heart: {
            Gdiplus::GraphicsPath hp;
            hp.AddBezier(P(12.0f, 20.0f), P(2.0f, 13.0f), P(3.0f, 4.0f), P(12.0f, 8.0f));
            hp.AddBezier(P(12.0f, 8.0f), P(21.0f, 4.0f), P(22.0f, 13.0f), P(12.0f, 20.0f));
            hp.CloseFigure();
            g.FillPath(&br, &hp);
            break;
        }
    }
}

// ==================== 缓动与颜色 ====================

float CollageArt::clamp01(float t) {
    if (t < 0.0f) return 0.0f;
    if (t > 1.0f) return 1.0f;
    return t;
}

float CollageArt::easeOutCubic(float t) {
    t = clamp01(t);
    float u = 1.0f - t;
    return 1.0f - u * u * u;
}

float CollageArt::easeInOutCubic(float t) {
    t = clamp01(t);
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}

float CollageArt::easeOutBack(float t) {
    t = clamp01(t);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
}

Gdiplus::Color CollageArt::lerp(const Gdiplus::Color& a, const Gdiplus::Color& b, float t) {
    t = clamp01(t);
    auto mix = [t](BYTE x, BYTE y) { return static_cast<BYTE>(x + (y - x) * t); };
    return Gdiplus::Color(mix(a.GetA(), b.GetA()), mix(a.GetR(), b.GetR()),
                          mix(a.GetG(), b.GetG()), mix(a.GetB(), b.GetB()));
}

Gdiplus::Color CollageArt::withAlpha(const Gdiplus::Color& c, BYTE a) {
    return Gdiplus::Color(a, c.GetR(), c.GetG(), c.GetB());
}

Gdiplus::Color CollageArt::darker(const Gdiplus::Color& c, float factor) {
    return Gdiplus::Color(c.GetA(),
                          static_cast<BYTE>(c.GetR() * factor),
                          static_cast<BYTE>(c.GetG() * factor),
                          static_cast<BYTE>(c.GetB() * factor));
}

} // namespace FocusFlow
