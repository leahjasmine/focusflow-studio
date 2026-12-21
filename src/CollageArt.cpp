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

void CollageArt::iosCard(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float radius,
                         const Gdiplus::Color& fillCol, float shadowSpread, BYTE shadowAlpha) {
    if (shadowSpread > 0.5f && shadowAlpha > 0) {
        softShadow(g, rc, radius, shadowSpread, shadowAlpha);
    }
    Gdiplus::SolidBrush bg(fillCol);
    fillRound(g, bg, rc, radius);
    Gdiplus::Pen border(Gdiplus::Color(32, 15, 20, 35), 1.0f);
    strokeRound(g, border, rc, radius);
}

void CollageArt::iosTwoToneWidget(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float radius, float headerH,
                                  const Gdiplus::Color& headerCol, const Gdiplus::Color& bodyCol) {
    softShadow(g, rc, radius, 10.0f, 38);
    Gdiplus::GraphicsState st = g.Save();
    Gdiplus::GraphicsPath clip;
    addRoundRect(clip, rc, radius);
    g.SetClip(&clip, Gdiplus::CombineModeIntersect);

    Gdiplus::SolidBrush bodyBr(bodyCol);
    g.FillRectangle(&bodyBr, rc);
    Gdiplus::SolidBrush headBr(headerCol);
    g.FillRectangle(&headBr, Gdiplus::RectF(rc.X, rc.Y, rc.Width, headerH));

    g.Restore(st);
    Gdiplus::Pen rim(Gdiplus::Color(28, 0, 40, 90), 1.0f);
    strokeRound(g, rim, rc, radius);
}

void CollageArt::iosFolderWidget(Gdiplus::Graphics& g, const Gdiplus::RectF& rc,
                                 const Gdiplus::Color& tabCol, const Gdiplus::Color& bodyCol) {
    softShadow(g, rc, 14.0f, 10.0f, 36);
    // 后层文件夹顶舌标签（对应图2右侧蓝色 macOS/iOS 文件夹）
    Gdiplus::RectF backTab(rc.X, rc.Y, rc.Width * 0.42f, 24.0f);
    Gdiplus::SolidBrush tabBr(tabCol);
    fillRound(g, tabBr, backTab, 9.0f);
    Gdiplus::RectF backBar(rc.X, rc.Y + 8.0f, rc.Width, 22.0f);
    fillRound(g, tabBr, backBar, 10.0f);

    Gdiplus::RectF frontBody(rc.X, rc.Y + 14.0f, rc.Width, rc.Height - 14.0f);
    Gdiplus::LinearGradientBrush bodyGrad(
        Gdiplus::PointF(frontBody.X, frontBody.Y),
        Gdiplus::PointF(frontBody.X, frontBody.GetBottom()),
        lerp(bodyCol, Gdiplus::Color(255, 255, 255, 255), 0.25f),
        bodyCol);
    fillRound(g, bodyGrad, frontBody, 13.0f);

    // 底部两道精致高光压线（图2文件夹标志性细节）
    Gdiplus::Pen hiLine(Gdiplus::Color(115, 255, 255, 255), 1.2f);
    g.DrawLine(&hiLine, frontBody.X + 8.0f, frontBody.GetBottom() - 10.0f,
               frontBody.GetRight() - 8.0f, frontBody.GetBottom() - 10.0f);
    g.DrawLine(&hiLine, frontBody.X + 8.0f, frontBody.GetBottom() - 6.0f,
               frontBody.GetRight() - 8.0f, frontBody.GetBottom() - 6.0f);

    Gdiplus::Pen rim(Gdiplus::Color(40, 0, 70, 140), 1.0f);
    strokeRound(g, rim, frontBody, 13.0f);
}

