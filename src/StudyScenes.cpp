#include "../include/StudyScenes.h"
#include "../include/CollageArt.h"
#include "../include/Studio3D.h"
#include <algorithm>
#include <cmath>

namespace FocusFlow {

namespace {

// 通用美式剪贴画贴纸 Logo 底座：苹果圆角卡片 + 白色模切贴纸边 + 彩色底卡
void drawCollageBadgeBase(Gdiplus::Graphics& g,
                          const Gdiplus::RectF& rc,
                          const Gdiplus::Color& cardBg,
                          const Gdiplus::Color& accentBorder,
                          bool isActive,
                          bool isHovered) {
    float lift = isActive ? -3.0f : (isHovered ? -1.5f : 0.0f);
    Gdiplus::RectF card(rc.X, rc.Y + lift, rc.Width, rc.Height);

    if (isActive) {
        CollageArt::softShadow(g, card, 16.0f, 10.0f, 75);
    } else {
        CollageArt::softShadow(g, card, 16.0f, 5.0f, isHovered ? 42 : 24);
    }

    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    CollageArt::fillRound(g, whiteBr, card, 15.0f);

    Gdiplus::RectF inner(card.X + 3.5f, card.Y + 3.5f, card.Width - 7.0f, card.Height - 7.0f);
    Gdiplus::SolidBrush bgBr(cardBg);
    CollageArt::fillRound(g, bgBr, inner, 12.0f);

    if (isActive) {
        Gdiplus::Pen outerPen(accentBorder, 2.6f);
        CollageArt::strokeRound(g, outerPen, card, 15.0f);
    } else {
        Gdiplus::Pen hairPen(Gdiplus::Color(40, 20, 20, 35), 1.0f);
        CollageArt::strokeRound(g, hairPen, card, 15.0f);
    }
}

void drawBadgeCnSubtitle(Gdiplus::Graphics& g,
                         const Gdiplus::RectF& rc,
                         const std::wstring& cnName,
                         bool isActive) {
    Gdiplus::RectF pill(rc.X + 6.0f, rc.GetBottom() - 25.0f + (isActive ? -3.0f : 0.0f),
                        rc.Width - 12.0f, 20.0f);
    Gdiplus::SolidBrush pillBg(Gdiplus::Color(242, 255, 255, 255));
    CollageArt::fillRound(g, pillBg, pill, 9.0f);

    auto f = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.0f, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush ink(Dopamine::Ink());
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(cnName.c_str(), -1, f.get(), pill, &fmt, &ink);
}

void drawMiniBarcode(Gdiplus::Graphics& g, float x, float y, float w, float h, const Gdiplus::Color& col) {
    static const int bars[] = {2, 1, 3, 1, 1, 2, 3, 1, 2, 1, 2, 1, 3, 2};
    float totalUnits = 34.0f;
    float unitW = w / totalUnits;
    float curX = x;
    Gdiplus::SolidBrush br(col);
    for (int i = 0; i < 14; ++i) {
        float bw = bars[i] * unitW;
        if (i % 2 == 0) {
            g.FillRectangle(&br, curX, y, (std::max)(1.0f, bw), h);
        }
        curX += bw + unitW * 0.45f;
        if (curX > x + w - 1.0f) break;
    }
}

void drawMiniVinyl(Gdiplus::Graphics& g, float cx, float cy, float r, const Gdiplus::Color& centerCol) {
    Gdiplus::SolidBrush whiteRim(Gdiplus::Color(255, 255, 255, 255));
    g.FillEllipse(&whiteRim, cx - r - 2.0f, cy - r - 2.0f, (r + 2.0f) * 2.0f, (r + 2.0f) * 2.0f);
    Gdiplus::SolidBrush vinylBlack(Gdiplus::Color(255, 24, 24, 30));
    g.FillEllipse(&vinylBlack, cx - r, cy - r, r * 2.0f, r * 2.0f);
    Gdiplus::Pen groove(Gdiplus::Color(70, 255, 255, 255), 1.0f);
    g.DrawArc(&groove, cx - r * 0.7f, cy - r * 0.7f, r * 1.4f, r * 1.4f, 200.0f, 70.0f);
    Gdiplus::SolidBrush lbl(centerCol);
    g.FillEllipse(&lbl, cx - r * 0.42f, cy - r * 0.42f, r * 0.84f, r * 0.84f);
    Gdiplus::SolidBrush hole(Gdiplus::Color(255, 255, 255, 255));
    g.FillEllipse(&hole, cx - 1.8f, cy - 1.8f, 3.6f, 3.6f);
}

// 统一计算 3D 转台相机姿态：融合切换轮播的 3D 大角度旋转、鼠标跟随视差、呼吸悬浮与点击回弹
Camera3D buildStage3DCamera(float centerX,
                            float centerY,
                            float scale,
                            float timeSec,
                            float baseYaw,
                            float basePitch,
                            float baseRoll,
                            const Scene3DMotion& motion) {
    float floatY  = std::sin(timeSec * 2.1f) * 4.5f * scale;
    float popZoom = 1.0f + 0.08f * std::sin(motion.clickPulse * 3.14159f);
    // 切换场景时：滑入滑出过程触发大幅度 3D 立体旋转展示模型侧壁与厚度（Bocanada 转台感）
    float spinYaw   = motion.carouselRel * 76.0f;
    float spinPitch = std::fabs(motion.carouselRel) * 14.0f;
    float spinRoll  = -motion.carouselRel * 13.0f;

    float idleYaw   = std::sin(timeSec * 1.35f) * 5.5f;
    float idlePitch = std::cos(timeSec * 1.05f) * 2.6f;

    float yaw   = baseYaw + spinYaw + motion.mouseYaw * 20.0f + idleYaw + motion.clickPulse * 14.0f;
    float pitch = basePitch + spinPitch - motion.mousePitch * 12.0f + idlePitch;
    float roll  = baseRoll + spinRoll + motion.mouseYaw * 3.5f;

    return Camera3D(centerX, centerY + floatY, scale * popZoom, yaw, pitch, roll, 680.0f);
}

} // namespace

// ============================================================================
// 场景 1：深夜考研室 (ExamDeskScene · 50m 真题深潜舱)
// 3D 动态建模：Bocanada 风格客制化机械键盘工作台 (3D Custom Mechanical Macropad)
// ============================================================================

ScenePalette ExamDeskScene::getPalette() const {
    return {
        Gdiplus::Color(255, 26, 128, 68),
        Gdiplus::Color(255, 206, 158, 104),
        Dopamine::Cobalt(),
        Dopamine::Sunny(),
        Dopamine::Tomato(),
        Dopamine::Cobalt()
    };
}

void ExamDeskScene::renderCollageLogo(Gdiplus::Graphics& g,
                                      const Gdiplus::RectF& rc,
                                      bool isActive,
                                      bool isHovered,
                                      float /*timeSec*/) const {
    float lift = isActive ? -3.0f : (isHovered ? -1.5f : 0.0f);
    drawCollageBadgeBase(g, rc, Gdiplus::Color(255, 28, 138, 74), Dopamine::Sunny(), isActive, isHovered);

    Gdiplus::RectF cork(rc.X + 9.0f, rc.Y + 8.0f + lift, rc.Width - 18.0f, 30.0f);
    CollageArt::tornPaper(g, cork, -2.0f, Dopamine::Cork(), 101u, false);
    CollageArt::starburst(g, Gdiplus::PointF(rc.X + 16.0f, rc.Y + 13.0f + lift),
                          9.5f, 5.0f, 7, -12.0f, Dopamine::Purple(), Dopamine::Sunny(), 1.5f);
    drawMiniVinyl(g, rc.GetRight() - 16.0f, rc.Y + 21.0f + lift, 8.0f, Dopamine::Tomato());

    CollageArt::bubbleText(g, L"EXAM", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           19.0f, Gdiplus::PointF(rc.X + rc.Width * 0.48f, rc.Y + 24.0f + lift), -3.0f,
                           Dopamine::Cobalt(), Gdiplus::Color(255, 255, 255, 255), 3.2f,
                           Dopamine::Ink(180), Gdiplus::PointF(1.6f, 2.2f), rc.Width - 22.0f);

    drawBadgeCnSubtitle(g, rc, L"深夜考研室", isActive);
}

void ExamDeskScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                        const Gdiplus::RectF& stageRc,
                                        float timeSec) const {
    CollageArt::gridPaper(g, stageRc, 32.0f, Gdiplus::Color(34, 255, 255, 255));

    float wob = std::sin(timeSec * 1.6f) * 4.0f;
    CollageArt::starburst(g, Gdiplus::PointF(stageRc.X + 64.0f, stageRc.Y + 112.0f),
                          36.0f, 19.0f, 8, -14.0f + wob,
                          Dopamine::Purple(), Dopamine::Sunny(), 3.2f);
    CollageArt::labelSticker(g, Gdiplus::PointF(stageRc.X + 64.0f, stageRc.Y + 112.0f),
                             L"2026", -14.0f + wob, Dopamine::Sunny(), Dopamine::Ink(), 11.0f);

    CollageArt::sparkle(g, Gdiplus::PointF(stageRc.GetRight() - 62.0f, stageRc.Y + 132.0f),
                        16.0f + 2.5f * std::sin(timeSec * 2.4f), Dopamine::Sunny());
}

