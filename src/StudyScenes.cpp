#include "../include/StudyScenes.h"
#include <cmath>

namespace FocusFlow {

namespace {

void addRoundRect(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& rc, float r) {
    float d = r * 2.0f;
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

void fillRound(Gdiplus::Graphics& g, const Gdiplus::Brush& br, const Gdiplus::RectF& rc, float r) {
    Gdiplus::GraphicsPath p;
    addRoundRect(p, rc, r);
    g.FillPath(&br, &p);
}

void strokeRound(Gdiplus::Graphics& g, const Gdiplus::Pen& pen, const Gdiplus::RectF& rc, float r) {
    Gdiplus::GraphicsPath p;
    addRoundRect(p, rc, r);
    g.DrawPath(&pen, &p);
}

} // namespace

void StudyScene::drawFloorShadow(Gdiplus::Graphics& g, float cx, float floorY, float rx, float ry) {
    // 5 层高斯感同心半透明椭圆，高度还原参考视频摄影棚台面的真实柔和落影
    const int alphas[5] = {10, 16, 24, 34, 46};
    const float scales[5] = {1.32f, 1.14f, 0.96f, 0.76f, 0.52f};
    for (int i = 0; i < 5; ++i) {
        float w = rx * 2.0f * scales[i];
        float h = ry * 2.0f * scales[i];
        Gdiplus::SolidBrush sb(Gdiplus::Color(static_cast<BYTE>(alphas[i]), 15, 18, 22));
        g.FillEllipse(&sb, cx - w * 0.5f, floorY - h * 0.5f, w, h);
    }
}

void StudyScene::drawNeonSticker(Gdiplus::Graphics& g,
                                 float cx,
                                 float cy,
                                 float angleDeg,
                                 const wchar_t* label,
                                 const Gdiplus::Color& bgCol) {
    // 还原参考视频物件上倾斜贴附的荧光绿价格签贴纸 (#00E048 + 粗黑字)
    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(cx, cy);
    g.RotateTransform(angleDeg);

    Gdiplus::Font fnt(L"Microsoft YaHei UI", 9.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::RectF m;
    g.MeasureString(label, -1, &fnt, Gdiplus::PointF(0, 0), &m);
    float w = m.Width + 12.0f;
    float h = 19.0f;
    Gdiplus::RectF rc(-w * 0.5f, -h * 0.5f, w, h);

    // 贴纸微小投影
    Gdiplus::SolidBrush sh(Gdiplus::Color(48, 0, 0, 0));
    fillRound(g, sh, Gdiplus::RectF(rc.X + 1.0f, rc.Y + 2.0f, rc.Width, rc.Height), 3.5f);

    Gdiplus::SolidBrush bg(bgCol);
    fillRound(g, bg, rc, 3.5f);

    Gdiplus::Pen border(Gdiplus::Color(60, 0, 40, 10), 0.8f);
    strokeRound(g, border, rc, 3.5f);

    Gdiplus::SolidBrush ink(Gdiplus::Color(255, 10, 14, 12));
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(label, -1, &fnt, rc, &fmt, &ink);

    g.Restore(st);
}

// ==================== 场景 1：深夜考研自习室 (ExamDeskScene) ====================

ScenePalette ExamDeskScene::getPalette() const {
    return {
        Gdiplus::Color(255, 233, 234, 231), // 摄影棚浅冷灰
        Gdiplus::Color(255, 253, 253, 251), // 中心高光白
        Gdiplus::Color(255, 0, 224, 72),    // 标志性荧光绿贴纸
        Gdiplus::Color(255, 230, 0, 35),    // Pinterest 亮红主按钮
        Gdiplus::Color(255, 29, 78, 216)    // 话题深蓝
    };
}

void ExamDeskScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                        const Gdiplus::RectF& stageRc,
                                        float timeSec) const {
    // 空气中缓慢浮动的暖金台灯微尘粒子
    for (int i = 0; i < 16; ++i) {
        float phase = timeSec * 0.55f + i * 1.37f;
        float px = stageRc.X + stageRc.Width * (0.14f + 0.72f * std::fmod(i * 0.193f + 0.03f * std::sin(phase), 1.0f));
        float py = stageRc.Y + stageRc.Height * (0.22f + 0.58f * std::fmod(i * 0.271f - timeSec * 0.025f + 10.0f, 1.0f));
        float r  = 2.0f + 1.8f * (0.5f + 0.5f * std::sin(phase * 1.7f));
        BYTE alpha = static_cast<BYTE>(45 + 55 * (0.5f + 0.5f * std::cos(phase * 1.4f)));
        Gdiplus::SolidBrush dot(Gdiplus::Color(alpha, 245, 175, 25));
        g.FillEllipse(&dot, px - r, py - r, r * 2.0f, r * 2.0f);
    }
}

void ExamDeskScene::renderHeroTotem(Gdiplus::Graphics& g,
                                    float centerX,
                                    float centerY,
                                    float scale,
                                    float timeSec) const {
    float bob = std::sin(timeSec * 2.1f) * 4.5f * scale;
    float floorY = centerY + 128.0f * scale;
    drawFloorShadow(g, centerX, floorY, 118.0f * scale, 22.0f * scale);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(scale, scale);

    // 1. 台灯暖光投射光锥
    Gdiplus::PointF cone[4] = {
        Gdiplus::PointF(-56.0f, -44.0f),
        Gdiplus::PointF(56.0f, -44.0f),
        Gdiplus::PointF(122.0f, 108.0f),
        Gdiplus::PointF(-122.0f, 108.0f)
    };
    Gdiplus::LinearGradientBrush coneGrad(
        Gdiplus::PointF(0.0f, -48.0f),
        Gdiplus::PointF(0.0f, 112.0f),
        Gdiplus::Color(85, 255, 214, 40),
        Gdiplus::Color(0, 255, 214, 40));
    g.FillPolygon(&coneGrad, cone, 4);

    // 2. 三本厚重立体考研真题精装书叠放
    // 底层深蓝《数学一真题大全解》
    Gdiplus::LinearGradientBrush book1Grad(
        Gdiplus::PointF(-106.0f, 76.0f), Gdiplus::PointF(106.0f, 112.0f),
        Gdiplus::Color(255, 22, 62, 168), Gdiplus::Color(255, 12, 34, 102));
    fillRound(g, book1Grad, Gdiplus::RectF(-104.0f, 76.0f, 208.0f, 34.0f), 7.0f);
    Gdiplus::SolidBrush pagesBr(Gdiplus::Color(255, 248, 244, 232));
    fillRound(g, pagesBr, Gdiplus::RectF(56.0f, 81.0f, 42.0f, 24.0f), 3.0f);

    // 中层焦糖琥珀黄《英语黄皮书》
    Gdiplus::LinearGradientBrush book2Grad(
        Gdiplus::PointF(-94.0f, 44.0f), Gdiplus::PointF(94.0f, 78.0f),
        Gdiplus::Color(255, 255, 198, 12), Gdiplus::Color(255, 217, 130, 8));
    fillRound(g, book2Grad, Gdiplus::RectF(-92.0f, 45.0f, 184.0f, 32.0f), 7.0f);
    fillRound(g, pagesBr, Gdiplus::RectF(-86.0f, 50.0f, 36.0f, 22.0f), 3.0f);

    // 顶层朱砂红《政治核心背诵》
    Gdiplus::LinearGradientBrush book3Grad(
        Gdiplus::PointF(-78.0f, 16.0f), Gdiplus::PointF(78.0f, 46.0f),
        Gdiplus::Color(255, 225, 38, 46), Gdiplus::Color(255, 158, 18, 28));
    fillRound(g, book3Grad, Gdiplus::RectF(-76.0f, 17.0f, 152.0f, 29.0f), 6.0f);

    // 3. 黄铜复古银行家护眼台灯灯杆与圆盘底座
    Gdiplus::LinearGradientBrush brassStem(
        Gdiplus::PointF(-10.0f, -60.0f), Gdiplus::PointF(12.0f, 18.0f),
        Gdiplus::Color(255, 252, 211, 77), Gdiplus::Color(255, 146, 84, 14));
    g.FillRectangle(&brassStem, -7.0f, -62.0f, 14.0f, 80.0f);
    fillRound(g, brassStem, Gdiplus::RectF(-38.0f, 6.0f, 76.0f, 14.0f), 6.0f);

    // 高光亮黄色半球形金属灯罩（致敬参考视频高饱和亮黄质感）
    Gdiplus::GraphicsPath domePath;
    domePath.AddArc(-86.0f, -124.0f, 172.0f, 126.0f, 180.0f, 180.0f);
    domePath.CloseFigure();
    Gdiplus::LinearGradientBrush domeGrad(
        Gdiplus::PointF(-86.0f, -124.0f), Gdiplus::PointF(86.0f, -52.0f),
        Gdiplus::Color(255, 255, 232, 36), Gdiplus::Color(255, 234, 138, 0));
    g.FillPath(&domeGrad, &domePath);

    // 灯罩玻璃级高光弧条
    Gdiplus::Pen specPen(Gdiplus::Color(190, 255, 255, 240), 5.0f);
    specPen.SetStartCap(Gdiplus::LineCapRound);
    specPen.SetEndCap(Gdiplus::LineCapRound);
    g.DrawArc(&specPen, -66.0f, -112.0f, 110.0f, 88.0f, 200.0f, 62.0f);

    // 暖白发光灯泡微露
    Gdiplus::SolidBrush bulbGlow(Gdiplus::Color(245, 255, 250, 205));
    g.FillEllipse(&bulbGlow, -22.0f, -70.0f, 44.0f, 22.0f);

    // 4. 标志性倾斜荧光绿贴纸群
    Gdiplus::Color neon(255, 0, 228, 72);
    drawNeonSticker(g, -36.0f, -88.0f, -14.0f, L"一战成硕", neon);
    drawNeonSticker(g, 42.0f, -74.0f, 11.0f, L"+25 MIN", neon);
    drawNeonSticker(g, -48.0f, 60.0f, 8.0f, L"数一 140+", neon);
    drawNeonSticker(g, 46.0f, 31.0f, -9.0f, L"肖四全背", neon);
    drawNeonSticker(g, 8.0f, 93.0f, 4.0f, L"真题全刷透", neon);

    g.Restore(st);
}

// ==================== 场景 2：雨夜静音图书馆 (RainyLibraryScene) ====================

ScenePalette RainyLibraryScene::getPalette() const {
    return {
        Gdiplus::Color(255, 228, 233, 235),
        Gdiplus::Color(255, 250, 252, 253),
        Gdiplus::Color(255, 0, 228, 72),
        Gdiplus::Color(255, 17, 24, 39),
        Gdiplus::Color(255, 3, 105, 161)
    };
}

void RainyLibraryScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                            const Gdiplus::RectF& stageRc,
                                            float timeSec) const {
    // 丝滑斜落雨丝粒子动效
    Gdiplus::Pen rainPen(Gdiplus::Color(68, 100, 128, 152), 1.4f);
    rainPen.SetStartCap(Gdiplus::LineCapRound);
    rainPen.SetEndCap(Gdiplus::LineCapRound);

    for (int i = 0; i < 28; ++i) {
        float speed = 0.65f + (i % 5) * 0.14f;
        float progress = std::fmod(timeSec * speed + i * 0.31f, 1.0f);
        float startX = stageRc.X + std::fmod(i * 67.3f, stageRc.Width + 60.0f) - 20.0f;
        float x = startX - progress * 42.0f;
        float y = stageRc.Y + progress * stageRc.Height;
        g.DrawLine(&rainPen, x, y, x - 6.0f, y + 22.0f);
    }
}

void RainyLibraryScene::renderHeroTotem(Gdiplus::Graphics& g,
                                        float centerX,
                                        float centerY,
                                        float scale,
                                        float timeSec) const {
    float bob = std::sin(timeSec * 1.9f + 1.0f) * 4.5f * scale;
    float floorY = centerY + 128.0f * scale;
    drawFloorShadow(g, centerX, floorY, 106.0f * scale, 21.0f * scale);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(scale, scale);

    // 琥珀蜜糖色高透玻璃沙漏（致敬参考视频 00:02 琥珀蜂蜜瓶通透晶莹质感）
    Gdiplus::LinearGradientBrush woodCap(
        Gdiplus::PointF(-78.0f, -118.0f), Gdiplus::PointF(78.0f, -96.0f),
        Gdiplus::Color(255, 92, 45, 22), Gdiplus::Color(255, 48, 22, 10));
    fillRound(g, woodCap, Gdiplus::RectF(-76.0f, -116.0f, 152.0f, 20.0f), 8.0f);
    fillRound(g, woodCap, Gdiplus::RectF(-76.0f, 94.0f, 152.0f, 20.0f), 8.0f);

    // 两侧黄铜立柱
    Gdiplus::LinearGradientBrush pillarBr(
        Gdiplus::PointF(-64.0f, 0.0f), Gdiplus::PointF(-52.0f, 0.0f),
        Gdiplus::Color(255, 250, 204, 21), Gdiplus::Color(255, 161, 98, 7));
    g.FillRectangle(&pillarBr, -64.0f, -96.0f, 9.0f, 190.0f);
    g.FillRectangle(&pillarBr, 55.0f, -96.0f, 9.0f, 190.0f);

    // 上下琥珀玻璃球胆
    Gdiplus::LinearGradientBrush amberGlass(
        Gdiplus::PointF(-52.0f, -96.0f), Gdiplus::PointF(52.0f, 94.0f),
        Gdiplus::Color(245, 251, 191, 36), Gdiplus::Color(245, 180, 83, 9));
    g.FillEllipse(&amberGlass, -52.0f, -96.0f, 104.0f, 98.0f);
    g.FillEllipse(&amberGlass, -52.0f, -4.0f, 104.0f, 98.0f);

    // 内部金沙流动细线与底部沙丘
    Gdiplus::SolidBrush goldSand(Gdiplus::Color(255, 254, 240, 138));
    g.FillPie(&goldSand, -44.0f, 34.0f, 88.0f, 56.0f, 0.0f, 180.0f);
    Gdiplus::Pen sandStream(Gdiplus::Color(230, 254, 240, 138), 3.0f);
    g.DrawLine(&sandStream, 0.0f, -6.0f, 0.0f, 58.0f);

    // 晶莹白色曲面玻璃反光弧
    Gdiplus::Pen glassShine(Gdiplus::Color(200, 255, 255, 255), 5.0f);
    glassShine.SetStartCap(Gdiplus::LineCapRound);
    glassShine.SetEndCap(Gdiplus::LineCapRound);
    g.DrawArc(&glassShine, -40.0f, -84.0f, 76.0f, 74.0f, 195.0f, 58.0f);
    g.DrawArc(&glassShine, -40.0f, 8.0f, 76.0f, 74.0f, 195.0f, 58.0f);

    // 倾斜荧光绿静音专注贴纸
    Gdiplus::Color neon(255, 0, 228, 72);
    drawNeonSticker(g, -24.0f, -54.0f, -16.0f, L"0 dB 静音", neon);
    drawNeonSticker(g, 34.0f, -34.0f, 14.0f, L"心流 99%", neon);
    drawNeonSticker(g, -30.0f, 42.0f, 11.0f, L"深度刷题", neon);
    drawNeonSticker(g, 28.0f, 66.0f, -12.0f, L"NO PHONE", neon);

    g.Restore(st);
}

// ==================== 场景 3：街角早咖自习舱 (AmberCafeScene) ====================

ScenePalette AmberCafeScene::getPalette() const {
    return {
        Gdiplus::Color(255, 236, 234, 229),
        Gdiplus::Color(255, 254, 253, 250),
        Gdiplus::Color(255, 0, 228, 72),
        Gdiplus::Color(255, 217, 119, 6),
        Gdiplus::Color(255, 180, 83, 9)
    };
}

void AmberCafeScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                         const Gdiplus::RectF& stageRc,
                                         float timeSec) const {
    // 柔和上升的早咖香气波纹丝线
    float cx = stageRc.X + stageRc.Width * 0.5f;
    float baseTop = stageRc.Y + stageRc.Height * 0.24f;
    for (int s = -1; s <= 1; ++s) {
        float offsetPhase = timeSec * 2.0f + s * 1.6f;
        Gdiplus::PointF pts[4];
        for (int k = 0; k < 4; ++k) {
            float dy = k * 22.0f;
            float dx = std::sin(offsetPhase + k * 0.9f) * 10.0f;
            pts[k] = Gdiplus::PointF(cx + s * 28.0f + dx, baseTop - dy);
        }
        Gdiplus::Pen steamPen(Gdiplus::Color(52, 160, 140, 120), 3.0f);
        steamPen.SetStartCap(Gdiplus::LineCapRound);
        steamPen.SetEndCap(Gdiplus::LineCapRound);
        g.DrawCurve(&steamPen, pts, 4);
    }
}