void CollageArt::iosSegmentedBar(Gdiplus::Graphics& g, const Gdiplus::RectF& rc,
                                 const std::vector<std::wstring>& labels,
                                 int activeIdx, int hoverIdx, bool darkTheme,
                                 float fontPx, bool showPointer) {
    if (labels.empty()) return;
    float radius = (std::min)(11.0f, rc.Height * 0.34f);
    softShadow(g, rc, radius, 8.0f, darkTheme ? 48 : 30);

    Gdiplus::Color barBg   = darkTheme ? Gdiplus::Color(255, 16, 16, 20) : Gdiplus::Color(255, 255, 255, 255);
    Gdiplus::Color actBg   = darkTheme ? Dopamine::IosBlue() : Gdiplus::Color(255, 22, 22, 26);
    Gdiplus::Color hovBg   = darkTheme ? Gdiplus::Color(255, 38, 38, 46) : Gdiplus::Color(255, 242, 244, 248);
    Gdiplus::Color normTxt = darkTheme ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 24, 24, 30);
    Gdiplus::Color actTxt  = Gdiplus::Color(255, 255, 255, 255);
    Gdiplus::Color divCol  = darkTheme ? Gdiplus::Color(55, 255, 255, 255) : Gdiplus::Color(255, 224, 226, 232);

    Gdiplus::SolidBrush barBr(barBg);
    fillRound(g, barBr, rc, radius);

    int n = static_cast<int>(labels.size());
    float segW = rc.Width / static_cast<float>(n);

    // 裁剪在胶囊内绘制激活段与悬停段（完美对应图2 Cut | Copy | Paste | Replace...）
    {
        Gdiplus::GraphicsState st = g.Save();
        Gdiplus::GraphicsPath clip;
        addRoundRect(clip, rc, radius);
        g.SetClip(&clip, Gdiplus::CombineModeIntersect);

        for (int i = 0; i < n; ++i) {
            Gdiplus::RectF sRc(rc.X + i * segW, rc.Y, segW, rc.Height);
            if (i == activeIdx) {
                Gdiplus::SolidBrush ab(actBg);
                g.FillRectangle(&ab, sRc);
            } else if (i == hoverIdx) {
                Gdiplus::SolidBrush hb(hovBg);
                g.FillRectangle(&hb, sRc);
            }
        }

        Gdiplus::Pen divPen(divCol, 1.0f);
        for (int i = 1; i < n; ++i) {
            float dx = rc.X + i * segW;
            g.DrawLine(&divPen, dx, rc.Y + 5.0f, dx, rc.GetBottom() - 5.0f);
        }
        g.Restore(st);
    }

    Gdiplus::Pen rimPen(darkTheme ? Gdiplus::Color(90, 0, 0, 0) : Gdiplus::Color(42, 15, 20, 35), 1.0f);
    strokeRound(g, rimPen, rc, radius);

    // 激活项底部的标志性小三角指针 ▼（对应图2 Popover 菜单小尖角！）
    if (showPointer && activeIdx >= 0 && activeIdx < n) {
        float cx = rc.X + (activeIdx + 0.5f) * segW;
        float by = rc.GetBottom();
        Gdiplus::PointF tri[3] = {
            Gdiplus::PointF(cx - 5.5f, by - 0.5f),
            Gdiplus::PointF(cx + 5.5f, by - 0.5f),
            Gdiplus::PointF(cx, by + 5.5f)
        };
        Gdiplus::SolidBrush ptrBr(actBg);
        g.FillPolygon(&ptrBr, tri, 3);
    }

    auto f = createCjkFont(FontRole::Poster, fontPx, Gdiplus::FontStyleBold);
    Gdiplus::StringFormat cFmt;
    cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    cFmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    Gdiplus::SolidBrush normBr(normTxt);
    Gdiplus::SolidBrush actBr(actTxt);
    for (int i = 0; i < n; ++i) {
        Gdiplus::RectF sRc(rc.X + i * segW, rc.Y, segW, rc.Height);
        g.DrawString(labels[static_cast<size_t>(i)].c_str(), -1, f.get(), sRc, &cFmt,
                     (i == activeIdx) ? &actBr : &normBr);
    }
}