void ExamDeskScene::renderHeroTotem(Gdiplus::Graphics& g,
                                    float centerX,
                                    float centerY,
                                    float scale,
                                    float timeSec,
                                    float /*doorOpen01*/,
                                    bool /*musicPlaying*/,
                                    const Scene3DMotion& motion) const {
    float shadowBreath = 1.0f - 0.05f * std::sin(timeSec * 2.1f);
    CollageArt::floorShadow(g, centerX, centerY + 126.0f * scale,
                            148.0f * scale * shadowBreath, 24.0f * scale * shadowBreath, 66);

    Camera3D cam = buildStage3DCamera(centerX, centerY + 8.0f * scale, scale * 1.06f,
                                      timeSec, -27.0f, 32.0f, -5.0f, motion);

    // 1. 双拼撞色客制化铝坨坨机械键盘 3D 底座（左暖奶白 + 右深岩灰，致敬参考视频 0:03！）
    Gdiplus::Color creamCase(255, 238, 236, 228);
    Gdiplus::Color slateCase(255, 108, 112, 116);
    Gdiplus::Color plateDark(255, 32, 34, 42);
    Gdiplus::Color ledCol = motion.timerRunning
        ? Gdiplus::Color(255, 76, 156, 255)
        : Dopamine::Sunny();

    // 2. 9 颗锥台雕塑感 3D 机械键帽（带真实动态按压回弹行程！）
    struct KeySpec {
        float cx, cz, wb, db;
        Gdiplus::Color capCol;
        Gdiplus::Color legCol;
        const wchar_t* label;
        float fontPx;
        float phaseOffset;
    };
    const KeySpec keys[] = {
        {-69.0f, -42.0f, 42.0f, 40.0f, Gdiplus::Color(255, 244, 242, 236), Dopamine::Ink(), L"ESC",   10.5f, 0.0f},
        {-22.0f, -42.0f, 42.0f, 40.0f, Gdiplus::Color(255, 52, 54, 62),    Gdiplus::Color(255, 255, 255, 255), L"数一", 11.0f, 0.9f},
        { 25.0f, -42.0f, 42.0f, 40.0f, Gdiplus::Color(255, 52, 54, 62),    Gdiplus::Color(255, 255, 255, 255), L"408",  11.5f, 1.8f},
        {-58.0f,   4.0f, 64.0f, 40.0f, Gdiplus::Color(255, 118, 134, 252), Dopamine::Ink(), L"SHIFT", 11.0f, 2.6f},
        { -2.0f,   4.0f, 40.0f, 40.0f, Gdiplus::Color(255, 48, 50, 58),    Gdiplus::Color(255, 255, 255, 255), L"英语", 11.0f, 3.5f},
        { 41.0f,   4.0f, 38.0f, 40.0f, Gdiplus::Color(255, 48, 50, 58),    Gdiplus::Color(255, 255, 255, 255), L"政治", 11.0f, 4.4f},
        { 81.0f, -19.0f, 38.0f, 86.0f, Gdiplus::Color(255, 168, 170, 172), Dopamine::Ink(), L"ENTER",  9.2f, 5.2f},
        {-24.0f,  48.0f, 132.0f, 38.0f, Gdiplus::Color(255, 245, 243, 236), Dopamine::Ink(), L"STUDIO · 50M", 12.5f, 1.4f},
        { 73.0f,  48.0f,  52.0f, 38.0f, Dopamine::Sunny(),                  Dopamine::Ink(), L"D-DAY", 11.0f, 2.9f}
    };

    float speed = motion.timerRunning ? 6.2f : 2.8f;
    Studio3DCanvas cleanCanvas(cam);
    cleanCanvas.addTaperedBlock(Vec3(-42.0f, -18.0f, 0.0f), 124.0f, 152.0f, 120.0f, 146.0f, 26.0f, creamCase, 0.25f, 1.3f, Vec3(0,0,0), Vec3(0,0,0), -36.0f);
    cleanCanvas.addTaperedBlock(Vec3( 62.0f, -18.0f, 0.0f),  84.0f, 152.0f,  80.0f, 146.0f, 26.0f, slateCase, 0.28f, 1.3f, Vec3(0,0,0), Vec3(0,0,0), -36.0f);
    cleanCanvas.addBox(Vec3(0.0f, -3.5f, 0.0f), Vec3(188.0f, 4.0f, 132.0f), plateDark, 0.12f, 1.0f, Vec3(0,0,0), Vec3(0,0,0), -30.0f);
    cleanCanvas.addBox(Vec3(-32.0f, -27.0f, 76.5f), Vec3(114.0f, 4.5f, 3.5f), ledCol, 0.60f, 0.8f, Vec3(0,0,0), Vec3(0,0,0), 4.0f);

    for (int i = 0; i < 9; ++i) {
        const auto& k = keys[i];
        float wave = std::sin(timeSec * speed - k.phaseOffset);
        float press = (wave > 0.68f) ? ((wave - 0.68f) / 0.32f) * 7.2f : 0.0f;
        press += motion.clickPulse * 5.5f * ((i % 2 == 0) ? 1.0f : 0.6f);

        float capH = 22.0f;
        float cy   = 10.0f - press;
        float wt   = k.wb - 6.0f;
        float dt   = k.db - 6.0f;

        cleanCanvas.addTaperedBlock(Vec3(k.cx, cy, k.cz), k.wb, k.db, wt, dt, capH, k.capCol, 0.40f, 1.3f);

        float topY = cy + capH * 0.5f + 0.35f;
        std::wstring capText = (i == 8)
            ? (L"D-" + std::to_wstring(liveStats_.daysUntilExam))
            : std::wstring(k.label);
        Gdiplus::Color txtCol = k.legCol;
        float lw = wt * 2.0f;
        float lh = dt * 2.0f;
        float fPx = k.fontPx * 1.75f;

        cleanCanvas.addSurfaceLayer(
            Vec3(k.cx - wt * 0.5f, topY, k.cz - dt * 0.5f),
            Vec3(k.cx + wt * 0.5f, topY, k.cz - dt * 0.5f),
            Vec3(k.cx - wt * 0.5f, topY, k.cz + dt * 0.5f),
            lw, lh, 1.8f,
            [capText, txtCol, lw, lh, fPx](Gdiplus::Graphics& sg) {
                auto f = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, fPx, Gdiplus::FontStyleBold);
                Gdiplus::SolidBrush br(txtCol);
                Gdiplus::StringFormat fmt;
                fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
                fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                sg.DrawString(capText.c_str(), -1, f.get(),
                              Gdiplus::RectF(0.0f, 0.0f, lw, lh), &fmt, &br);
            });
    }

    // 键盘前侧立面 3D 铭牌：实时显示本舱累计专注分钟
    int examMins = liveStats_.sceneMinutes[0];
    cleanCanvas.addSurfaceLayer(
        Vec3(-98.0f, -7.0f, 76.4f),
        Vec3( 16.0f, -7.0f, 76.4f),
        Vec3(-98.0f, -24.0f, 76.4f),
        228.0f, 34.0f, 5.0f,
        [examMins](Gdiplus::Graphics& sg) {
            auto f = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 15.5f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush br(Dopamine::Ink());
            std::wstring s = L"50m深潜 · 已专注 " + std::to_wstring(examMins) + L"m";
            sg.DrawString(s.c_str(), -1, f.get(), Gdiplus::PointF(6.0f, 4.0f), &br);
        });

    cleanCanvas.flush(g);
}

// ============================================================================
// 场景 2：雨夜图书馆 (RainyLibraryScene · 90m 全真模考舱)
// 3D 动态建模：Bocanada 透明磨砂亚克力心流碟机 (3D Clear Acrylic Flow Disc Drive)
// ============================================================================

ScenePalette RainyLibraryScene::getPalette() const {
    return {
        Dopamine::Cobalt(),
        Dopamine::Paper(),
        Dopamine::Tomato(),
        Dopamine::Sunny(),
        Dopamine::Lime(),
        Dopamine::Cobalt()
    };
}

void RainyLibraryScene::renderCollageLogo(Gdiplus::Graphics& g,
                                          const Gdiplus::RectF& rc,
                                          bool isActive,
                                          bool isHovered,
                                          float /*timeSec*/) const {
    float lift = isActive ? -3.0f : (isHovered ? -1.5f : 0.0f);
    drawCollageBadgeBase(g, rc, Dopamine::Cobalt(), Dopamine::Sunny(), isActive, isHovered);

    CollageArt::starburst(g, Gdiplus::PointF(rc.X + 20.0f, rc.Y + 22.0f + lift),
                          12.0f, 6.0f, 8, 10.0f, Dopamine::Lime(), Dopamine::Ink(), 1.4f);
    CollageArt::bubbleText(g, L"FLOW", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           19.0f, Gdiplus::PointF(rc.X + rc.Width * 0.56f, rc.Y + 24.0f + lift), 3.0f,
                           Dopamine::Sunny(), Gdiplus::Color(255, 255, 255, 255), 3.2f,
                           Dopamine::Ink(), Gdiplus::PointF(1.8f, 2.2f), rc.Width - 24.0f);

    drawBadgeCnSubtitle(g, rc, L"雨夜图书馆", isActive);
}

void RainyLibraryScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                            const Gdiplus::RectF& stageRc,
                                            float timeSec) const {
    CollageArt::halftone(g, stageRc, 26.0f, 1.8f, Gdiplus::Color(36, 255, 255, 255));

    Gdiplus::Pen rainPen(Gdiplus::Color(115, 255, 255, 255), 1.8f);
    rainPen.SetStartCap(Gdiplus::LineCapRound);
    rainPen.SetEndCap(Gdiplus::LineCapRound);
    for (int i = 0; i < 26; ++i) {
        float sp = 0.62f + (i % 5) * 0.13f;
        float pr = std::fmod(timeSec * sp + i * 0.29f, 1.0f);
        float sx = stageRc.X + std::fmod(i * 71.0f, stageRc.Width + 50.0f) - 15.0f;
        float x = sx - pr * 38.0f;
        float y = stageRc.Y + pr * stageRc.Height;
        g.DrawLine(&rainPen, x, y, x - 6.0f, y + 20.0f);
    }

    CollageArt::starburst(g, Gdiplus::PointF(stageRc.GetRight() - 68.0f, stageRc.Y + 118.0f),
                          32.0f, 15.0f, 9, timeSec * 12.0f,
                          Dopamine::Lime(), Dopamine::Ink(), 2.6f);
}