void AmberCafeScene::renderHeroTotem(Gdiplus::Graphics& g,
                                     float centerX,
                                     float centerY,
                                     float scale,
                                     float timeSec) const {
    float bob = std::sin(timeSec * 2.0f + 2.2f) * 4.5f * scale;
    float floorY = centerY + 128.0f * scale;
    drawFloorShadow(g, centerX, floorY, 108.0f * scale, 22.0f * scale);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(scale, scale);

    // 致敬参考视频 00:04-00:05 明亮柠檬琥珀黄带把手大冷萃瓶造型！
    // 右侧立体一体式流线提手环
    Gdiplus::Pen handleOuter(Gdiplus::Color(255, 245, 178, 8), 22.0f);
    handleOuter.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawArc(&handleOuter, 36.0f, -64.0f, 58.0f, 104.0f, -75.0f, 155.0f);
    Gdiplus::Pen handleHighlight(Gdiplus::Color(170, 255, 248, 175), 5.0f);
    g.DrawArc(&handleHighlight, 40.0f, -58.0f, 50.0f, 92.0f, -65.0f, 130.0f);

    // 饱满高光金黄玻璃壶身
    Gdiplus::LinearGradientBrush jugGrad(
        Gdiplus::PointF(-78.0f, -72.0f), Gdiplus::PointF(78.0f, 110.0f),
        Gdiplus::Color(255, 255, 230, 16), Gdiplus::Color(255, 232, 138, 4));
    fillRound(g, jugGrad, Gdiplus::RectF(-74.0f, -56.0f, 144.0f, 168.0f), 42.0f);

    // 瓶颈与深咖色旋盖
    fillRound(g, jugGrad, Gdiplus::RectF(-34.0f, -96.0f, 68.0f, 52.0f), 14.0f);
    Gdiplus::LinearGradientBrush capGrad(
        Gdiplus::PointF(-38.0f, -120.0f), Gdiplus::PointF(38.0f, -90.0f),
        Gdiplus::Color(255, 58, 38, 28), Gdiplus::Color(255, 24, 16, 12));
    fillRound(g, capGrad, Gdiplus::RectF(-38.0f, -120.0f, 76.0f, 28.0f), 8.0f);

    // 瓶身左侧长弧高光折射条
    Gdiplus::Pen bottleSpec(Gdiplus::Color(200, 255, 255, 235), 7.0f);
    bottleSpec.SetStartCap(Gdiplus::LineCapRound);
    bottleSpec.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&bottleSpec, -52.0f, -24.0f, -52.0f, 78.0f);

    // 满满一瓶荧光绿清醒打卡小贴纸（高度还原视频瓶身贴纸密布效果！）
    Gdiplus::Color neon(255, 0, 228, 72);
    drawNeonSticker(g, -18.0f, -32.0f, -15.0f, L"早八清醒", neon);
    drawNeonSticker(g, 30.0f, -10.0f, 18.0f, L"+50 MIN", neon);
    drawNeonSticker(g, -28.0f, 16.0f, 9.0f, L"英语 80+", neon);
    drawNeonSticker(g, 24.0f, 40.0f, -12.0f, L"零困意", neon);
    drawNeonSticker(g, -16.0f, 72.0f, -6.0f, L"阅读全对", neon);
    drawNeonSticker(g, 34.0f, 84.0f, 15.0f, L"能量满格", neon);

    g.Restore(st);
}