void CollageArt::iosScrubBar(Gdiplus::Graphics& g, const Gdiplus::RectF& trackRc, float progress01,
                             const Gdiplus::Color& fillCol) {
    float p = clamp01(progress01);
    float cy = trackRc.Y + trackRc.Height * 0.5f;
    float barH = 3.2f;

    Gdiplus::SolidBrush bgBr(Gdiplus::Color(255, 218, 220, 226));
    fillRound(g, bgBr, Gdiplus::RectF(trackRc.X, cy - barH * 0.5f, trackRc.Width, barH), barH * 0.5f);

    float fillW = trackRc.Width * p;
    if (fillW > 1.0f) {
        Gdiplus::SolidBrush fgBr(fillCol);
        fillRound(g, fgBr, Gdiplus::RectF(trackRc.X, cy - barH * 0.5f, fillW, barH), barH * 0.5f);
    }

    // 图2 Apple Music 播放器标志性实心小圆点滑块 ●
    float thumbR = 4.6f;
    float tx = trackRc.X + fillW;
    Gdiplus::SolidBrush sh(Gdiplus::Color(40, 0, 0, 0));
    g.FillEllipse(&sh, tx - thumbR, cy - thumbR + 1.0f, thumbR * 2.0f, thumbR * 2.0f);
    Gdiplus::SolidBrush thumbBr(fillCol);
    g.FillEllipse(&thumbBr, tx - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
}

void CollageArt::specCalloutTag(Gdiplus::Graphics& g, const Gdiplus::PointF& center,
                                const std::wstring& text,
                                const Gdiplus::Color& bg, const Gdiplus::Color& fg, float fontPx) {
    // 对应图4 CLAIM CHECK 海报四周的纯白直角/微圆角工业材质标注贴条 [ FROSTED ACRYLIC ]
    auto f = createCjkFont(FontRole::Heavy, fontPx, Gdiplus::FontStyleBold);
    Gdiplus::RectF m;
    g.MeasureString(text.c_str(), -1, f.get(), Gdiplus::PointF(0.0f, 0.0f), &m);
    float w = m.Width + 18.0f;
    float h = fontPx + 11.0f;
    Gdiplus::RectF rc(center.X - w * 0.5f, center.Y - h * 0.5f, w, h);

    softShadow(g, rc, 4.0f, 6.0f, 34);
    Gdiplus::SolidBrush bgBr(bg);
    fillRound(g, bgBr, rc, 4.0f);

    Gdiplus::SolidBrush fgBr(fg);
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    g.DrawString(text.c_str(), -1, f.get(), rc, &fmt, &fgBr);
}

// ==================== 苹果风 + 美式拼贴字体族 ====================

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
        const wchar_t* candidates[] = {L"SF Pro Display", L"SF Pro Text", L"Segoe UI Variable Display", L"Segoe UI"};
        chosen = L"Arial";
        for (const wchar_t* c : candidates) {
            if (familyAvailable(c)) { chosen = c; break; }
        }
    }
    return chosen;
}

const wchar_t* CollageArt::cjkFamily(FontRole role) {
    if (role == FontRole::Heavy) {
        static const wchar_t* appleHeavy = nullptr;
        if (!appleHeavy) {
            const wchar_t* cands[] = {
                L"PingFang SC", L"PingFangSC-Semibold", L"Hiragino Sans GB",
                L"Noto Sans SC Black", L"Noto Sans SC Medium", L"Noto Sans SC", L"Microsoft YaHei UI"
            };
            appleHeavy = L"Microsoft YaHei UI";
            for (const wchar_t* c : cands) { if (familyAvailable(c)) { appleHeavy = c; break; } }
        }
        return appleHeavy;
    }
    if (role == FontRole::Poster || role == FontRole::Sticker) {
        static const wchar_t* appleMedium = nullptr;
        if (!appleMedium) {
            const wchar_t* cands[] = {
                L"PingFang SC", L"PingFangSC-Medium", L"Hiragino Sans GB",
                L"Noto Sans SC Medium", L"Noto Sans SC", L"DengXian", L"Microsoft YaHei UI"
            };
            appleMedium = L"Microsoft YaHei UI";
            for (const wchar_t* c : cands) { if (familyAvailable(c)) { appleMedium = c; break; } }
        }
        return appleMedium;
    }
    static const wchar_t* appleRegular = nullptr;
    if (!appleRegular) {
        const wchar_t* cands[] = {
            L"PingFang SC", L"PingFangSC-Regular", L"Hiragino Sans GB",
            L"Noto Sans SC Medium", L"Noto Sans SC", L"DengXian", L"Microsoft YaHei UI"
        };
        appleRegular = L"Microsoft YaHei UI";
        for (const wchar_t* c : cands) { if (familyAvailable(c)) { appleRegular = c; break; } }
    }
    return appleRegular;
}

const Gdiplus::FontCollection* CollageArt::cjkCollection(FontRole /*role*/) {
    return nullptr;
}

std::unique_ptr<Gdiplus::Font> CollageArt::createCjkFont(FontRole role, float px, int style) {
    return std::make_unique<Gdiplus::Font>(cjkFamily(role), px, style, Gdiplus::UnitPixel);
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
    float px = fontPx + 1.5f;
    auto f = createCjkFont(FontRole::Sticker, px, Gdiplus::FontStyleBold);
    Gdiplus::RectF m;
    g.MeasureString(text.c_str(), -1, f.get(), Gdiplus::PointF(0.0f, 0.0f), &m);
    float w = m.Width + px * 1.0f;
    float h = px * 1.82f;
    Gdiplus::RectF rc(-w * 0.5f, -h * 0.5f, w, h);
    Gdiplus::SolidBrush sh(Dopamine::Ink(230));
    fillRound(g, sh, Gdiplus::RectF(rc.X + 2.2f, rc.Y + 2.8f, rc.Width, rc.Height), h * 0.32f);
    Gdiplus::SolidBrush b(bg);
    fillRound(g, b, rc, h * 0.32f);
    Gdiplus::Pen pen(Dopamine::Ink(), 1.8f);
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