void RainyLibraryScene::renderHeroTotem(Gdiplus::Graphics& g,
                                        float centerX,
                                        float centerY,
                                        float scale,
                                        float timeSec,
                                        float /*doorOpen01*/,
                                        bool /*musicPlaying*/,
                                        const Scene3DMotion& motion) const {
    float shadowBreath = 1.0f - 0.05f * std::sin(timeSec * 2.1f);
    CollageArt::floorShadow(g, centerX, centerY + 128.0f * scale,
                            136.0f * scale * shadowBreath, 22.0f * scale * shadowBreath, 70);

    // 致敬视频 0:02：微微后仰斜置的 3D 透明亚克力硬盘/黑胶光驱舱！
    Camera3D cam = buildStage3DCamera(centerX, centerY + 2.0f * scale, scale * 1.05f,
                                      timeSec, 23.0f, 22.0f, 8.0f, motion);
    Studio3DCanvas canvas(cam);

    // 1. 背部铝金属底壳与绿色精密电路板 PCB
    canvas.addBox(Vec3(0.0f, 0.0f, -12.0f), Vec3(174.0f, 206.0f, 10.0f),
                  Gdiplus::Color(255, 198, 206, 218), 0.45f, 1.3f);
    canvas.addBox(Vec3(-12.0f, -56.0f, -4.5f), Vec3(136.0f, 68.0f, 5.0f),
                  Gdiplus::Color(255, 22, 118, 76), 0.25f, 0.9f);

    // 2. 内部高速旋转的 3D 金属银色光盘/磁盘碟片 + 中央轴承
    float discSpin = timeSec * (motion.timerRunning ? 210.0f : 78.0f) + motion.clickPulse * 160.0f;
    canvas.addCylinder(Vec3(0.0f, 20.0f, -2.0f), 68.0f, 68.0f, 5.0f, 2, 24,
                       Gdiplus::Color(255, 212, 218, 228), 0.62f, discSpin);
    canvas.addCylinder(Vec3(0.0f, 20.0f, 1.5f), 21.0f, 19.0f, 6.0f, 2, 18,
                       Gdiplus::Color(255, 242, 245, 250), 0.70f, -discSpin);

    // 碟片表面旋转激光反光扇面
    canvas.addSurfaceLayer(
        Vec3(-68.0f, 88.0f, 1.2f),
        Vec3( 68.0f, 88.0f, 1.2f),
        Vec3(-68.0f, -48.0f, 1.2f),
        136.0f, 136.0f, 0.5f,
        [discSpin](Gdiplus::Graphics& sg) {
            Gdiplus::GraphicsState st = sg.Save();
            sg.TranslateTransform(68.0f, 68.0f);
            sg.RotateTransform(discSpin);
            Gdiplus::Pen sheen(Gdiplus::Color(115, 255, 255, 255), 8.0f);
            sg.DrawArc(&sheen, -48.0f, -48.0f, 96.0f, 96.0f, 20.0f, 55.0f);
            sg.DrawArc(&sheen, -48.0f, -48.0f, 96.0f, 96.0f, 200.0f, 55.0f);
            sg.Restore(st);
        });

    // 3. 动态摆动寻道的 3D 金属磁头臂 + 呼吸闪烁的红色激光 LED 模块（完全还原视频 0:02 红灯！）
    float armDeg = 28.0f + std::sin(timeSec * (motion.timerRunning ? 4.8f : 2.0f)) * 9.0f;
    canvas.addBox(Vec3(-6.0f, -44.0f, 4.0f), Vec3(14.0f, 66.0f, 6.0f),
                  Gdiplus::Color(255, 226, 230, 238), 0.65f, 1.1f,
                  Vec3(0.0f, 0.0f, -armDeg), Vec3(-18.0f, -72.0f, 4.0f));
    canvas.addCylinder(Vec3(-18.0f, -72.0f, 5.0f), 12.0f, 12.0f, 8.0f, 2, 16,
                       Gdiplus::Color(255, 160, 166, 178), 0.6f);

    float ledPulse = 0.6f + 0.4f * std::sin(timeSec * 5.2f);
    Gdiplus::Color rubyLed(255, 255, static_cast<BYTE>(35 + 45 * ledPulse), static_cast<BYTE>(45 + 35 * ledPulse));
    canvas.addBox(Vec3(48.0f, -58.0f, 3.0f), Vec3(30.0f, 28.0f, 9.0f), rubyLed, 0.75f, 1.0f);
    // 底部金属卡扣接口
    canvas.addBox(Vec3(0.0f, -102.0f, 2.0f), Vec3(36.0f, 10.0f, 18.0f),
                  Gdiplus::Color(255, 235, 238, 245), 0.7f, 1.2f);

    // 4. 外层高透厚边 3D 磨砂亚克力保护盖（半透明体积渲染，完整透出内部旋转光盘与红灯！）
    canvas.addBox(Vec3(0.0f, 0.0f, 8.0f), Vec3(182.0f, 214.0f, 24.0f),
                  Gdiplus::Color(86, 236, 244, 255), 0.80f, 1.6f);

    // 5. 贴在亚克力透明前盖外表面的 Y2K 潮流模切贴纸（致敬视频 0:02 黄红叠字贴纸 + 黑白线框标！）
    int libMins = liveStats_.sceneMinutes[1];
    canvas.addSurfaceLayer(
        Vec3(-84.0f, 98.0f, 20.6f),
        Vec3( 84.0f, 98.0f, 20.6f),
        Vec3(-84.0f, -98.0f, 20.6f),
        252.0f, 294.0f, 4.0f,
        [libMins](Gdiplus::Graphics& sg) {
            // 左侧斜贴明黄红边街头贴纸条
            CollageArt::labelSticker(sg, Gdiplus::PointF(62.0f, 96.0f), L"FLOW 90M", -66.0f,
                                     Dopamine::Sunny(), Dopamine::Tomato(), 15.0f);
            // 右上黑白双线潮牌铭牌 "PURE STD"
            Gdiplus::RectF badge(108.0f, 44.0f, 126.0f, 54.0f);
            Gdiplus::SolidBrush wb(Gdiplus::Color(245, 255, 255, 255));
            Gdiplus::Pen inkP(Dopamine::Ink(), 3.0f);
            CollageArt::fillRound(sg, wb, badge, 12.0f);
            CollageArt::strokeRound(sg, inkP, badge, 12.0f);
            auto f1 = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 18.0f, Gdiplus::FontStyleBold);
            auto f2 = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.5f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush inkB(Dopamine::Ink());
            sg.DrawString(L"PURE 90M", -1, f1.get(), Gdiplus::PointF(badge.X + 12.0f, badge.Y + 5.0f), &inkB);
            std::wstring sub = L"已刷 " + std::to_wstring(libMins) + L"m ★";
            sg.DrawString(sub.c_str(), -1, f2.get(), Gdiplus::PointF(badge.X + 14.0f, badge.Y + 29.0f), &inkB);

            // 亚克力高光斜掠反光带
            Gdiplus::Pen glassHi(Gdiplus::Color(72, 255, 255, 255), 14.0f);
            sg.DrawLine(&glassHi, 18.0f, 16.0f, 92.0f, 268.0f);
        });

    canvas.flush(g);
}

// ============================================================================
// 场景 3：早咖自习舱 (AmberCafeScene · 25m 早咖快冲舱)
// 3D 动态建模：Bocanada 克莱因蓝镂空收纳箱 + 早咖冷萃罐 & 场记板套装 (3D Cobalt Crate)
// ============================================================================

ScenePalette AmberCafeScene::getPalette() const {
    return {
        Gdiplus::Color(255, 255, 214, 52),
        Dopamine::Paper(),
        Dopamine::Orange(),
        Dopamine::Kelly(),
        Dopamine::Pink(),
        Gdiplus::Color(255, 217, 95, 14)
    };
}

void AmberCafeScene::renderCollageLogo(Gdiplus::Graphics& g,
                                       const Gdiplus::RectF& rc,
                                       bool isActive,
                                       bool isHovered,
                                       float /*timeSec*/) const {
    float lift = isActive ? -3.0f : (isHovered ? -1.5f : 0.0f);
    drawCollageBadgeBase(g, rc, Dopamine::Sunny(), Dopamine::Tomato(), isActive, isHovered);

    Gdiplus::RectF chk(rc.X + 7.0f, rc.Y + 7.0f + lift, rc.Width - 14.0f, 28.0f);
    CollageArt::checker(g, chk, 7.0f, Gdiplus::Color(110, 22, 163, 92), Gdiplus::Color(80, 255, 255, 255));

    CollageArt::bubbleText(g, L"CAFE", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           19.0f, Gdiplus::PointF(rc.X + rc.Width * 0.5f, rc.Y + 24.0f + lift), -3.0f,
                           Dopamine::Tomato(), Gdiplus::Color(255, 255, 255, 255), 3.2f,
                           Dopamine::Ink(), Gdiplus::PointF(1.8f, 2.2f), rc.Width - 20.0f);

    drawBadgeCnSubtitle(g, rc, L"早咖自习舱", isActive);
}

void AmberCafeScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                         const Gdiplus::RectF& stageRc,
                                         float timeSec) const {
    CollageArt::checker(g, Gdiplus::RectF(stageRc.X, stageRc.Y, stageRc.Width, 34.0f),
                        17.0f, Dopamine::Kelly(180), Gdiplus::Color(180, 255, 250, 230));
    CollageArt::halftone(g, stageRc, 28.0f, 2.0f, Gdiplus::Color(36, 217, 95, 14));

    for (int i = 0; i < 6; ++i) {
        float pr = std::fmod(timeSec * 0.35f + i * 0.17f, 1.0f);
        float x = stageRc.X + stageRc.Width * 0.5f + std::sin(timeSec * 2.0f + i) * 34.0f;
        float y = stageRc.Y + stageRc.Height * 0.38f - pr * 110.0f;
        CollageArt::sparkle(g, Gdiplus::PointF(x, y), 7.0f * (1.0f - pr * 0.5f), Dopamine::Tomato(160));
    }
}