// ==================== 场景 4：清晨森林木屋 (ForestBonsaiScene) ====================

ScenePalette ForestBonsaiScene::getPalette() const {
    return {
        Gdiplus::Color(255, 231, 236, 231),
        Gdiplus::Color(255, 251, 253, 251),
        Gdiplus::Color(255, 0, 228, 72),
        Gdiplus::Color(255, 21, 128, 61),
        Gdiplus::Color(255, 22, 101, 52)
    };
}

void ForestBonsaiScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                            const Gdiplus::RectF& stageRc,
                                            float timeSec) const {
    // 清晨森林漂浮叶绿微光与光晕
    for (int i = 0; i < 14; ++i) {
        float t = timeSec * 0.45f + i * 0.88f;
        float x = stageRc.X + stageRc.Width * (0.12f + 0.76f * std::fmod(i * 0.23f + 0.04f * std::cos(t), 1.0f));
        float y = stageRc.Y + stageRc.Height * (0.18f + 0.66f * std::fmod(i * 0.31f + timeSec * 0.02f, 1.0f));
        Gdiplus::SolidBrush leafOrb(Gdiplus::Color(58, 34, 197, 94));
        g.FillEllipse(&leafOrb, x, y, 7.0f, 5.0f);
    }
}

void ForestBonsaiScene::renderHeroTotem(Gdiplus::Graphics& g,
                                        float centerX,
                                        float centerY,
                                        float scale,
                                        float timeSec) const {
    float bob = std::sin(timeSec * 1.8f + 3.4f) * 4.5f * scale;
    float floorY = centerY + 128.0f * scale;
    drawFloorShadow(g, centerX, floorY, 112.0f * scale, 22.0f * scale);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(scale, scale);

    // 圆润暖陶土盆栽与丰茂多层次森系绿叶 + 饱满阳光柑橘果
    // 1. 丰茂错落翠绿阔叶群
    Gdiplus::LinearGradientBrush leafDark(
        Gdiplus::PointF(-95.0f, -118.0f), Gdiplus::PointF(95.0f, 16.0f),
        Gdiplus::Color(255, 22, 163, 74), Gdiplus::Color(255, 20, 83, 45));
    g.FillEllipse(&leafDark, -88.0f, -92.0f, 84.0f, 108.0f);
    g.FillEllipse(&leafDark, 6.0f, -96.0f, 84.0f, 110.0f);

    Gdiplus::LinearGradientBrush leafBright(
        Gdiplus::PointF(-52.0f, -126.0f), Gdiplus::PointF(52.0f, 10.0f),
        Gdiplus::Color(255, 74, 222, 128), Gdiplus::Color(255, 21, 128, 61));
    g.FillEllipse(&leafBright, -48.0f, -122.0f, 96.0f, 124.0f);

    // 点缀两颗阳光金黄柑橘（呼应整体高饱和黄绿波普视觉）
    Gdiplus::SolidBrush citrusBr(Gdiplus::Color(255, 250, 204, 21));
    g.FillEllipse(&citrusBr, -56.0f, -52.0f, 28.0f, 28.0f);
    g.FillEllipse(&citrusBr, 32.0f, -64.0f, 26.0f, 26.0f);

    // 2. 暖焦糖赤陶圆润花盆
    Gdiplus::LinearGradientBrush potGrad(
        Gdiplus::PointF(-78.0f, 4.0f), Gdiplus::PointF(78.0f, 112.0f),
        Gdiplus::Color(255, 234, 128, 52), Gdiplus::Color(255, 154, 62, 18));
    fillRound(g, potGrad, Gdiplus::RectF(-72.0f, 12.0f, 144.0f, 98.0f), 26.0f);
    fillRound(g, potGrad, Gdiplus::RectF(-82.0f, 2.0f, 164.0f, 22.0f), 10.0f);

    // 陶盆光泽弧线
    Gdiplus::Pen potShine(Gdiplus::Color(150, 255, 237, 213), 5.0f);
    potShine.SetStartCap(Gdiplus::LineCapRound);
    potShine.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&potShine, -52.0f, 32.0f, -52.0f, 86.0f);

    // 3. 荧光绿打卡贴纸群
    Gdiplus::Color neon(255, 0, 228, 72);
    drawNeonSticker(g, -6.0f, -68.0f, -10.0f, L"心态超稳", neon);
    drawNeonSticker(g, -46.0f, -10.0f, 14.0f, L"连胜 18天", neon);
    drawNeonSticker(g, 46.0f, -18.0f, -15.0f, L"单词 150", neon);
    drawNeonSticker(g, 4.0f, 58.0f, 6.0f, L"稳步上岸", neon);

    g.Restore(st);
}

} // namespace FocusFlow