void AmberCafeScene::renderHeroTotem(Gdiplus::Graphics& g,
                                     float centerX,
                                     float centerY,
                                     float scale,
                                     float timeSec,
                                     float /*doorOpen01*/,
                                     bool /*musicPlaying*/,
                                     const Scene3DMotion& motion) const {
    float shadowBreath = 1.0f - 0.05f * std::sin(timeSec * 2.1f);
    CollageArt::floorShadow(g, centerX, centerY + 128.0f * scale,
                            144.0f * scale * shadowBreath, 24.0f * scale * shadowBreath, 62);

    // 致敬视频 0:05：3/4 等轴测克莱因蓝立体收纳箱，箱内满载早咖罐、场记板与相机块！
    Camera3D cam = buildStage3DCamera(centerX, centerY + 10.0f * scale, scale * 1.02f,
                                      timeSec, -34.0f, 25.0f, 0.0f, motion);
    Studio3DCanvas canvas(cam);

    Gdiplus::Color crateBlue(255, 64, 78, 236);
    Gdiplus::Color crateRib(255, 86, 102, 248);

    // 1. 真正四壁中空的 3D 克莱因蓝收纳箱体（后壁/底板在后层，箱内物件居中，前壁/右壁在前层包裹！）
    canvas.addBox(Vec3(0.0f, -54.0f, 0.0f),   Vec3(172.0f, 10.0f, 152.0f), crateBlue, 0.25f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -34.0f);
    canvas.addBox(Vec3(0.0f, -12.0f, -71.0f), Vec3(172.0f, 76.0f, 10.0f),  crateBlue, 0.22f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -32.0f); // 后壁
    canvas.addBox(Vec3(-81.0f, -12.0f, 0.0f), Vec3(10.0f, 76.0f, 142.0f),  crateBlue, 0.22f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -30.0f); // 左壁

    // 2. 箱内满载的 3 件动态起伏 3D 潮玩物件（致敬视频 0:05 FRESH CONTENT 收纳箱！）
    float hop1 = std::sin(timeSec * (motion.timerRunning ? 4.5f : 2.2f)) * 4.5f + motion.clickPulse * 10.0f;
    float hop2 = std::cos(timeSec * (motion.timerRunning ? 4.5f : 2.2f)) * 4.0f + motion.clickPulse * 8.0f;

    // (a) 后排：黑白斜纹开合场记板 + 单词闪卡盒
    canvas.addBox(Vec3(12.0f, 30.0f, -36.0f), Vec3(96.0f, 62.0f, 8.0f),
                  Gdiplus::Color(255, 28, 30, 38), 0.25f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -10.0f);
    float clapDeg = 9.0f + 9.0f * std::fabs(std::sin(timeSec * 2.6f));
    canvas.addBox(Vec3(12.0f, 68.0f, -36.0f), Vec3(96.0f, 12.0f, 8.0f),
                  Gdiplus::Color(255, 242, 244, 248), 0.35f, 1.2f,
                  Vec3(0.0f, 0.0f, clapDeg), Vec3(-36.0f, 62.0f, -36.0f), -8.0f);
    canvas.addBox(Vec3(-28.0f, 32.0f, -14.0f), Vec3(56.0f, 64.0f, 10.0f),
                  Gdiplus::Color(255, 48, 38, 34), 0.30f, 1.2f, Vec3(0.0f, 8.0f, -6.0f), Vec3(0,0,0), -5.0f);

    // (b) 右中：倾斜的 3D 琥珀早咖冷萃罐 + 黑色立体瓶盖
    Vec3 canCenter(26.0f, 18.0f + hop1, 4.0f);
    Vec3 canTilt(10.0f, -10.0f, -22.0f);
    canvas.addCylinder(canCenter, 29.0f, 29.0f, 80.0f, 1, 20,
                       Gdiplus::Color(255, 238, 194, 92), 0.42f, 0.0f, canTilt, 0.0f);
    canvas.addCylinder(canCenter + Vec3(13.0f, 35.0f, -5.0f), 19.0f, 19.0f, 16.0f, 1, 16,
                       Gdiplus::Color(255, 28, 30, 36), 0.55f, 0.0f, canTilt, 2.0f);

    // (c) 左前：奶黄色 3D 复古方块相机/计时器 + 黑色镜头圆筒
    Vec3 camBox(-30.0f, 12.0f + hop2, 18.0f);
    canvas.addBox(camBox, Vec3(64.0f, 50.0f, 40.0f), Gdiplus::Color(255, 238, 202, 98), 0.36f, 1.2f);
    canvas.addBox(camBox + Vec3(0.0f, 30.0f, 0.0f), Vec3(34.0f, 14.0f, 18.0f),
                  Gdiplus::Color(255, 28, 30, 36), 0.50f, 1.2f);
    canvas.addCylinder(camBox + Vec3(-2.0f, 2.0f, 23.0f), 13.0f, 13.0f, 10.0f, 2, 16,
                       Gdiplus::Color(255, 26, 28, 34), 0.55f);

    // 前壁与右壁 + 加强筋（完整包裹箱内物件下半部）
    canvas.addBox(Vec3( 81.0f, -12.0f, 0.0f),  Vec3(10.0f, 76.0f, 142.0f), crateBlue, 0.30f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), 26.0f); // 右壁
    canvas.addBox(Vec3(0.0f, -12.0f,  71.0f),  Vec3(172.0f, 76.0f, 10.0f), crateBlue, 0.32f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), 28.0f); // 前壁
    canvas.addBox(Vec3(0.0f, 22.0f,  74.0f),   Vec3(176.0f, 12.0f, 6.0f),  crateRib,  0.40f, 1.1f, Vec3(0,0,0), Vec3(0,0,0), 30.0f);
    canvas.addBox(Vec3(84.0f, 22.0f, 0.0f),    Vec3(6.0f, 12.0f, 156.0f),  crateRib,  0.40f, 1.1f, Vec3(0,0,0), Vec3(0,0,0), 30.0f);

    // 3. 收纳箱前壁与右侧壁 3D 透视街头贴纸铭牌
    int cafeMins = liveStats_.sceneMinutes[2];
    canvas.addSurfaceLayer(
        Vec3(-74.0f, 10.0f, 76.5f),
        Vec3( 74.0f, 10.0f, 76.5f),
        Vec3(-74.0f, -44.0f, 76.5f),
        296.0f, 108.0f, 34.0f,
        [cafeMins](Gdiplus::Graphics& sg) {
            CollageArt::labelSticker(sg, Gdiplus::PointF(148.0f, 56.0f),
                                     L"CAFE 25M · 早咖 " + std::to_wstring(cafeMins) + L"m",
                                     0.0f, Dopamine::Tomato(), Gdiplus::Color(255, 255, 255, 255), 16.5f);
        });

    canvas.addSurfaceLayer(
        Vec3(86.5f, 12.0f,  64.0f),
        Vec3(86.5f, 12.0f, -64.0f),
        Vec3(86.5f, -44.0f, 64.0f),
        256.0f, 112.0f, 34.0f,
        [](Gdiplus::Graphics& sg) {
            CollageArt::labelSticker(sg, Gdiplus::PointF(128.0f, 56.0f),
                                     L"FRESH MIND ★", -5.0f, Dopamine::Sunny(), Dopamine::Ink(), 16.5f);
        });

    canvas.flush(g);
}

// ============================================================================
// 场景 4：绿植储物柜 (ForestBonsaiScene · 40m 记忆复盘舱)
// 3D 动态建模：Bocanada 金属登山扣 + 3D 摆动花朵软胶牌与 U 盘钥匙串 (3D Carabiner Keychain)
// ============================================================================

ScenePalette ForestBonsaiScene::getPalette() const {
    return {
        Dopamine::Locker(),
        Dopamine::Paper(),
        Dopamine::Pink(),
        Dopamine::Lime(),
        Dopamine::Sunny(),
        Dopamine::Kelly()
    };
}

void ForestBonsaiScene::renderCollageLogo(Gdiplus::Graphics& g,
                                          const Gdiplus::RectF& rc,
                                          bool isActive,
                                          bool isHovered,
                                          float /*timeSec*/) const {
    float lift = isActive ? -3.0f : (isHovered ? -1.5f : 0.0f);
    drawCollageBadgeBase(g, rc, Dopamine::Locker(), Dopamine::Pink(), isActive, isHovered);

    CollageArt::sparkle(g, Gdiplus::PointF(rc.X + 16.0f, rc.Y + 18.0f + lift), 7.5f, Dopamine::Lime());
    CollageArt::bubbleText(g, L"CLUB", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           19.0f, Gdiplus::PointF(rc.X + rc.Width * 0.54f, rc.Y + 24.0f + lift), -2.0f,
                           Dopamine::Pink(), Gdiplus::Color(255, 255, 255, 255), 3.2f,
                           Dopamine::Ink(), Gdiplus::PointF(1.8f, 2.2f), rc.Width - 22.0f);

    drawBadgeCnSubtitle(g, rc, L"绿植储物柜", isActive);
}

void ForestBonsaiScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                            const Gdiplus::RectF& stageRc,
                                            float timeSec) const {
    Gdiplus::Pen louverPen(Gdiplus::Color(55, 10, 40, 24), 3.0f);
    louverPen.SetStartCap(Gdiplus::LineCapRound);
    louverPen.SetEndCap(Gdiplus::LineCapRound);
    for (int i = 0; i < 5; ++i) {
        float y = stageRc.Y + 70.0f + i * 11.0f;
        g.DrawLine(&louverPen, stageRc.X + 28.0f, y, stageRc.X + 96.0f, y);
        g.DrawLine(&louverPen, stageRc.GetRight() - 96.0f, y, stageRc.GetRight() - 28.0f, y);
    }

    for (int i = 0; i < 10; ++i) {
        float t = timeSec * 0.5f + i * 0.9f;
        float x = stageRc.X + stageRc.Width * (0.12f + 0.76f * std::fmod(i * 0.21f + 0.03f * std::sin(t), 1.0f));
        float y = stageRc.Y + stageRc.Height * (0.20f + 0.60f * std::fmod(i * 0.29f + timeSec * 0.018f, 1.0f));
        CollageArt::sparkle(g, Gdiplus::PointF(x, y), 6.0f, Dopamine::Lime(150));
    }
}

void ForestBonsaiScene::renderHeroTotem(Gdiplus::Graphics& g,
                                        float centerX,
                                        float centerY,
                                        float scale,
                                        float timeSec,
                                        float /*doorOpen01*/,
                                        bool /*musicPlaying*/,
                                        const Scene3DMotion& motion) const {
    float shadowBreath = 1.0f - 0.06f * std::sin(timeSec * 2.3f);
    CollageArt::floorShadow(g, centerX, centerY + 130.0f * scale,
                            126.0f * scale * shadowBreath, 20.0f * scale * shadowBreath, 58);

    // 致敬视频 0:04：真实钟摆物理摆动的 3D 金属登山扣 + 蓝色 U 盘 + 储物柜绿钥匙 + 立体花朵吊牌！
    float swingRoll = std::sin(timeSec * (motion.timerRunning ? 3.2f : 1.9f)) * 7.5f + motion.clickPulse * 18.0f;
    Camera3D cam = buildStage3DCamera(centerX, centerY + 2.0f * scale, scale * 1.04f,
                                      timeSec, -20.0f, 16.0f, swingRoll, motion);
    Studio3DCanvas canvas(cam);

    Gdiplus::Color gunMetal(255, 58, 66, 76);
    Gdiplus::Color brightChrome(255, 224, 230, 238);

    // 1. 顶部一体无缝衔接的 3D 枪灰金属椭圆形登山扣 + 中央金属钥匙圆环（完全还原视频 0:04！）
    canvas.addTorusRing(Vec3(-26.0f, 84.0f, -2.0f), 32.0f, 7.0f, 20, gunMetal, Vec3(10.0f, 14.0f, -35.0f));
    canvas.addBox(Vec3(-14.0f, 74.0f, 1.0f), Vec3(40.0f, 5.5f, 5.5f), brightChrome, 0.75f, 0.9f, Vec3(0.0f, 0.0f, -48.0f));
    canvas.addTorusRing(Vec3(-2.0f, 48.0f, 4.0f), 22.0f, 4.0f, 18, brightChrome, Vec3(18.0f, 12.0f, 0.0f));

    // 2. 右侧挂件：连接在银色圆环上的美式储物柜鼠尾草绿 3D 钥匙
    Vec3 keyPivot(16.0f, 44.0f, 2.0f);
    Vec3 keyEuler(10.0f, -14.0f, -18.0f);
    canvas.addCylinder(Vec3(32.0f, 42.0f, 0.0f), 20.0f, 20.0f, 9.0f, 2, 16,
                       Gdiplus::Color(255, 134, 174, 126), 0.35f, 0.0f, keyEuler);
    canvas.addBox(Vec3(66.0f, 34.0f, -2.0f), Vec3(42.0f, 10.0f, 4.5f), brightChrome, 0.70f, 1.1f, keyEuler, keyPivot);

    // 3. 左侧挂件：连接在圆环上的克莱因蓝 3D 学习资料 U 盘（蓝立体外壳 + 金属银 USB-A 插头）
    Vec3 usbPivot(-14.0f, 34.0f, 8.0f);
    Vec3 usbEuler(8.0f, 16.0f, -32.0f);
    canvas.addBox(Vec3(-36.0f, 10.0f, 14.0f), Vec3(36.0f, 46.0f, 22.0f),
                  Gdiplus::Color(255, 76, 104, 246), 0.45f, 1.3f, usbEuler, usbPivot, 6.0f);
    canvas.addBox(Vec3(-52.0f, -18.0f, 16.0f), Vec3(24.0f, 22.0f, 13.0f),
                  brightChrome, 0.70f, 1.2f, usbEuler, usbPivot, 4.0f);

    // 4. 主角挂件：厚达 20px 的芭比粉撞明黄 3D 立体太阳花软胶潮牌吊坠！
    Vec3 charmC(14.0f, -40.0f, 10.0f);
    Gdiplus::Color petalPink(255, 232, 96, 174);
    Gdiplus::Color goldLetter(255, 238, 198, 52);

    // 10 瓣 3D 厚花瓣围绕中心排布 + 中央前层立体圆芯（圆芯正偏置消除花瓣内接边线！）
    for (int p = 0; p < 10; ++p) {
        float ang = p * 36.0f * 3.14159265f / 180.0f;
        Vec3 pPos = charmC + Vec3(std::cos(ang) * 40.0f, std::sin(ang) * 40.0f, 0.0f);
        canvas.addCylinder(pPos, 18.0f, 18.0f, 18.0f, 2, 12, petalPink, 0.35f, 0.0f, Vec3(0,0,0), 0.0f);
    }
    canvas.addCylinder(charmC, 43.0f, 43.0f, 19.5f, 2, 22, petalPink, 0.36f, 0.0f, Vec3(0,0,0), 10.0f);
    canvas.addCylinder(charmC + Vec3(-8.0f, 56.0f, 0.0f), 9.0f, 9.0f, 14.0f, 2, 12, petalPink, 0.35f);
    canvas.addTorusRing(Vec3(3.0f, 26.0f, 8.0f), 9.0f, 2.8f, 12, brightChrome, Vec3(0.0f, 70.0f, 12.0f));

    // 花朵正面的 3D 立体金色浮雕环字与本舱专注数据
    int groveMins = liveStats_.sceneMinutes[3];
    canvas.addSurfaceLayer(
        charmC + Vec3(-52.0f, 52.0f, 10.6f),
        charmC + Vec3( 52.0f, 52.0f, 10.6f),
        charmC + Vec3(-52.0f, -52.0f, 10.6f),
        208.0f, 208.0f, 16.0f,
        [goldLetter, groveMins](Gdiplus::Graphics& sg) {
            Gdiplus::Pen goldRing(goldLetter, 18.0f);
            sg.DrawEllipse(&goldRing, 32.0f, 32.0f, 144.0f, 144.0f);
            Gdiplus::Pen inkRing(Dopamine::Ink(), 2.8f);
            sg.DrawEllipse(&inkRing, 23.0f, 23.0f, 162.0f, 162.0f);
            sg.DrawEllipse(&inkRing, 41.0f, 41.0f, 126.0f, 126.0f);

            auto f1 = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 24.0f, Gdiplus::FontStyleBold);
            auto f2 = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 18.0f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
            Gdiplus::SolidBrush inkBr(Dopamine::Ink());
            Gdiplus::StringFormat cFmt;
            cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
            cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

            sg.DrawString(L"40M", -1, f1.get(), Gdiplus::RectF(44.0f, 66.0f, 120.0f, 38.0f), &cFmt, &whiteBr);
            std::wstring sub = std::to_wstring(groveMins) + L"m ♥";
            sg.DrawString(sub.c_str(), -1, f2.get(), Gdiplus::RectF(44.0f, 102.0f, 120.0f, 32.0f), &cFmt, &inkBr);
        });

    canvas.flush(g);
}

// ============================================================================
// 场景 5：五月天 · MojoFamily 音乐小木屋 (MaydayCabinScene)
// 3D 动态建模：三维立体可旋转推门森林音乐木屋 + MojoFamily 荧光棒派对
// ============================================================================

ScenePalette MaydayCabinScene::getPalette() const {
    return {
        Gdiplus::Color(255, 24, 68, 214),
        Gdiplus::Color(255, 255, 246, 228),
        Gdiplus::Color(255, 255, 122, 26),
        Dopamine::Pink(),
        Dopamine::Sunny(),
        Gdiplus::Color(255, 30, 94, 255)
    };
}

void MaydayCabinScene::renderCollageLogo(Gdiplus::Graphics& g,
                                         const Gdiplus::RectF& rc,
                                         bool isActive,
                                         bool isHovered,
                                         float timeSec) const {
    float lift = isActive ? -3.0f : (isHovered ? -1.5f : 0.0f);
    drawCollageBadgeBase(g, rc, Gdiplus::Color(255, 28, 84, 238), Dopamine::Sunny(), isActive, isHovered);

    Gdiplus::PointF roof[3] = {
        Gdiplus::PointF(rc.X + 21.0f, rc.Y + 9.0f + lift),
        Gdiplus::PointF(rc.X + 8.0f,  rc.Y + 21.0f + lift),
        Gdiplus::PointF(rc.X + 34.0f, rc.Y + 21.0f + lift)
    };
    Gdiplus::SolidBrush roofBr(Dopamine::Tomato());
    g.FillPolygon(&roofBr, roof, 3);
    Gdiplus::SolidBrush wallBr(Gdiplus::Color(255, 232, 168, 96));
    g.FillRectangle(&wallBr, rc.X + 12.0f, rc.Y + 21.0f + lift, 18.0f, 13.0f);

    drawMiniVinyl(g, rc.GetRight() - 16.0f, rc.Y + 18.0f + lift, 7.5f, Dopamine::Pink());
    CollageArt::sparkle(g, Gdiplus::PointF(rc.GetRight() - 14.0f, rc.Y + 32.0f + lift),
                        4.5f + std::sin(timeSec * 3.0f), Dopamine::Sunny());

    CollageArt::bubbleText(g, L"5525", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           19.0f, Gdiplus::PointF(rc.X + rc.Width * 0.54f, rc.Y + 24.0f + lift), -4.0f,
                           Dopamine::Sunny(), Gdiplus::Color(255, 255, 255, 255), 3.2f,
                           Dopamine::Ink(), Gdiplus::PointF(1.8f, 2.2f), rc.Width - 32.0f);

    drawBadgeCnSubtitle(g, rc, L"五月天音乐屋", isActive);
}

void MaydayCabinScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                           const Gdiplus::RectF& stageRc,
                                           float timeSec) const {
    CollageArt::halftone(g, stageRc, 30.0f, 1.6f, Gdiplus::Color(35, 135, 195, 255));

    Gdiplus::Pen wirePen(Gdiplus::Color(140, 20, 25, 45), 2.0f);
    float yWire = stageRc.Y + 56.0f;
    g.DrawBezier(&wirePen,
                 Gdiplus::PointF(stageRc.X, yWire - 10.0f),
                 Gdiplus::PointF(stageRc.X + stageRc.Width * 0.33f, yWire + 18.0f),
                 Gdiplus::PointF(stageRc.X + stageRc.Width * 0.67f, yWire + 18.0f),
                 Gdiplus::PointF(stageRc.GetRight(), yWire - 10.0f));

    const Gdiplus::Color bulbCols[4] = {Dopamine::Sunny(), Dopamine::Pink(), Dopamine::Sky(), Dopamine::Lime()};
    for (int i = 1; i <= 9; ++i) {
        float t = i / 10.0f;
        float bx = stageRc.X + stageRc.Width * t;
        float sag = 4.0f * t * (1.0f - t);
        float by = (yWire - 10.0f) + sag * 22.0f;
        float pulse = 0.7f + 0.3f * std::sin(timeSec * 3.2f + i * 0.9f);
        Gdiplus::Color c = bulbCols[i % 4];
        Gdiplus::SolidBrush glow(Gdiplus::Color(static_cast<BYTE>(75 * pulse), c.GetR(), c.GetG(), c.GetB()));
        g.FillEllipse(&glow, bx - 11.0f, by - 7.0f, 22.0f, 22.0f);
        Gdiplus::SolidBrush bulb(c);
        g.FillEllipse(&bulb, bx - 5.0f, by - 2.0f, 10.0f, 12.0f);
    }

    for (int i = 0; i < 8; ++i) {
        float pr = std::fmod(timeSec * 0.28f + i * 0.13f, 1.0f);
        float x = stageRc.X + stageRc.Width * (0.10f + 0.80f * std::fmod(i * 0.37f, 1.0f)) +
                  std::sin(timeSec * 1.8f + i) * 10.0f;
        float y = stageRc.GetBottom() - 120.0f - pr * (stageRc.Height * 0.55f);
        if (i % 2 == 0) {
            CollageArt::icon(g, CollageArt::Icon::Note, Gdiplus::RectF(x, y, 18.0f, 18.0f),
                             Dopamine::Sunny(static_cast<BYTE>(190 * (1.0f - pr * 0.6f))), 2.0f);
        } else {
            CollageArt::sparkle(g, Gdiplus::PointF(x, y), 7.0f, Dopamine::Sky(180));
        }
    }
}

void MaydayCabinScene::drawMojoBuddy(Gdiplus::Graphics& g,
                                     float cx,
                                     float cy,
                                     float s,
                                     const Gdiplus::Color& bodyCol,
                                     const Gdiplus::Color& cheekCol,
                                     int buddyKind,
                                     float bounce) {
    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(cx, cy + bounce);
    g.ScaleTransform(s, s);

    Gdiplus::Pen ink(Dopamine::Ink(), 2.6f);
    Gdiplus::SolidBrush bodyBr(bodyCol);
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));

    Gdiplus::Pen whiteSticker(Gdiplus::Color(255, 255, 255, 255), 7.0f);
    whiteSticker.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawEllipse(&whiteSticker, -26.0f, -24.0f, 52.0f, 48.0f);

    if (buddyKind == 0) {
        g.FillEllipse(&bodyBr, -24.0f, -32.0f, 16.0f, 16.0f);
        g.DrawEllipse(&ink, -24.0f, -32.0f, 16.0f, 16.0f);
        g.FillEllipse(&bodyBr, 8.0f, -32.0f, 16.0f, 16.0f);
        g.DrawEllipse(&ink, 8.0f, -32.0f, 16.0f, 16.0f);
    } else if (buddyKind == 1) {
        CollageArt::fillRound(g, bodyBr, Gdiplus::RectF(-18.0f, -44.0f, 12.0f, 26.0f), 6.0f);
        CollageArt::strokeRound(g, ink, Gdiplus::RectF(-18.0f, -44.0f, 12.0f, 26.0f), 6.0f);
        CollageArt::fillRound(g, bodyBr, Gdiplus::RectF(6.0f, -44.0f, 12.0f, 26.0f), 6.0f);
        CollageArt::strokeRound(g, ink, Gdiplus::RectF(6.0f, -44.0f, 12.0f, 26.0f), 6.0f);
    } else {
        Gdiplus::SolidBrush crownYellow(Dopamine::Sunny());
        Gdiplus::PointF cr[5] = {
            Gdiplus::PointF(-12.0f, -22.0f), Gdiplus::PointF(-8.0f, -36.0f),
            Gdiplus::PointF(0.0f, -27.0f),   Gdiplus::PointF(8.0f, -36.0f),
            Gdiplus::PointF(12.0f, -22.0f)
        };
        g.FillPolygon(&crownYellow, cr, 5);
        g.DrawPolygon(&ink, cr, 5);
    }

    g.FillEllipse(&bodyBr, -26.0f, -24.0f, 52.0f, 48.0f);
    g.DrawEllipse(&ink, -26.0f, -24.0f, 52.0f, 48.0f);

    Gdiplus::Pen bandPen(Dopamine::Tomato(), 3.5f);
    g.DrawArc(&bandPen, -28.0f, -28.0f, 56.0f, 44.0f, 185.0f, 170.0f);
    Gdiplus::SolidBrush cupBr(Dopamine::Tomato());
    CollageArt::fillRound(g, cupBr, Gdiplus::RectF(-31.0f, -10.0f, 9.0f, 18.0f), 4.0f);
    CollageArt::strokeRound(g, ink, Gdiplus::RectF(-31.0f, -10.0f, 9.0f, 18.0f), 4.0f);
    CollageArt::fillRound(g, cupBr, Gdiplus::RectF(22.0f, -10.0f, 9.0f, 18.0f), 4.0f);
    CollageArt::strokeRound(g, ink, Gdiplus::RectF(22.0f, -10.0f, 9.0f, 18.0f), 4.0f);

    Gdiplus::SolidBrush eyeBr(Dopamine::Ink());
    g.FillEllipse(&eyeBr, -12.0f, -7.0f, 5.5f, 6.5f);
    g.FillEllipse(&eyeBr, 6.5f, -7.0f, 5.5f, 6.5f);
    g.FillEllipse(&whiteBr, -10.5f, -6.0f, 2.2f, 2.2f);
    g.FillEllipse(&whiteBr, 8.0f, -6.0f, 2.2f, 2.2f);

    Gdiplus::SolidBrush chkBr(cheekCol);
    g.FillEllipse(&chkBr, -19.0f, 0.0f, 8.0f, 5.5f);
    g.FillEllipse(&chkBr, 11.0f, 0.0f, 8.0f, 5.5f);

    g.DrawArc(&ink, -5.0f, -2.0f, 10.0f, 8.0f, 15.0f, 150.0f);

    Gdiplus::Pen glowAura(Gdiplus::Color(120, 56, 189, 248), 8.0f);
    glowAura.SetStartCap(Gdiplus::LineCapRound);
    glowAura.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&glowAura, 22.0f, 10.0f, 34.0f, -12.0f);

    Gdiplus::Pen stickCore(Gdiplus::Color(255, 186, 230, 253), 4.0f);
    stickCore.SetStartCap(Gdiplus::LineCapRound);
    stickCore.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&stickCore, 22.0f, 10.0f, 34.0f, -12.0f);

    g.Restore(st);
}

void MaydayCabinScene::renderHeroTotem(Gdiplus::Graphics& g,
                                       float centerX,
                                       float centerY,
                                       float scale,
                                       float timeSec,
                                       float doorOpen01,
                                       bool musicPlaying,
                                       const Scene3DMotion& motion) const {
    float openEase = CollageArt::easeInOutCubic(doorOpen01);
    float zoom = scale * (1.0f + 0.08f * openEase);
    CollageArt::floorShadow(g, centerX, centerY + 132.0f * scale, 156.0f * scale, 24.0f * scale, 68);

    // 门外为富有立体建筑模型感的 3/4 视角小木屋，推开门时平滑转向正景拉近迎宾！
    float baseYaw   = -21.0f * (1.0f - 0.65f * openEase);
    float basePitch = 15.0f * (1.0f - 0.55f * openEase);
    Camera3D cam = buildStage3DCamera(centerX, centerY + 6.0f * scale, zoom * 0.96f,
                                      timeSec, baseYaw, basePitch, 0.0f, motion);
    Studio3DCanvas canvas(cam);

    Gdiplus::Color cedarWood(255, 204, 134, 72);
    Gdiplus::Color deckWood(255, 136, 78, 36);
    Gdiplus::Color roofRed(255, 238, 66, 54);
    Gdiplus::Color warmGlow(255, 255, 236, 172);

    // 1. 3D 木廊地台 + 3D 雪松原木屋体 + 侧墙发光暖窗
    canvas.addBox(Vec3(0.0f, -94.0f, 8.0f), Vec3(236.0f, 16.0f, 162.0f), deckWood, 0.25f, 1.3f, Vec3(0,0,0), Vec3(0,0,0), -18.0f);
    canvas.addBox(Vec3(0.0f, -16.0f, 0.0f), Vec3(204.0f, 140.0f, 128.0f), cedarWood, 0.26f, 1.4f, Vec3(0,0,0), Vec3(0,0,0), -12.0f);
    canvas.addBox(Vec3(103.0f, -6.0f, 0.0f), Vec3(4.0f, 44.0f, 46.0f), warmGlow, 0.55f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -8.0f);
    canvas.addBox(Vec3(-103.0f, -6.0f, 0.0f), Vec3(4.0f, 44.0f, 46.0f), warmGlow, 0.55f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -8.0f);

    // 2. 3D 双坡厚檐红屋顶 + 砖红小烟囱 + 三角山墙（精准贴合山墙坡度，消除穿模！）
    canvas.addBox(Vec3(64.0f, 96.0f, -24.0f), Vec3(26.0f, 40.0f, 26.0f), Gdiplus::Color(255, 168, 86, 62), 0.2f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), 12.0f);
    Vec3 gFrontL(-102.0f, 54.0f, 64.0f), gFrontR(102.0f, 54.0f, 64.0f), gFrontTop(0.0f, 122.0f, 64.0f);
    Vec3 gBackL(-102.0f, 54.0f, -64.0f), gBackR(102.0f, 54.0f, -64.0f), gBackTop(0.0f, 122.0f, -64.0f);
    canvas.addQuad(gFrontL, gFrontR, gFrontTop, gFrontTop, cedarWood, 0.26f, 1.2f, false, -6.0f);
    canvas.addQuad(gBackR, gBackL, gBackTop, gBackTop, cedarWood, 0.22f, 1.2f, false, -14.0f);
    // 左右厚屋顶斜板（沿山墙斜坡 (-122,45) -> (0,126) 严丝合缝盖在山墙上方）
    canvas.addBox(Vec3(-60.0f, 87.0f, 0.0f), Vec3(144.0f, 11.0f, 146.0f), roofRed, 0.35f, 1.3f, Vec3(0.0f, 0.0f, 33.7f), Vec3(-60.0f, 87.0f, 0.0f), 14.0f);
    canvas.addBox(Vec3( 60.0f, 87.0f, 0.0f), Vec3(144.0f, 11.0f, 146.0f), roofRed, 0.35f, 1.3f, Vec3(0.0f, 0.0f, -33.7f), Vec3( 60.0f, 87.0f, 0.0f), 14.0f);

    // 阁楼 "MAYDAY" 3D 贴面牌匾（置于前山墙正前方）
    canvas.addSurfaceLayer(
        Vec3(-68.0f, 94.0f, 66.0f),
        Vec3( 68.0f, 94.0f, 66.0f),
        Vec3(-68.0f, 54.0f, 66.0f),
        204.0f, 60.0f, 22.0f,
        [](Gdiplus::Graphics& sg) {
            CollageArt::bubbleText(sg, L"MAYDAY", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                                   30.0f, Gdiplus::PointF(102.0f, 30.0f), -2.0f,
                                   Dopamine::Sunny(), Gdiplus::Color(255, 255, 255, 255), 4.8f,
                                   Dopamine::Ink(), Gdiplus::PointF(2.8f, 3.2f));
        });

    // 3. 正面音乐室门洞与推门后的 MojoFamily 3D 贴面舞台
    float doorHalfW = 46.0f + 42.0f * openEase;
    canvas.addSurfaceLayer(
        Vec3(-98.0f, 48.0f, 64.8f),
        Vec3( 98.0f, 48.0f, 64.8f),
        Vec3(-98.0f, -86.0f, 64.8f),
        392.0f, 268.0f, 2.0f,
        [openEase, doorHalfW, musicPlaying, timeSec](Gdiplus::Graphics& sg) {
            Gdiplus::Pen boldInk(Dopamine::Ink(), 3.2f);
            // 左右暖窗与五月天歌曲贴纸
            if (openEase < 0.7f) {
                Gdiplus::SolidBrush winBr(Gdiplus::Color(255, 255, 236, 178));
                Gdiplus::RectF lw(18.0f, 38.0f, 56.0f, 68.0f);
                Gdiplus::RectF rw(318.0f, 38.0f, 56.0f, 68.0f);
                CollageArt::fillRound(sg, winBr, lw, 12.0f);
                CollageArt::strokeRound(sg, boldInk, lw, 12.0f);
                CollageArt::fillRound(sg, winBr, rw, 12.0f);
                CollageArt::strokeRound(sg, boldInk, rw, 12.0f);
                CollageArt::labelSticker(sg, Gdiplus::PointF(46.0f, 152.0f), L"倔强 ★", -8.0f,
                                         Dopamine::Sunny(), Dopamine::Ink(), 15.0f);
                CollageArt::labelSticker(sg, Gdiplus::PointF(346.0f, 152.0f), L"知足 ♥", 8.0f,
                                         Dopamine::Pink(), Gdiplus::Color(255, 255, 255, 255), 15.0f);
            }

            // 室内音乐派对空间
            float rw = doorHalfW * 4.0f;
            Gdiplus::RectF roomRc(196.0f - rw * 0.5f, 24.0f, rw, 236.0f);
            Gdiplus::GraphicsState rst = sg.Save();
            Gdiplus::GraphicsPath clip;
            CollageArt::addRoundRect(clip, roomRc, 16.0f);
            sg.SetClip(&clip, Gdiplus::CombineModeIntersect);

            Gdiplus::LinearGradientBrush roomBg(
                Gdiplus::PointF(0.0f, roomRc.Y), Gdiplus::PointF(0.0f, roomRc.GetBottom()),
                Gdiplus::Color(255, 255, 246, 218), Gdiplus::Color(255, 246, 206, 146));
            sg.FillRectangle(&roomBg, roomRc);

            CollageArt::labelSticker(sg, Gdiplus::PointF(126.0f, 62.0f), L"干杯!", -6.0f,
                                     Dopamine::Cobalt(), Gdiplus::Color(255, 255, 255, 255), 14.0f);
            CollageArt::labelSticker(sg, Gdiplus::PointF(266.0f, 62.0f), L"5525", 7.0f,
                                     Dopamine::Pink(), Gdiplus::Color(255, 255, 255, 255), 14.0f);

            // 旋转黑胶唱机
            float spin = musicPlaying ? std::fmod(timeSec * 145.0f, 360.0f) : 0.0f;
            Gdiplus::SolidBrush playerBox(Dopamine::Tomato());
            CollageArt::fillRound(sg, playerBox, Gdiplus::RectF(152.0f, 108.0f, 88.0f, 52.0f), 10.0f);
            CollageArt::strokeRound(sg, boldInk, Gdiplus::RectF(152.0f, 108.0f, 88.0f, 52.0f), 10.0f);
            Gdiplus::GraphicsState vst = sg.Save();
            sg.TranslateTransform(196.0f, 104.0f);
            sg.RotateTransform(spin);
            drawMiniVinyl(sg, 0.0f, 0.0f, 28.0f, Dopamine::Sunny());
            sg.Restore(vst);

            // 动态均衡器
            for (int b = 0; b < 7; ++b) {
                float eqH = musicPlaying
                    ? (12.0f + 22.0f * (0.5f + 0.5f * std::sin(timeSec * 8.5f + b * 1.1f)))
                    : 8.0f;
                float bx = 160.0f + b * 11.0f;
                Gdiplus::SolidBrush eqBr((b % 2 == 0) ? Dopamine::Cobalt() : Dopamine::Sunny());
                CollageArt::fillRound(sg, eqBr, Gdiplus::RectF(bx, 242.0f - eqH, 7.5f, eqH), 3.5f);
            }

            float bL = musicPlaying ? std::sin(timeSec * 6.5f) * 7.0f : std::sin(timeSec * 2.0f) * 2.5f;
            float bR = musicPlaying ? std::cos(timeSec * 6.5f) * 7.0f : std::cos(timeSec * 2.0f) * 2.5f;
            drawMojoBuddy(sg, 104.0f, 186.0f, 1.35f, Gdiplus::Color(255, 255, 245, 225), Dopamine::Pink(190), 0, bL);
            drawMojoBuddy(sg, 288.0f, 188.0f, 1.32f, Gdiplus::Color(255, 186, 232, 255), Dopamine::Tomato(170), 2, bR);

            sg.Restore(rst);
            CollageArt::strokeRound(sg, boldInk, roomRc, 16.0f);
        });

    // 4. 真正绕左侧 3D 门轴向屋内旋转推开的厚实木门 (3D Hinged Wooden Door!)
    if (openEase < 0.96f) {
        float doorAngleY = openEase * 105.0f;
        Vec3 hinge(-doorHalfW, -20.0f, 65.5f);
        canvas.addBox(Vec3(0.0f, -20.0f, 66.5f), Vec3(doorHalfW * 2.0f, 130.0f, 8.0f),
                      Gdiplus::Color(255, 134, 74, 34), 0.30f, 1.4f,
                      Vec3(0.0f, doorAngleY, 0.0f), hinge, 18.0f);

        if (openEase < 0.55f) {
            canvas.addCylinder(Vec3(26.0f, -22.0f, 73.0f), 8.5f, 8.5f, 8.0f, 2, 14,
                               Dopamine::Sunny(), 0.75f, 0.0f, Vec3(0,0,0), 24.0f);
        }
    }

    canvas.flush(g);

    // 仅在当前正中心聚焦时显示底部交互引导胶囊贴纸（避免邻近场景轮播预览露出长横条）
    if (std::fabs(motion.carouselRel) < 0.35f) {
        CollageArt::labelSticker(g, Gdiplus::PointF(centerX, centerY + 122.0f * scale),
                                 openEase < 0.3f
                                     ? L"点击 3D 小木屋 · 推门进去听五月天放松"
                                     : (musicPlaying ? L"♪ MojoFamily 3D 音乐屋派对中 · 点击可掩门" : L"已推门进入 3D 音乐屋 · 点击下方播放"),
                                 0.0f, openEase < 0.3f ? Dopamine::Sunny() : Dopamine::Lime(), Dopamine::Ink(), 11.0f * scale);
    }
}

// ============================================================================
// 场景 6：时光总览馆 (FocusArchiveScene · ALL IN SUMMARY!)
// 3D 动态建模：Bocanada 复古苹果风 CRT 立体数据终端机 (3D Vintage CRT Archive Monitor)
// ============================================================================

ScenePalette FocusArchiveScene::getPalette() const {
    return {
        Gdiplus::Color(255, 52, 110, 242),
        Dopamine::Paper(),
        Dopamine::Pink(),
        Dopamine::Sunny(),
        Dopamine::Lime(),
        Dopamine::Cobalt()
    };
}

void FocusArchiveScene::renderCollageLogo(Gdiplus::Graphics& g,
                                          const Gdiplus::RectF& rc,
                                          bool isActive,
                                          bool isHovered,
                                          float /*timeSec*/) const {
    float lift = isActive ? -3.0f : (isHovered ? -1.5f : 0.0f);
    drawCollageBadgeBase(g, rc, Dopamine::Purple(), Dopamine::Lime(), isActive, isHovered);

    Gdiplus::SolidBrush paperBr(Gdiplus::Color(255, 255, 252, 242));
    CollageArt::fillRound(g, paperBr, Gdiplus::RectF(rc.X + 10.0f, rc.Y + 9.0f + lift, 22.0f, 26.0f), 4.0f);
    drawMiniBarcode(g, rc.X + 13.0f, rc.Y + 13.0f + lift, 16.0f, 8.0f, Dopamine::Ink());
    CollageArt::starburst(g, Gdiplus::PointF(rc.GetRight() - 16.0f, rc.Y + 16.0f + lift),
                          9.0f, 4.5f, 7, 15.0f, Dopamine::Lime(), Dopamine::Ink(), 1.3f);

    CollageArt::bubbleText(g, L"TOTAL", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           18.5f, Gdiplus::PointF(rc.X + rc.Width * 0.54f, rc.Y + 24.0f + lift), -3.0f,
                           Dopamine::Sunny(), Gdiplus::Color(255, 255, 255, 255), 3.2f,
                           Dopamine::Ink(), Gdiplus::PointF(1.8f, 2.2f), rc.Width - 24.0f);

    drawBadgeCnSubtitle(g, rc, L"时光总览馆", isActive);
}

void FocusArchiveScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                            const Gdiplus::RectF& stageRc,
                                            float timeSec) const {
    CollageArt::gridPaper(g, stageRc, 30.0f, Gdiplus::Color(36, 255, 255, 255));
    CollageArt::halftone(g, stageRc, 36.0f, 1.5f, Gdiplus::Color(28, 255, 255, 255));

    float wob = std::sin(timeSec * 1.8f) * 4.0f;
    CollageArt::starburst(g, Gdiplus::PointF(stageRc.X + 68.0f, stageRc.Y + 116.0f),
                          38.0f, 20.0f, 9, -10.0f + wob,
                          Dopamine::Lime(), Dopamine::Ink(), 3.0f);
    CollageArt::labelSticker(g, Gdiplus::PointF(stageRc.X + 68.0f, stageRc.Y + 116.0f),
                             L"ALL IN", -10.0f + wob, Dopamine::Pink(), Gdiplus::Color(255, 255, 255, 255), 11.0f);

    CollageArt::starburst(g, Gdiplus::PointF(stageRc.GetRight() - 70.0f, stageRc.Y + 124.0f),
                          30.0f, 15.0f, 7, 14.0f - wob,
                          Dopamine::Sunny(), Dopamine::Ink(), 2.6f);
}

void FocusArchiveScene::renderHeroTotem(Gdiplus::Graphics& g,
                                        float centerX,
                                        float centerY,
                                        float scale,
                                        float timeSec,
                                        float /*doorOpen01*/,
                                        bool /*musicPlaying*/,
                                        const Scene3DMotion& motion) const {
    float shadowBreath = 1.0f - 0.05f * std::sin(timeSec * 2.1f);
    CollageArt::floorShadow(g, centerX, centerY + 130.0f * scale,
                            152.0f * scale * shadowBreath, 24.0f * scale * shadowBreath, 68);

    // 致敬视频 0:07：复古米白 3D 立体 CRT 电脑主机与大头显示器，屏幕内实时投射三维总专注时长看板！
    Camera3D cam = buildStage3DCamera(centerX, centerY + 4.0f * scale, scale * 1.02f,
                                      timeSec, 22.0f, 14.0f, 0.0f, motion);
    Studio3DCanvas canvas(cam);

    Gdiplus::Color retroBeige(255, 236, 232, 222);
    Gdiplus::Color bezelCream(255, 246, 243, 235);

    // 1. 下层 3D 台式电脑主机底座 + 两枚立体凸出旋转调谐旋钮（完全还原视频 0:07 底座旋钮！）
    canvas.addBox(Vec3(0.0f, -80.0f, 4.0f), Vec3(212.0f, 38.0f, 168.0f), retroBeige, 0.26f, 1.35f);
    canvas.addCylinder(Vec3(52.0f, -80.0f, 95.0f), 10.0f, 8.5f, 14.0f, 2, 16, bezelCream, 0.45f, 0.0f, Vec3(0,0,0), 16.0f);
    canvas.addCylinder(Vec3(80.0f, -80.0f, 95.0f), 10.0f, 8.5f, 14.0f, 2, 16, bezelCream, 0.45f, 0.0f, Vec3(0,0,0), 16.0f);

    // 主机底座正面板工业分格线与铭牌
    canvas.addSurfaceLayer(
        Vec3(-102.0f, -62.0f, 88.6f),
        Vec3( 102.0f, -62.0f, 88.6f),
        Vec3(-102.0f, -98.0f, 88.6f),
        408.0f, 72.0f, 2.0f,
        [this](Gdiplus::Graphics& sg) {
            Gdiplus::Pen seam(Gdiplus::Color(110, 80, 78, 72), 2.0f);
            sg.DrawLine(&seam, 64.0f, 4.0f, 64.0f, 68.0f);
            sg.DrawLine(&seam, 180.0f, 4.0f, 180.0f, 68.0f);
            sg.DrawLine(&seam, 8.0f, 48.0f, 400.0f, 48.0f);
            auto f = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 18.0f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush ink(Dopamine::Ink());
            std::wstring pts = L"FocusFlow  ·  +" + std::to_wstring(liveStats_.totalPoints) + L" PTS";
            sg.DrawString(pts.c_str(), -1, f.get(), Gdiplus::PointF(74.0f, 14.0f), &ink);
        });

    // 2. 上层厚重方头 3D CRT 显像管显示器立体机壳（前宽后收锥度立体造型！）
    canvas.addBox(Vec3(0.0f, 12.0f, -34.0f), Vec3(172.0f, 134.0f, 92.0f), retroBeige, 0.24f, 1.3f);
    canvas.addTaperedBlock(Vec3(0.0f, 12.0f, 28.0f), 192.0f, 64.0f, 198.0f, 68.0f, 148.0f, bezelCream, 0.34f, 1.4f);

    // CRT 左侧壁街头涂鸦与紫色太阳花贴纸（完全致敬视频 0:07 左侧机箱贴花！）
    canvas.addSurfaceLayer(
        Vec3(-99.5f,  78.0f, -68.0f),
        Vec3(-99.5f,  78.0f,  58.0f),
        Vec3(-99.5f, -54.0f, -68.0f),
        252.0f, 264.0f, 2.5f,
        [this](Gdiplus::Graphics& sg) {
            auto fGraff = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 32.0f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush greenBr(Dopamine::Kelly());
            sg.DrawString(L"ALL IN", -1, fGraff.get(), Gdiplus::PointF(24.0f, 28.0f), &greenBr);
            // 散热百叶格栅线
            Gdiplus::Pen ventP(Gdiplus::Color(120, 60, 60, 65), 3.0f);
            for (int v = 0; v < 6; ++v) {
                sg.DrawLine(&ventP, 18.0f, 120.0f + v * 12.0f, 98.0f, 120.0f + v * 12.0f);
            }
            CollageArt::starburst(sg, Gdiplus::PointF(168.0f, 152.0f), 46.0f, 26.0f, 10, 12.0f,
                                  Dopamine::Purple(), Dopamine::Sunny(), 3.0f);
            std::wstring dday = L"D-" + std::to_wstring(liveStats_.daysUntilExam);
            CollageArt::labelSticker(sg, Gdiplus::PointF(168.0f, 152.0f), dday, -6.0f,
                                     Dopamine::Sunny(), Dopamine::Ink(), 16.0f);
        });

    // 3. 3D 内凹深黑发光 CRT 显像管屏幕：实时展示累计专注总时长、三枚胶囊指标、四科能量条与像素小手光标！
    SceneLiveStats st = liveStats_;
    canvas.addSurfaceLayer(
        Vec3(-84.0f,  74.0f, 63.2f),
        Vec3( 84.0f,  74.0f, 63.2f),
        Vec3(-84.0f, -48.0f, 63.2f),
        336.0f, 244.0f, 3.5f,
        [st, timeSec](Gdiplus::Graphics& sg) {
            Gdiplus::RectF scr(0.0f, 0.0f, 336.0f, 244.0f);
            Gdiplus::SolidBrush crtDark(Gdiplus::Color(255, 18, 20, 28));
            CollageArt::fillRound(sg, crtDark, scr, 22.0f);
            Gdiplus::Pen bezelIn(Gdiplus::Color(255, 58, 62, 74), 4.0f);
            CollageArt::strokeRound(sg, bezelIn, scr, 22.0f);

            // 复古 CRT 顶部导航栏（致敬视频 0:07 Bocanada 屏幕顶栏）
            auto fNav  = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 15.0f, Gdiplus::FontStyleBold);
            auto fHero = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 34.0f, Gdiplus::FontStyleBold);
            auto fPill = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 14.0f, Gdiplus::FontStyleBold);
            auto fBar  = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 14.5f, Gdiplus::FontStyleBold);

            Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
            Gdiplus::SolidBrush sunnyBr(Dopamine::Sunny());
            Gdiplus::SolidBrush limeBr(Dopamine::Lime());

            sg.DrawString(L"FocusFlow®", -1, fNav.get(), Gdiplus::PointF(18.0f, 14.0f), &whiteBr);
            std::wstring dTag = L"D-DAY " + std::to_wstring(st.daysUntilExam) + L"  ·  ALL IN";
            sg.DrawString(dTag.c_str(), -1, fPill.get(), Gdiplus::PointF(184.0f, 15.0f), &limeBr);

            // 大号发光明黄累计专注总时长
            int tot = st.totalFocusedMinutes;
            std::wstring totStr = (tot >= 60)
                ? (std::to_wstring(tot / 60) + L" 小时 " + std::to_wstring(tot % 60) + L" 分")
                : (std::to_wstring(tot) + L" 分钟");
            sg.DrawString(totStr.c_str(), -1, fHero.get(), Gdiplus::PointF(18.0f, 40.0f), &sunnyBr);

            // 3 枚多巴胺胶囊核心统计
            Gdiplus::StringFormat cFmt;
            cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
            cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

            struct KpiChip { std::wstring txt; Gdiplus::Color bg; Gdiplus::Color fg; };
            KpiChip chips[3] = {
                {L"今日 " + std::to_wstring(st.todayFocusedMinutes) + L"m", Dopamine::Sunny(), Dopamine::Ink()},
                {std::to_wstring(st.totalPomodoros) + L" 番茄", Dopamine::Tomato(), Gdiplus::Color(255, 255, 255, 255)},
                {L"坚持 " + std::to_wstring(st.activeDays) + L"天", Dopamine::Lime(), Dopamine::Ink()}
            };
            for (int i = 0; i < 3; ++i) {
                Gdiplus::RectF cr(18.0f + i * 102.0f, 88.0f, 94.0f, 26.0f);
                Gdiplus::SolidBrush cb(chips[i].bg);
                Gdiplus::SolidBrush cf(chips[i].fg);
                CollageArt::fillRound(sg, cb, cr, 13.0f);
                sg.DrawString(chips[i].txt.c_str(), -1, fPill.get(), cr, &cFmt, &cf);
            }

            // 四大考研科目发光能量条
            const wchar_t* sNames[4] = {L"数学", L"英语", L"政治", L"专业"};
            const Gdiplus::Color sCols[4] = {Dopamine::Sky(), Dopamine::Pink(), Dopamine::Tomato(), Dopamine::Lime()};
            int maxM = 30;
            for (int i = 0; i < 4; ++i) if (st.subjectMinutes[i] > maxM) maxM = st.subjectMinutes[i];

            Gdiplus::StringFormat rFmt;
            rFmt.SetAlignment(Gdiplus::StringAlignmentFar);
            rFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

            for (int i = 0; i < 4; ++i) {
                float ry = 124.0f + i * 26.0f;
                sg.DrawString(sNames[i], -1, fBar.get(), Gdiplus::PointF(18.0f, ry), &whiteBr);

                Gdiplus::RectF tr(66.0f, ry + 4.0f, 192.0f, 13.0f);
                Gdiplus::SolidBrush trBg(Gdiplus::Color(255, 44, 48, 62));
                CollageArt::fillRound(sg, trBg, tr, 6.5f);
                if (st.subjectMinutes[i] > 0) {
                    float fw = (std::max)(14.0f, tr.Width * (static_cast<float>(st.subjectMinutes[i]) / maxM));
                    Gdiplus::SolidBrush fb(sCols[i]);
                    CollageArt::fillRound(sg, fb, Gdiplus::RectF(tr.X, tr.Y, fw, tr.Height), 6.5f);
                }
                std::wstring ms = std::to_wstring(st.subjectMinutes[i]) + L"m";
                sg.DrawString(ms.c_str(), -1, fBar.get(), Gdiplus::RectF(262.0f, ry - 1.0f, 56.0f, 22.0f), &rFmt, &whiteBr);
            }

            // 复古 CRT 扫描线光泽 + 动态悬浮白色像素手指光标（致敬视频 0:07 屏幕上的小手光标！）
            Gdiplus::Pen scanP(Gdiplus::Color(18, 255, 255, 255), 1.0f);
            for (float sy = 10.0f; sy < 236.0f; sy += 6.0f) {
                sg.DrawLine(&scanP, 12.0f, sy, 324.0f, sy);
            }
            float curX = 252.0f + std::sin(timeSec * 2.4f) * 14.0f;
            float curY = 58.0f + std::cos(timeSec * 1.9f) * 10.0f;
            Gdiplus::SolidBrush curShadow(Dopamine::Ink());
            CollageArt::fillRound(sg, curShadow, Gdiplus::RectF(curX + 2.0f, curY + 2.0f, 18.0f, 22.0f), 5.0f);
            CollageArt::fillRound(sg, whiteBr, Gdiplus::RectF(curX, curY, 18.0f, 22.0f), 5.0f);
            CollageArt::fillRound(sg, whiteBr, Gdiplus::RectF(curX + 4.0f, curY - 9.0f, 6.0f, 12.0f), 3.0f);
        });

    canvas.flush(g);
}

} // namespace FocusFlow
