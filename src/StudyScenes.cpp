#include "../include/StudyScenes.h"
#include "../include/CollageArt.h"
#include "../include/Studio3D.h"
#include <algorithm>
#include <cmath>

namespace FocusFlow {

namespace {

// 图2 iOS Core 极简纯净卡片底座 + 高饱和多巴胺色块 + 激活态 Popover 小尖角 ▼
void drawIosDopamineBadge(Gdiplus::Graphics& g,
                          const Gdiplus::RectF& rc,
                          const Gdiplus::Color& popAccent,
                          const std::wstring& enWord,
                          const std::wstring& cnName,
                          bool isActive,
                          bool isHovered) {
    float lift = isActive ? -3.5f : (isHovered ? -1.5f : 0.0f);
    Gdiplus::RectF card(rc.X, rc.Y + lift, rc.Width, rc.Height);

    CollageArt::softShadow(g, card, 16.0f, isActive ? 12.0f : 6.0f, isActive ? 58 : 26);

    Gdiplus::SolidBrush cardBg(isActive ? Gdiplus::Color(255, 20, 20, 24)
                                        : Gdiplus::Color(246, 255, 255, 255));
    CollageArt::fillRound(g, cardBg, card, 15.0f);

    // 内部顶部高饱和多巴胺色带（图2双色便签卡质感）
    Gdiplus::RectF banner(card.X + 4.5f, card.Y + 4.5f, card.Width - 9.0f, 36.0f);
    Gdiplus::SolidBrush popBr(popAccent);
    CollageArt::fillRound(g, popBr, banner, 11.0f);

    // 英文多巴胺贴纸字
    CollageArt::bubbleText(g, enWord, CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           17.5f, Gdiplus::PointF(banner.X + banner.Width * 0.5f, banner.Y + 18.5f), -2.0f,
                           Gdiplus::Color(255, 255, 255, 255), Dopamine::Ink(), 2.8f,
                           Dopamine::Ink(140), Gdiplus::PointF(1.5f, 2.0f), banner.Width - 10.0f);

    // 底部苹果加粗中文标题
    auto cnFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.5f, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush txtBr(isActive ? Gdiplus::Color(255, 255, 255, 255) : Dopamine::Ink());
    Gdiplus::StringFormat cFmt;
    cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(cnName.c_str(), -1, cnFont.get(),
                 Gdiplus::RectF(card.X + 4.0f, card.GetBottom() - 28.0f, card.Width - 8.0f, 24.0f),
                 &cFmt, &txtBr);

    Gdiplus::Pen rim(isActive ? popAccent : Gdiplus::Color(35, 15, 20, 35), isActive ? 2.0f : 1.0f);
    CollageArt::strokeRound(g, rim, card, 15.0f);

    // 图2 iOS Popover 标志性向下指示小尖角 ▼
    if (isActive) {
        float cx = card.X + card.Width * 0.5f;
        float by = card.GetBottom();
        Gdiplus::PointF tri[3] = {
            Gdiplus::PointF(cx - 6.0f, by - 0.5f),
            Gdiplus::PointF(cx + 6.0f, by - 0.5f),
            Gdiplus::PointF(cx, by + 6.0f)
        };
        Gdiplus::SolidBrush ptrBr(Gdiplus::Color(255, 20, 20, 24));
        g.FillPolygon(&ptrBr, tri, 3);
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

// 绘制图1 & 图4 标志性美式多巴胺杂志海报画框、左上角像素编号、右上倾斜贴卡与悬浮纯白规格贴条
void drawDopamineEditorialPoster(Gdiplus::Graphics& g,
                                 const Gdiplus::RectF& stageRc,
                                 const Gdiplus::Color& frameInkCol,
                                 const Gdiplus::Color& stampBgCol,
                                 const Gdiplus::Color& stampTextCol,
                                 const std::wstring& leftSpecCaption,
                                 const std::wstring& leftSpecBig,
                                 const std::wstring& rightStampBig,
                                 const std::wstring& calloutLeft,
                                 const std::wstring& calloutRight) {
    // 图1 标志性内嵌复古蓝色/对比色海报线框
    Gdiplus::RectF innerFrame(stageRc.X + 18.0f, stageRc.Y + 68.0f,
                              stageRc.Width - 36.0f, stageRc.Height - 86.0f);
    Gdiplus::Pen framePen(CollageArt::withAlpha(frameInkCol, 85), 2.4f);
    CollageArt::strokeRound(g, framePen, innerFrame, 18.0f);

    // 图4 左上角杂志规格参数 (例如 FOCUS SPEC: / 50M)
    auto capF = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 11.5f, Gdiplus::FontStyleBold);
    auto bigF = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 30.0f, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush inkBr(frameInkCol);
    g.DrawString(leftSpecCaption.c_str(), -1, capF.get(),
                 Gdiplus::PointF(stageRc.X + 38.0f, stageRc.Y + 86.0f), &inkBr);
    g.DrawString(leftSpecBig.c_str(), -1, bigF.get(),
                 Gdiplus::PointF(stageRc.X + 36.0f, stageRc.Y + 104.0f), &inkBr);

    // 图4 右上角倾斜撞色数字色块贴纸 (如蓝底红字 "26")
    {
        Gdiplus::GraphicsState st = g.Save();
        g.TranslateTransform(stageRc.GetRight() - 78.0f, stageRc.Y + 116.0f);
        g.RotateTransform(5.5f);
        Gdiplus::RectF sq(-38.0f, -30.0f, 76.0f, 60.0f);
        CollageArt::softShadow(g, sq, 6.0f, 6.0f, 32);
        Gdiplus::SolidBrush sb(stampBgCol);
        CollageArt::fillRound(g, sb, sq, 5.0f);
        auto stF = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 26.0f, Gdiplus::FontStyleBold);
        Gdiplus::SolidBrush sf(stampTextCol);
        Gdiplus::StringFormat cFmt;
        cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
        cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(rightStampBig.c_str(), -1, stF.get(), sq, &cFmt, &sf);
        g.Restore(st);
    }

    // 图1 八角芒星点缀
    CollageArt::starburst(g, Gdiplus::PointF(stageRc.X + 58.0f, stageRc.Y + 168.0f),
                          15.0f, 4.5f, 8, 12.0f, frameInkCol, frameInkCol, 0.5f);
    CollageArt::starburst(g, Gdiplus::PointF(stageRc.GetRight() - 56.0f, stageRc.Y + 174.0f),
                          14.0f, 4.2f, 8, -15.0f, frameInkCol, frameInkCol, 0.5f);

    // 图4 左右两侧悬浮纯白工业材质标注签 [ FROSTED ACRYLIC ] / [ GLITTER RUBBER ]
    float midY = stageRc.Y + stageRc.Height * 0.44f;
    CollageArt::specCalloutTag(g, Gdiplus::PointF(stageRc.X + 148.0f, midY - 42.0f), calloutLeft);
    CollageArt::specCalloutTag(g, Gdiplus::PointF(stageRc.GetRight() - 152.0f, midY + 34.0f), calloutRight);
}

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
// 配色：图1 荧光薄荷果绿 + 芭比粉/克莱因蓝高饱和多巴胺；3D 模型：多巴胺撞色客制化机械键盘
// ============================================================================

ScenePalette ExamDeskScene::getPalette() const {
    return {
        Gdiplus::Color(255, 255, 238, 206), // 美式复古餐厅奶油瓷砖底（彻底告别刺眼绿，呼应图1/2/5！）
        Dopamine::Paper(),
        Dopamine::Tomato(),
        Dopamine::Cobalt(),
        Dopamine::Sunny(),
        Dopamine::Cobalt()
    };
}

void ExamDeskScene::renderCollageLogo(Gdiplus::Graphics& g,
                                      const Gdiplus::RectF& rc,
                                      bool isActive,
                                      bool isHovered,
                                      float /*timeSec*/) const {
    drawIosDopamineBadge(g, rc, Dopamine::Tomato(), L"EXAM", L"深夜考研室", isActive, isHovered);
}

void ExamDeskScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                        const Gdiplus::RectF& stageRc,
                                        float /*timeSec*/) const {
    // 美式 Diner 瓷砖细格 + 顶部红白棋盘格腰线 + 樱桃红/钴蓝/亮黄多巴胺碰撞
    CollageArt::gridPaper(g, stageRc, 34.0f, Gdiplus::Color(32, 224, 52, 56));

    // 底部与顶部两条细腻的美式 Diner 红白棋盘格装饰带（呼应图2 & 图5）
    CollageArt::checker(g, Gdiplus::RectF(stageRc.X, stageRc.Y + 66.0f, stageRc.Width, 14.0f),
                        14.0f, Gdiplus::Color(215, 236, 44, 52), Gdiplus::Color(235, 255, 252, 244));
    CollageArt::checker(g, Gdiplus::RectF(stageRc.X, stageRc.GetBottom() - 28.0f, stageRc.Width, 16.0f),
                        16.0f, Gdiplus::Color(195, 236, 44, 52), Gdiplus::Color(225, 255, 252, 244));

    // 左侧复古亮黄圆点 & 右下钴蓝装饰块增加美式多巴胺层次感
    Gdiplus::SolidBrush cobDot(Gdiplus::Color(46, 25, 62, 238));
    g.FillEllipse(&cobDot, stageRc.X - 42.0f, stageRc.Y + 128.0f, 180.0f, 180.0f);
    Gdiplus::SolidBrush sunDot(Gdiplus::Color(58, 255, 222, 16));
    g.FillEllipse(&sunDot, stageRc.GetRight() - 150.0f, stageRc.Y + 116.0f, 200.0f, 200.0f);

    drawDopamineEditorialPoster(g, stageRc,
                                Dopamine::Tomato(),
                                Dopamine::Cobalt(), Gdiplus::Color(255, 255, 255, 255),
                                L"DINER DESK:", L"50M", L"'26",
                                L"ANODIZED METAL", L"CHROME KEYCAPS");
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
                            148.0f * scale * shadowBreath, 24.0f * scale * shadowBreath, 52);

    Camera3D cam = buildStage3DCamera(centerX, centerY + 8.0f * scale, scale * 1.06f,
                                      timeSec, -27.0f, 32.0f, -5.0f, motion);

    // 图4 级金属阳极氧化撞色铝坨坨机械键盘（银铬金属 + 宝蓝阳极氧化底座 + 亮红/橙/紫/明黄烤漆键帽）
    Gdiplus::Color creamCase(255, 224, 230, 240);
    Gdiplus::Color cobaltCase(255, 24, 68, 242);
    Gdiplus::Color plateDark(255, 28, 30, 42);
    Gdiplus::Color ledCol = motion.timerRunning ? Dopamine::Pink() : Dopamine::Sunny();

    struct KeySpec {
        float cx, cz, wb, db;
        Gdiplus::Color capCol;
        Gdiplus::Color legCol;
        const wchar_t* label;
        float fontPx;
        float phaseOffset;
    };
    const KeySpec keys[] = {
        {-69.0f, -42.0f, 42.0f, 40.0f, Dopamine::Tomato(),                  Gdiplus::Color(255, 255, 255, 255), L"ESC",   10.5f, 0.0f},
        {-22.0f, -42.0f, 42.0f, 40.0f, Dopamine::Orange(),                  Gdiplus::Color(255, 255, 255, 255), L"数一", 11.0f, 0.9f},
        { 25.0f, -42.0f, 42.0f, 40.0f, Gdiplus::Color(255, 38, 198, 132),   Gdiplus::Color(255, 255, 255, 255), L"408",  11.5f, 1.8f},
        {-58.0f,   4.0f, 64.0f, 40.0f, Dopamine::Purple(),                  Gdiplus::Color(255, 255, 255, 255), L"SHIFT", 11.0f, 2.6f},
        { -2.0f,   4.0f, 40.0f, 40.0f, Dopamine::Pink(),                    Gdiplus::Color(255, 255, 255, 255), L"英语", 11.0f, 3.5f},
        { 41.0f,   4.0f, 38.0f, 40.0f, Gdiplus::Color(255, 242, 186, 36),   Dopamine::Ink(),                    L"政治", 11.0f, 4.4f},
        { 81.0f, -19.0f, 38.0f, 86.0f, Dopamine::IosBlue(),                 Gdiplus::Color(255, 255, 255, 255), L"ENTER",  9.2f, 5.2f},
        {-24.0f,  48.0f, 132.0f, 38.0f, Gdiplus::Color(255, 236, 240, 248), Dopamine::Cobalt(),                 L"STUDIO · 50M", 12.5f, 1.4f},
        { 73.0f,  48.0f,  52.0f, 38.0f, Dopamine::Sunny(),                  Dopamine::Ink(),                    L"D-DAY", 11.0f, 2.9f}
    };

    float speed = motion.timerRunning ? 6.2f : 2.8f;
    Studio3DCanvas cleanCanvas(cam);
    cleanCanvas.addTaperedBlock(Vec3(-42.0f, -18.0f, 0.0f), 124.0f, 152.0f, 120.0f, 146.0f, 26.0f, creamCase, 0.56f, 1.1f, Vec3(0,0,0), Vec3(0,0,0), -36.0f);
    cleanCanvas.addTaperedBlock(Vec3( 62.0f, -18.0f, 0.0f),  84.0f, 152.0f,  80.0f, 146.0f, 26.0f, cobaltCase, 0.58f, 1.1f, Vec3(0,0,0), Vec3(0,0,0), -36.0f);
    cleanCanvas.addBox(Vec3(0.0f, -3.5f, 0.0f), Vec3(188.0f, 4.0f, 132.0f), plateDark, 0.48f, 0.9f, Vec3(0,0,0), Vec3(0,0,0), -30.0f);
    cleanCanvas.addBox(Vec3(-32.0f, -27.0f, 76.5f), Vec3(114.0f, 4.5f, 3.5f), ledCol, 0.72f, 0.6f, Vec3(0,0,0), Vec3(0,0,0), 4.0f);

    for (int i = 0; i < 9; ++i) {
        const auto& k = keys[i];
        float wave = std::sin(timeSec * speed - k.phaseOffset);
        float press = (wave > 0.68f) ? ((wave - 0.68f) / 0.32f) * 7.2f : 0.0f;
        press += motion.clickPulse * 5.5f * ((i % 2 == 0) ? 1.0f : 0.6f);

        float capH = 22.0f;
        float cy   = 10.0f - press;
        float wt   = k.wb - 6.0f;
        float dt   = k.db - 6.0f;

        cleanCanvas.addTaperedBlock(Vec3(k.cx, cy, k.cz), k.wb, k.db, wt, dt, capH, k.capCol, (i == 7 ? 0.62f : 0.48f), 1.0f);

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

    int examMins = liveStats_.sceneMinutes[0];
    cleanCanvas.addSurfaceLayer(
        Vec3(-98.0f, -7.0f, 76.4f),
        Vec3( 16.0f, -7.0f, 76.4f),
        Vec3(-98.0f, -24.0f, 76.4f),
        228.0f, 34.0f, 5.0f,
        [examMins](Gdiplus::Graphics& sg) {
            auto f = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 15.5f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush br(Dopamine::Cobalt());
            std::wstring s = L"50m深潜 · 已专注 " + std::to_wstring(examMins) + L"m";
            sg.DrawString(s.c_str(), -1, f.get(), Gdiplus::PointF(6.0f, 4.0f), &br);
        });

    cleanCanvas.flush(g);
}

// ============================================================================
// 场景 2：雨夜图书馆 (RainyLibraryScene · 90m 全真模考舱)
// 100% 融合图1 DEERTY 荧光芭比粉 + 柠檬黄双层 3D 3.5寸软盘 (5.12 MB 坏笑金属滑盖 + 涂鸦贴纸！)
// ============================================================================

ScenePalette RainyLibraryScene::getPalette() const {
    return {
        Gdiplus::Color(255, 244, 241, 234), // 图1 美式复古海报米白纹理底 + 高饱和荧光软盘强对比！
        Dopamine::Paper(),
        Dopamine::Cobalt(),
        Dopamine::Pink(),
        Dopamine::Sunny(),
        Dopamine::Cobalt()
    };
}

void RainyLibraryScene::renderCollageLogo(Gdiplus::Graphics& g,
                                          const Gdiplus::RectF& rc,
                                          bool isActive,
                                          bool isHovered,
                                          float /*timeSec*/) const {
    drawIosDopamineBadge(g, rc, Dopamine::Cobalt(), L"FLOW", L"雨夜图书馆", isActive, isHovered);
}

void RainyLibraryScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                            const Gdiplus::RectF& stageRc,
                                            float /*timeSec*/) const {
    CollageArt::halftone(g, stageRc, 28.0f, 1.4f, Gdiplus::Color(22, 25, 62, 238));
    drawDopamineEditorialPoster(g, stageRc,
                                Dopamine::Cobalt(),
                                Dopamine::Sunny(), Dopamine::Cobalt(),
                                L"FLOPPY DISK:", L"5.12M", L"90M",
                                L"5.12 MB DISK", L"DINASTY FLOW");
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
                            146.0f * scale * shadowBreath, 22.0f * scale * shadowBreath, 46);

    Camera3D cam = buildStage3DCamera(centerX, centerY + 4.0f * scale, scale * 1.04f,
                                      timeSec, 19.0f, 14.0f, -6.0f, motion);
    Studio3DCanvas canvas(cam);

    // 1. 后层斜叠的第二张【阳极氧化金属金 3D 软盘】
    Vec3 backEuler(4.0f, -14.0f, -16.0f);
    canvas.addBox(Vec3(-44.0f, 10.0f, -24.0f), Vec3(168.0f, 174.0f, 14.0f),
                  Gdiplus::Color(255, 255, 212, 32), 0.62f, 1.0f, backEuler, Vec3(-44.0f, 10.0f, -24.0f), -26.0f);

    // 2. 前层主角【图4 级高光阳极氧化芭比粉 3D 软盘】+ 镀铬拉丝金属滑盖
    Gdiplus::Color hotFloppyPink(255, 255, 36, 118);
    canvas.addBox(Vec3(12.0f, -2.0f, 10.0f), Vec3(178.0f, 186.0f, 16.0f),
                  hotFloppyPink, 0.56f, 1.1f);

    float slideX = std::sin(timeSec * (motion.timerRunning ? 4.8f : 1.8f)) * 5.0f;
    canvas.addBox(Vec3(12.0f + slideX, 58.0f, 12.0f), Vec3(106.0f, 66.0f, 19.0f),
                  Gdiplus::Color(255, 224, 232, 246), 0.85f, 1.0f, Vec3(0,0,0), Vec3(0,0,0), 6.0f);

    // 3. 软盘正面图1 灵魂细节：金属滑盖上的坏笑表情 (>_< 5.12 MB) + 蓝白横线贴纸 + 手写涂鸦大字！
    int libMins = liveStats_.sceneMinutes[1];
    canvas.addSurfaceLayer(
        Vec3(-77.0f, 91.0f, 19.2f),
        Vec3(101.0f, 91.0f, 19.2f),
        Vec3(-77.0f, -95.0f, 19.2f),
        356.0f, 372.0f, 14.0f,
        [libMins, slideX](Gdiplus::Graphics& sg) {
            Gdiplus::Color cob = Dopamine::Cobalt();
            Gdiplus::Pen cobPen(cob, 3.6f);
            cobPen.SetLineJoin(Gdiplus::LineJoinRound);
            Gdiplus::SolidBrush cobBr(cob);
            Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
            Gdiplus::SolidBrush pinkBr(Gdiplus::Color(255, 255, 38, 112));

            // 四角写保护方孔与八角星（100% 还原图1 软盘细节！）
            sg.DrawRectangle(&cobPen, 20.0f, 326.0f, 18.0f, 18.0f);
            sg.DrawRectangle(&cobPen, 318.0f, 326.0f, 18.0f, 18.0f);
            CollageArt::starburst(sg, Gdiplus::PointF(318.0f, 46.0f), 20.0f, 5.5f, 8, 15.0f, cob, cob, 0.5f);

            // 顶部金属滑盖坏笑小恶魔表情 + "5.12 MB" + 粉色读写窗口
            float sx = 86.0f + slideX * 2.0f;
            Gdiplus::RectF shutRc(sx, 8.0f, 184.0f, 118.0f);
            CollageArt::fillRound(sg, whiteBr, shutRc, 8.0f);
            CollageArt::strokeRound(sg, cobPen, shutRc, 8.0f);

            // 粉色磁头读写窗孔
            Gdiplus::RectF winHole(sx + 116.0f, 24.0f, 46.0f, 82.0f);
            CollageArt::fillRound(sg, pinkBr, winHole, 6.0f);
            CollageArt::strokeRound(sg, cobPen, winHole, 6.0f);

            // 图1 标志性坏笑眉眼与小虎牙！
            sg.DrawLine(&cobPen, sx + 22.0f, 30.0f, sx + 44.0f, 42.0f);
            sg.DrawLine(&cobPen, sx + 88.0f, 28.0f, sx + 66.0f, 42.0f);
            sg.FillEllipse(&cobBr, sx + 30.0f, 44.0f, 8.0f, 8.0f);
            sg.FillEllipse(&cobBr, sx + 70.0f, 44.0f, 8.0f, 8.0f);
            sg.DrawArc(&cobPen, sx + 26.0f, 46.0f, 58.0f, 28.0f, 15.0f, 150.0f);
            sg.DrawRectangle(&cobPen, sx + 36.0f, 72.0f, 11.0f, 10.0f);

            auto mbF = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 20.0f, Gdiplus::FontStyleBold);
            sg.DrawString(L"5.12 MB", -1, mbF.get(), Gdiplus::PointF(sx + 20.0f, 88.0f), &cobBr);

            // 下半部横线标签纸：蓝底 "• FOCUSFLOW •" 顶栏 + 涂鸦大字 "FLOW 90M"
            Gdiplus::RectF lblRc(46.0f, 148.0f, 264.0f, 204.0f);
            CollageArt::fillRound(sg, whiteBr, lblRc, 14.0f);
            Gdiplus::RectF lblHdr(46.0f, 148.0f, 264.0f, 38.0f);
            CollageArt::fillRound(sg, cobBr, lblHdr, 12.0f);
            CollageArt::strokeRound(sg, cobPen, lblRc, 14.0f);

            auto hdrF = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 15.5f, Gdiplus::FontStyleBold);
            Gdiplus::StringFormat cFmt;
            cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
            cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sg.DrawString(L"•  F O C U S F L O W  •", -1, hdrF.get(), lblHdr, &cFmt, &whiteBr);

            // 蓝色笔记本横线
            Gdiplus::Pen lineP(Gdiplus::Color(110, 25, 62, 238), 2.0f);
            for (int r = 0; r < 4; ++r) {
                float ly = 216.0f + r * 34.0f;
                sg.DrawLine(&lineP, 60.0f, ly, 296.0f, ly);
            }

            // 街头麦克笔涂鸦风大字
            Gdiplus::GraphicsState tst = sg.Save();
            sg.TranslateTransform(178.0f, 246.0f);
            sg.RotateTransform(-4.5f);
            auto graff1 = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 44.0f, Gdiplus::FontStyleBold);
            auto graff2 = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 24.0f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush inkBr(Dopamine::Ink());
            sg.DrawString(L"FLOW 90M", -1, graff1.get(), Gdiplus::RectF(-126.0f, -38.0f, 252.0f, 54.0f), &cFmt, &inkBr);
            std::wstring sub = L"已刷 " + std::to_wstring(libMins) + L" min.";
            sg.DrawString(sub.c_str(), -1, graff2.get(), Gdiplus::RectF(-120.0f, 18.0f, 240.0f, 36.0f), &cFmt, &pinkBr);
            sg.Restore(tst);
        });

    canvas.flush(g);
}

// ============================================================================
// 场景 3：早咖自习舱 (AmberCafeScene · 25m 早咖快冲舱)
// 配色：图4 CLAIM CHECK 高饱和电光柠檬黄 + 正红标线；3D 模型：克莱因蓝镂空工业收纳箱
// ============================================================================

ScenePalette AmberCafeScene::getPalette() const {
    return {
        Dopamine::Sunny(),                  // 图4 标志性高饱和电光柠檬黄海报底色！
        Dopamine::Paper(),
        Dopamine::Tomato(),
        Dopamine::Cobalt(),
        Dopamine::Sky(),
        Dopamine::Tomato()
    };
}

void AmberCafeScene::renderCollageLogo(Gdiplus::Graphics& g,
                                       const Gdiplus::RectF& rc,
                                       bool isActive,
                                       bool isHovered,
                                       float /*timeSec*/) const {
    drawIosDopamineBadge(g, rc, Dopamine::Orange(), L"CAFE", L"早咖自习舱", isActive, isHovered);
}

void AmberCafeScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                         const Gdiplus::RectF& stageRc,
                                         float /*timeSec*/) const {
    // 100% 致敬图4 CLAIM CHECK 26：明黄底 + 顶部鲜红横线 + 天蓝斜块红字 "25" + 纯白材质贴条
    Gdiplus::Pen redRule(Dopamine::Tomato(), 4.5f);
    g.DrawLine(&redRule, stageRc.X + 36.0f, stageRc.Y + 78.0f, stageRc.GetRight() - 36.0f, stageRc.Y + 78.0f);
    drawDopamineEditorialPoster(g, stageRc,
                                Dopamine::Tomato(),
                                Gdiplus::Color(255, 130, 206, 255), Dopamine::Tomato(),
                                L"MORNING BREW:", L"25M", L"25",
                                L"COBALT CRATE", L"FRESH CONTENT");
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
                            144.0f * scale * shadowBreath, 24.0f * scale * shadowBreath, 50);

    Camera3D cam = buildStage3DCamera(centerX, centerY + 10.0f * scale, scale * 1.02f,
                                      timeSec, -34.0f, 25.0f, 0.0f, motion);
    Studio3DCanvas canvas(cam);

    Gdiplus::Color crateBlue(255, 38, 66, 238);
    Gdiplus::Color crateRib(255, 68, 96, 252);

    canvas.addBox(Vec3(0.0f, -54.0f, 0.0f),   Vec3(172.0f, 10.0f, 152.0f), crateBlue, 0.25f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -34.0f);
    canvas.addBox(Vec3(0.0f, -12.0f, -71.0f), Vec3(172.0f, 76.0f, 10.0f),  crateBlue, 0.22f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -32.0f);
    canvas.addBox(Vec3(-81.0f, -12.0f, 0.0f), Vec3(10.0f, 76.0f, 142.0f),  crateBlue, 0.22f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -30.0f);

    float hop1 = std::sin(timeSec * (motion.timerRunning ? 4.5f : 2.2f)) * 4.5f + motion.clickPulse * 10.0f;
    float hop2 = std::cos(timeSec * (motion.timerRunning ? 4.5f : 2.2f)) * 4.0f + motion.clickPulse * 8.0f;

    canvas.addBox(Vec3(12.0f, 30.0f, -36.0f), Vec3(96.0f, 62.0f, 8.0f),
                  Gdiplus::Color(255, 24, 26, 34), 0.25f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -10.0f);
    float clapDeg = 9.0f + 9.0f * std::fabs(std::sin(timeSec * 2.6f));
    canvas.addBox(Vec3(12.0f, 68.0f, -36.0f), Vec3(96.0f, 12.0f, 8.0f),
                  Gdiplus::Color(255, 248, 248, 252), 0.35f, 1.2f,
                  Vec3(0.0f, 0.0f, clapDeg), Vec3(-36.0f, 62.0f, -36.0f), -8.0f);
    canvas.addBox(Vec3(-28.0f, 32.0f, -14.0f), Vec3(56.0f, 64.0f, 10.0f),
                  Dopamine::Pink(), 0.35f, 1.2f, Vec3(0.0f, 8.0f, -6.0f), Vec3(0,0,0), -5.0f);

    Vec3 canCenter(26.0f, 18.0f + hop1, 4.0f);
    Vec3 canTilt(10.0f, -10.0f, -22.0f);
    canvas.addCylinder(canCenter, 29.0f, 29.0f, 80.0f, 1, 20,
                       Gdiplus::Color(255, 255, 168, 38), 0.45f, 0.0f, canTilt, 0.0f);
    canvas.addCylinder(canCenter + Vec3(13.0f, 35.0f, -5.0f), 19.0f, 19.0f, 16.0f, 1, 16,
                       Gdiplus::Color(255, 26, 28, 34), 0.55f, 0.0f, canTilt, 2.0f);

    Vec3 camBox(-30.0f, 12.0f + hop2, 18.0f);
    canvas.addBox(camBox, Vec3(64.0f, 50.0f, 40.0f), Dopamine::Lime(), 0.38f, 1.2f);
    canvas.addBox(camBox + Vec3(0.0f, 30.0f, 0.0f), Vec3(34.0f, 14.0f, 18.0f),
                  Gdiplus::Color(255, 26, 28, 34), 0.50f, 1.2f);
    canvas.addCylinder(camBox + Vec3(-2.0f, 2.0f, 23.0f), 13.0f, 13.0f, 10.0f, 2, 16,
                       Gdiplus::Color(255, 26, 28, 34), 0.55f);

    canvas.addBox(Vec3( 81.0f, -12.0f, 0.0f), Vec3(10.0f, 76.0f, 142.0f), crateBlue, 0.30f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), 26.0f);
    canvas.addBox(Vec3(0.0f, -12.0f,  71.0f), Vec3(172.0f, 76.0f, 10.0f), crateBlue, 0.32f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), 28.0f);
    canvas.addBox(Vec3(0.0f, 22.0f,  74.0f),  Vec3(176.0f, 12.0f, 6.0f),  crateRib,  0.40f, 1.1f, Vec3(0,0,0), Vec3(0,0,0), 30.0f);
    canvas.addBox(Vec3(84.0f, 22.0f, 0.0f),   Vec3(6.0f, 12.0f, 156.0f),  crateRib,  0.40f, 1.1f, Vec3(0,0,0), Vec3(0,0,0), 30.0f);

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
// 100% 融合图4 CLAIM CHECK 多吊牌潮玩钥匙串：金属扣 + 磨砂亚克力 BAGGAGE TAG + 蓝绿三星胶牌 + 红星布标！
// ============================================================================

ScenePalette ForestBonsaiScene::getPalette() const {
    return {
        Gdiplus::Color(255, 255, 86, 152),  // 高饱和多巴胺糖果粉底色！
        Dopamine::Paper(),
        Dopamine::Cobalt(),
        Dopamine::Sunny(),
        Dopamine::Lime(),
        Dopamine::Cobalt()
    };
}

void ForestBonsaiScene::renderCollageLogo(Gdiplus::Graphics& g,
                                          const Gdiplus::RectF& rc,
                                          bool isActive,
                                          bool isHovered,
                                          float /*timeSec*/) const {
    drawIosDopamineBadge(g, rc, Dopamine::Pink(), L"CLUB", L"绿植储物柜", isActive, isHovered);
}

void ForestBonsaiScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                            const Gdiplus::RectF& stageRc,
                                            float /*timeSec*/) const {
    drawDopamineEditorialPoster(g, stageRc,
                                Gdiplus::Color(255, 255, 255, 255),
                                Dopamine::Sunny(), Dopamine::Cobalt(),
                                L"CLAIM CHECK:", L"40M", L"04",
                                L"GLITTER RUBBER", L"FROSTED ACRYLIC");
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
                            138.0f * scale * shadowBreath, 22.0f * scale * shadowBreath, 52);

    // 100% 还原图4 多层次立体潮玩挂件：银色金属龙虾扣 + 红底白星布标 + 蓝绿三星胶牌 + 天蓝亚克力票夹 + 半透明磨砂 BAGGAGE TAG！
    float swingRoll = std::sin(timeSec * (motion.timerRunning ? 3.0f : 1.8f)) * 7.0f + motion.clickPulse * 16.0f;
    Camera3D cam = buildStage3DCamera(centerX, centerY + 4.0f * scale, scale * 1.04f,
                                      timeSec, -16.0f, 12.0f, swingRoll, motion);
    Studio3DCanvas canvas(cam);

    Gdiplus::Color chrome(255, 228, 234, 242);

    // 1. 顶部银色金属旋转龙虾扣与双层钥匙圈
    canvas.addTorusRing(Vec3(-16.0f, 92.0f, 0.0f), 24.0f, 5.2f, 18, chrome, Vec3(8.0f, 10.0f, -15.0f));
    canvas.addTorusRing(Vec3(-2.0f,  58.0f, 4.0f), 22.0f, 3.8f, 18, chrome, Vec3(14.0f, 8.0f, 0.0f));

    // 2. 右上鲜红白星布标 PAPER TAG（图4 右上红色圆头星标！）
    Vec3 redTagEuler(4.0f, -10.0f, 8.0f);
    canvas.addBox(Vec3(56.0f, 56.0f, 2.0f), Vec3(82.0f, 38.0f, 7.0f), Dopamine::Tomato(), 0.35f, 1.3f, redTagEuler, Vec3(14.0f, 56.0f, 2.0f), 2.0f);
    canvas.addSurfaceLayer(
        Vec3(18.0f, 74.0f, 6.2f),
        Vec3(94.0f, 74.0f, 6.2f),
        Vec3(18.0f, 38.0f, 6.2f),
        152.0f, 72.0f, 6.0f,
        [](Gdiplus::Graphics& sg) {
            CollageArt::starburst(sg, Gdiplus::PointF(92.0f, 36.0f), 24.0f, 9.5f, 5, 10.0f,
                                  Gdiplus::Color(255, 255, 255, 255), Gdiplus::Color(255, 255, 255, 255), 0.5f);
        });

    // 3. 左侧蓝边荧光绿三星串标 GLITTER RUBBER（图4 左侧三颗串联五角星胶牌！）
    canvas.addBox(Vec3(-58.0f, -24.0f, -4.0f), Vec3(62.0f, 134.0f, 10.0f),
                  Dopamine::Cobalt(), 0.40f, 1.3f, Vec3(0.0f, 12.0f, -20.0f), Vec3(-26.0f, 38.0f, -4.0f), -12.0f);
    canvas.addSurfaceLayer(
        Vec3(-98.0f,  40.0f, 2.0f),
        Vec3(-18.0f,  40.0f, 2.0f),
        Vec3(-98.0f, -96.0f, 2.0f),
        160.0f, 272.0f, -6.0f,
        [](Gdiplus::Graphics& sg) {
            for (int s = 0; s < 3; ++s) {
                CollageArt::starburst(sg, Gdiplus::PointF(92.0f - s * 18.0f, 54.0f + s * 78.0f),
                                      40.0f, 17.0f, 5, -14.0f,
                                      Dopamine::Lime(), Dopamine::Cobalt(), 5.5f);
            }
        });

    // 4. 右侧斜挂天蓝亚克力登机牌 ACRYLIC FRAME（图4 右下 CLAIM CHECK 蓝底红字透明框牌！）
    Vec3 claimPivot(12.0f, 38.0f, 6.0f);
    Vec3 claimEuler(0.0f, -8.0f, 24.0f);
    canvas.addBox(Vec3(48.0f, -28.0f, 6.0f), Vec3(78.0f, 136.0f, 10.0f),
                  Gdiplus::Color(255, 118, 198, 255), 0.55f, 1.5f, claimEuler, claimPivot, 0.0f);

    // 5. 正前主角：高透磨砂白亚克力行李牌 FROSTED ACRYLIC BAGGAGE TAG（半透明叠加在蓝牌与三星之上！）
    int groveMins = liveStats_.sceneMinutes[3];
    canvas.addBox(Vec3(-4.0f, -22.0f, 18.0f), Vec3(84.0f, 128.0f, 10.0f),
                  Gdiplus::Color(186, 250, 252, 255), 0.78f, 1.6f, Vec3(0,0,0), Vec3(0,0,0), 18.0f);

    canvas.addSurfaceLayer(
        Vec3(-44.0f, 40.0f, 23.6f),
        Vec3( 36.0f, 40.0f, 23.6f),
        Vec3(-44.0f, -84.0f, 23.6f),
        160.0f, 248.0f, 24.0f,
        [groveMins](Gdiplus::Graphics& sg) {
            Gdiplus::SolidBrush redBr(Dopamine::Tomato());
            Gdiplus::Pen blueGrid(Gdiplus::Color(135, 34, 156, 255), 1.8f);
            Gdiplus::StringFormat cFmt;
            cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
            cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

            auto fTitle = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 20.0f, Gdiplus::FontStyleBold);
            auto fSmall = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 11.5f, Gdiplus::FontStyleBold);
            auto fCode  = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 23.0f, Gdiplus::FontStyleBold);

            sg.DrawString(L"BAGGAGE\nTAG", -1, fTitle.get(), Gdiplus::RectF(8.0f, 18.0f, 144.0f, 54.0f), &cFmt, &redBr);
            sg.DrawLine(&blueGrid, 14.0f, 82.0f, 146.0f, 82.0f);
            sg.DrawLine(&blueGrid, 80.0f, 82.0f, 80.0f, 184.0f);
            sg.DrawLine(&blueGrid, 14.0f, 134.0f, 146.0f, 134.0f);
            sg.DrawLine(&blueGrid, 14.0f, 184.0f, 146.0f, 184.0f);

            sg.DrawString(L"SCENE\n40M CLUB", -1, fSmall.get(), Gdiplus::RectF(14.0f, 86.0f, 64.0f, 44.0f), &cFmt, &redBr);
            sg.DrawString(L"STREAK\n18 DAYS", -1, fSmall.get(), Gdiplus::RectF(82.0f, 86.0f, 64.0f, 44.0f), &cFmt, &redBr);
            sg.DrawString(L"FOCUSED", -1, fSmall.get(), Gdiplus::RectF(14.0f, 142.0f, 64.0f, 36.0f), &cFmt, &redBr);
            std::wstring mVal = std::to_wstring(groveMins) + L" MIN";
            sg.DrawString(mVal.c_str(), -1, fSmall.get(), Gdiplus::RectF(82.0f, 142.0f, 64.0f, 36.0f), &cFmt, &redBr);

            std::wstring botCode = L"40-" + std::to_wstring(groveMins) + L"M";
            sg.DrawString(botCode.c_str(), -1, fCode.get(), Gdiplus::RectF(8.0f, 192.0f, 144.0f, 42.0f), &cFmt, &redBr);
        });

    canvas.flush(g);
}

// ============================================================================
// 场景 5：五月天 · MojoFamily 音乐小木屋 (MaydayCabinScene)
// ============================================================================

ScenePalette MaydayCabinScene::getPalette() const {
    return {
        Gdiplus::Color(255, 34, 96, 250),
        Gdiplus::Color(255, 255, 246, 228),
        Dopamine::Orange(),
        Dopamine::Pink(),
        Dopamine::Sunny(),
        Dopamine::IosBlue()
    };
}

void MaydayCabinScene::renderCollageLogo(Gdiplus::Graphics& g,
                                         const Gdiplus::RectF& rc,
                                         bool isActive,
                                         bool isHovered,
                                         float /*timeSec*/) const {
    drawIosDopamineBadge(g, rc, Dopamine::Purple(), L"5525", L"五月天音乐屋", isActive, isHovered);
}

void MaydayCabinScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                           const Gdiplus::RectF& stageRc,
                                           float timeSec) const {
    CollageArt::halftone(g, stageRc, 30.0f, 1.5f, Gdiplus::Color(35, 180, 220, 255));
    drawDopamineEditorialPoster(g, stageRc,
                                Gdiplus::Color(255, 255, 255, 255),
                                Dopamine::Sunny(), Dopamine::Cobalt(),
                                L"MAYDAY TOUR:", L"5525", L"05",
                                L"CEDAR CABIN", L"MOJO FAMILY");

    const Gdiplus::Color bulbCols[4] = {Dopamine::Sunny(), Dopamine::Pink(), Dopamine::Sky(), Dopamine::Lime()};
    float yWire = stageRc.Y + 62.0f;
    for (int i = 2; i <= 8; ++i) {
        float t = i / 10.0f;
        float bx = stageRc.X + stageRc.Width * t;
        float sag = 4.0f * t * (1.0f - t);
        float by = (yWire - 6.0f) + sag * 18.0f;
        float pulse = 0.7f + 0.3f * std::sin(timeSec * 3.2f + i * 0.9f);
        Gdiplus::Color c = bulbCols[i % 4];
        Gdiplus::SolidBrush glow(Gdiplus::Color(static_cast<BYTE>(75 * pulse), c.GetR(), c.GetG(), c.GetB()));
        g.FillEllipse(&glow, bx - 10.0f, by - 6.0f, 20.0f, 20.0f);
        Gdiplus::SolidBrush bulb(c);
        g.FillEllipse(&bulb, bx - 4.5f, by - 2.0f, 9.0f, 11.0f);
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
    CollageArt::floorShadow(g, centerX, centerY + 132.0f * scale, 156.0f * scale, 24.0f * scale, 64);

    float baseYaw   = -21.0f * (1.0f - 0.65f * openEase);
    float basePitch = 15.0f * (1.0f - 0.55f * openEase);
    Camera3D cam = buildStage3DCamera(centerX, centerY + 6.0f * scale, zoom * 0.96f,
                                      timeSec, baseYaw, basePitch, 0.0f, motion);
    Studio3DCanvas canvas(cam);

    Gdiplus::Color cedarWood(255, 212, 142, 76);
    Gdiplus::Color deckWood(255, 142, 82, 38);
    Gdiplus::Color roofRed(255, 255, 58, 76);
    Gdiplus::Color warmGlow(255, 255, 238, 174);

    canvas.addBox(Vec3(0.0f, -94.0f, 8.0f), Vec3(236.0f, 16.0f, 162.0f), deckWood, 0.25f, 1.3f, Vec3(0,0,0), Vec3(0,0,0), -18.0f);
    canvas.addBox(Vec3(0.0f, -16.0f, 0.0f), Vec3(204.0f, 140.0f, 128.0f), cedarWood, 0.26f, 1.4f, Vec3(0,0,0), Vec3(0,0,0), -12.0f);
    canvas.addBox(Vec3(103.0f, -6.0f, 0.0f), Vec3(4.0f, 44.0f, 46.0f), warmGlow, 0.55f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -8.0f);
    canvas.addBox(Vec3(-103.0f, -6.0f, 0.0f), Vec3(4.0f, 44.0f, 46.0f), warmGlow, 0.55f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), -8.0f);

    canvas.addBox(Vec3(64.0f, 96.0f, -24.0f), Vec3(26.0f, 40.0f, 26.0f), Gdiplus::Color(255, 176, 90, 66), 0.2f, 1.2f, Vec3(0,0,0), Vec3(0,0,0), 12.0f);
    Vec3 gFrontL(-102.0f, 54.0f, 64.0f), gFrontR(102.0f, 54.0f, 64.0f), gFrontTop(0.0f, 122.0f, 64.0f);
    Vec3 gBackL(-102.0f, 54.0f, -64.0f), gBackR(102.0f, 54.0f, -64.0f), gBackTop(0.0f, 122.0f, -64.0f);
    canvas.addQuad(gFrontL, gFrontR, gFrontTop, gFrontTop, cedarWood, 0.26f, 1.2f, false, -6.0f);
    canvas.addQuad(gBackR, gBackL, gBackTop, gBackTop, cedarWood, 0.22f, 1.2f, false, -14.0f);
    canvas.addBox(Vec3(-60.0f, 87.0f, 0.0f), Vec3(144.0f, 11.0f, 146.0f), roofRed, 0.35f, 1.3f, Vec3(0.0f, 0.0f, 33.7f), Vec3(-60.0f, 87.0f, 0.0f), 14.0f);
    canvas.addBox(Vec3( 60.0f, 87.0f, 0.0f), Vec3(144.0f, 11.0f, 146.0f), roofRed, 0.35f, 1.3f, Vec3(0.0f, 0.0f, -33.7f), Vec3( 60.0f, 87.0f, 0.0f), 14.0f);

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

    float doorHalfW = 46.0f + 42.0f * openEase;
    canvas.addSurfaceLayer(
        Vec3(-98.0f, 48.0f, 64.8f),
        Vec3( 98.0f, 48.0f, 64.8f),
        Vec3(-98.0f, -86.0f, 64.8f),
        392.0f, 268.0f, 2.0f,
        [openEase, doorHalfW, musicPlaying, timeSec](Gdiplus::Graphics& sg) {
            Gdiplus::Pen boldInk(Dopamine::Ink(), 3.2f);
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

            float spin = musicPlaying ? std::fmod(timeSec * 145.0f, 360.0f) : 0.0f;
            Gdiplus::SolidBrush playerBox(Dopamine::Tomato());
            CollageArt::fillRound(sg, playerBox, Gdiplus::RectF(152.0f, 108.0f, 88.0f, 52.0f), 10.0f);
            CollageArt::strokeRound(sg, boldInk, Gdiplus::RectF(152.0f, 108.0f, 88.0f, 52.0f), 10.0f);
            Gdiplus::GraphicsState vst = sg.Save();
            sg.TranslateTransform(196.0f, 104.0f);
            sg.RotateTransform(spin);
            drawMiniVinyl(sg, 0.0f, 0.0f, 28.0f, Dopamine::Sunny());
            sg.Restore(vst);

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

    if (std::fabs(motion.carouselRel) < 0.35f) {
        CollageArt::specCalloutTag(g, Gdiplus::PointF(centerX, centerY + 124.0f * scale),
                                   openEase < 0.3f
                                       ? L"CLICK CABIN DOOR · 点击木门推开听五月天"
                                       : (musicPlaying ? L"♪ MOJO PARTY LIVE · 点击木屋可掩门" : L"CABIN OPENED · 点击下方播放音乐"),
                                   Gdiplus::Color(255, 255, 255, 255), Dopamine::Ink(), 11.0f);
    }
}

// ============================================================================
// 场景 6：时光总览馆 (FocusArchiveScene · ALL IN SUMMARY!)
// 100% 融合图3 GUCCI TERMINAL 3000 贴纸复古 CRT 显示器（蓝天草地 + Y2K 弹窗叠层 + 黄色便利贴 + FRAGILE 贴标！）
// ============================================================================

ScenePalette FocusArchiveScene::getPalette() const {
    return {
        Gdiplus::Color(255, 166, 214, 255), // 图2 iOS Core 清透天空冰蓝多巴胺底色！
        Dopamine::Paper(),
        Dopamine::IosBlue(),
        Dopamine::Sunny(),
        Dopamine::Pink(),
        Dopamine::Cobalt()
    };
}

void FocusArchiveScene::renderCollageLogo(Gdiplus::Graphics& g,
                                          const Gdiplus::RectF& rc,
                                          bool isActive,
                                          bool isHovered,
                                          float /*timeSec*/) const {
    drawIosDopamineBadge(g, rc, Dopamine::IosBlue(), L"TOTAL", L"时光总览馆", isActive, isHovered);
}

void FocusArchiveScene::renderAmbientMotion(Gdiplus::Graphics& g,
                                            const Gdiplus::RectF& stageRc,
                                            float /*timeSec*/) const {
    CollageArt::gridPaper(g, stageRc, 32.0f, Gdiplus::Color(42, 255, 255, 255));
    drawDopamineEditorialPoster(g, stageRc,
                                Dopamine::Cobalt(),
                                Dopamine::Tomato(), Gdiplus::Color(255, 255, 255, 255),
                                L"FOCUS TOUR:", L"ALL IN", L"3K",
                                L"TERMINAL 3000", L"Y2K ARCHIVE");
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
                            152.0f * scale * shadowBreath, 24.0f * scale * shadowBreath, 52);

    // 100% 致敬图3 TERMINAL 3000 复古 CRT 显示器：梯形底座 + 奶白宽边框 + 左下歪贴黄便利贴 + 右下 FRAGILE 红贴 + 蓝天草地 Y2K 弹窗！
    Camera3D cam = buildStage3DCamera(centerX, centerY + 6.0f * scale, scale * 1.04f,
                                      timeSec, 15.0f, 11.0f, 0.0f, motion);
    Studio3DCanvas canvas(cam);

    Gdiplus::Color crtShell(255, 224, 230, 240);
    Gdiplus::Color crtBack(255, 168, 178, 198);

    // 1. 镀铬铝质感梯形倾斜底座 + 旋转颈柱
    canvas.addTaperedBlock(Vec3(0.0f, -92.0f, 8.0f), 168.0f, 128.0f, 138.0f, 102.0f, 16.0f, crtBack, 0.62f, 1.0f, Vec3(0,0,0), Vec3(0,0,0), -20.0f);
    canvas.addCylinder(Vec3(0.0f, -76.0f, 4.0f), 44.0f, 48.0f, 20.0f, 1, 18, crtBack, 0.58f, 0.0f, Vec3(0,0,0), -18.0f);

    // 2. 图4 级阳极氧化拉丝金属 CRT 后机壳与前宽边框面板
    canvas.addTaperedBlock(Vec3(0.0f, 10.0f, -40.0f), 156.0f, 76.0f, 188.0f, 86.0f, 146.0f, crtBack, 0.54f, 1.0f, Vec3(0,0,0), Vec3(0,0,0), -10.0f);
    canvas.addBox(Vec3(0.0f, 10.0f, 26.0f), Vec3(212.0f, 174.0f, 56.0f), crtShell, 0.68f, 1.0f);

    // 3. CRT 正面边框贴纸 + Y2K 蓝天草地叠层弹窗系统（100% 还原图3 THE INTERNET EXPLORER TOUR！）
    SceneLiveStats st = liveStats_;
    canvas.addSurfaceLayer(
        Vec3(-106.0f,  97.0f, 54.6f),
        Vec3( 106.0f,  97.0f, 54.6f),
        Vec3(-106.0f, -77.0f, 54.6f),
        424.0f, 348.0f, 10.0f,
        [st, timeSec](Gdiplus::Graphics& sg) {
            Gdiplus::Pen darkPen(Dopamine::Ink(), 2.2f);
            Gdiplus::SolidBrush inkBr(Dopamine::Ink());
            Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));

            // 屏幕内框：经典 Y2K 晴空蓝 + 茵茵绿草地渐变桌面！
            Gdiplus::RectF scr(32.0f, 24.0f, 360.0f, 246.0f);
            {
                Gdiplus::GraphicsState clipSt = sg.Save();
                Gdiplus::GraphicsPath scrPath;
                CollageArt::addRoundRect(scrPath, scr, 12.0f);
                sg.SetClip(&scrPath, Gdiplus::CombineModeIntersect);

                Gdiplus::LinearGradientBrush skyGrad(
                    Gdiplus::PointF(scr.X, scr.Y), Gdiplus::PointF(scr.X, scr.Y + 158.0f),
                    Gdiplus::Color(255, 76, 178, 255), Gdiplus::Color(255, 198, 236, 255));
                sg.FillRectangle(&skyGrad, scr.X, scr.Y, scr.Width, 160.0f);

                Gdiplus::LinearGradientBrush grassGrad(
                    Gdiplus::PointF(scr.X, scr.Y + 140.0f), Gdiplus::PointF(scr.X, scr.GetBottom()),
                    Gdiplus::Color(255, 128, 212, 56), Gdiplus::Color(255, 58, 152, 34));
                sg.FillEllipse(&grassGrad, scr.X - 60.0f, scr.Y + 132.0f, scr.Width + 140.0f, 170.0f);

                // 后层 Y2K 复古弹窗 1（左上亮黄 CONGRATULATIONS! 今日进度窗）
                auto drawRetroWin = [&](const Gdiplus::RectF& wRc, const Gdiplus::Color& hdrCol,
                                        const Gdiplus::Color& bodyCol, const std::wstring& title) {
                    CollageArt::softShadow(sg, wRc, 3.0f, 5.0f, 45);
                    Gdiplus::SolidBrush bBr(bodyCol);
                    sg.FillRectangle(&bBr, wRc);
                    Gdiplus::SolidBrush hBr(hdrCol);
                    sg.FillRectangle(&hBr, wRc.X, wRc.Y, wRc.Width, 20.0f);
                    Gdiplus::Pen wRim(Gdiplus::Color(255, 24, 56, 148), 1.8f);
                    sg.DrawRectangle(&wRim, wRc.X, wRc.Y, wRc.Width, wRc.Height);
                    auto wf = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 11.0f, Gdiplus::FontStyleBold);
                    sg.DrawString(title.c_str(), -1, wf.get(), Gdiplus::PointF(wRc.X + 6.0f, wRc.Y + 2.0f), &whiteBr);
                    sg.FillRectangle(&whiteBr, wRc.GetRight() - 17.0f, wRc.Y + 3.0f, 13.0f, 13.0f);
                };

                drawRetroWin(Gdiplus::RectF(48.0f, 42.0f, 166.0f, 92.0f),
                             Dopamine::IosBlue(), Gdiplus::Color(255, 255, 244, 118), L"CONGRATULATIONS!");
                auto fSub = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 13.5f, Gdiplus::FontStyleBold);
                std::wstring todayS = L"今日已专注 " + std::to_wstring(st.todayFocusedMinutes) +
                                      L"m\n累计 " + std::to_wstring(st.totalPomodoros) +
                                      L" 番茄 · 坚持 " + std::to_wstring(st.activeDays) + L"天";
                sg.DrawString(todayS.c_str(), -1, fSub.get(), Gdiplus::PointF(58.0f, 70.0f), &inkBr);

                // 中层 Y2K 弹窗 2（红框四科分布窗）
                drawRetroWin(Gdiplus::RectF(56.0f, 138.0f, 182.0f, 116.0f),
                             Dopamine::Tomato(), Gdiplus::Color(255, 255, 252, 246), L"!! SUBJECT STATS !!");
                const wchar_t* sn[4] = {L"数学", L"英语", L"政治", L"专业"};
                const Gdiplus::Color sc[4] = {Dopamine::Cobalt(), Dopamine::Pink(), Dopamine::Tomato(), Dopamine::Kelly()};
                int maxM = 30;
                for (int i = 0; i < 4; ++i) if (st.subjectMinutes[i] > maxM) maxM = st.subjectMinutes[i];
                auto fTiny = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 11.5f, Gdiplus::FontStyleBold);
                for (int i = 0; i < 4; ++i) {
                    float ry = 164.0f + i * 21.0f;
                    sg.DrawString(sn[i], -1, fTiny.get(), Gdiplus::PointF(64.0f, ry), &inkBr);
                    Gdiplus::SolidBrush trBg(Gdiplus::Color(255, 226, 228, 236));
                    sg.FillRectangle(&trBg, 100.0f, ry + 3.0f, 94.0f, 10.0f);
                    if (st.subjectMinutes[i] > 0) {
                        float fw = (std::max)(8.0f, 94.0f * st.subjectMinutes[i] / maxM);
                        Gdiplus::SolidBrush fb(sc[i]);
                        sg.FillRectangle(&fb, 100.0f, ry + 3.0f, fw, 10.0f);
                    }
                    std::wstring mv = std::to_wstring(st.subjectMinutes[i]) + L"m";
                    sg.DrawString(mv.c_str(), -1, fTiny.get(), Gdiplus::PointF(198.0f, ry), &inkBr);
                }

                // 前层主焦点弹窗 3（图3 右侧经典蓝顶 System message 弹窗：大号总专注时长 + [ YES ] 按钮 + 像素小手！）
                Gdiplus::RectF mainPop(188.0f, 82.0f, 192.0f, 134.0f);
                drawRetroWin(mainPop, Gdiplus::Color(255, 18, 98, 236),
                             Gdiplus::Color(255, 236, 246, 206), L"System message · 总时长");

                int tot = st.totalFocusedMinutes;
                std::wstring totStr = (tot >= 60)
                    ? (std::to_wstring(tot / 60) + L" 小时 " + std::to_wstring(tot % 60) + L" 分")
                    : (std::to_wstring(tot) + L" 分钟");
                auto fHero = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 26.0f, Gdiplus::FontStyleBold);
                Gdiplus::StringFormat cFmt;
                cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
                cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sg.DrawString(L"ALL IN TOTAL FOCUS", -1, fTiny.get(),
                              Gdiplus::RectF(mainPop.X, mainPop.Y + 24.0f, mainPop.Width, 18.0f), &cFmt, &inkBr);
                sg.DrawString(totStr.c_str(), -1, fHero.get(),
                              Gdiplus::RectF(mainPop.X, mainPop.Y + 44.0f, mainPop.Width, 40.0f), &cFmt, &inkBr);

                // [ YES · ALL IN ] 经典灰白立体按钮 + 动态点击像素手光标
                Gdiplus::RectF yesBtn(mainPop.X + 56.0f, mainPop.Y + 94.0f, 80.0f, 24.0f);
                sg.FillRectangle(&whiteBr, yesBtn);
                sg.DrawRectangle(&darkPen, yesBtn.X, yesBtn.Y, yesBtn.Width, yesBtn.Height);
                sg.DrawString(L"ALL IN!", -1, fTiny.get(), yesBtn, &cFmt, &inkBr);

                float hx = yesBtn.GetRight() - 10.0f + std::sin(timeSec * 2.6f) * 6.0f;
                float hy = yesBtn.GetBottom() - 4.0f + std::cos(timeSec * 2.2f) * 4.0f;
                CollageArt::fillRound(sg, inkBr, Gdiplus::RectF(hx + 2.0f, hy + 2.0f, 18.0f, 22.0f), 5.0f);
                CollageArt::fillRound(sg, whiteBr, Gdiplus::RectF(hx, hy, 18.0f, 22.0f), 5.0f);
                CollageArt::fillRound(sg, whiteBr, Gdiplus::RectF(hx + 4.0f, hy - 9.0f, 6.0f, 12.0f), 3.0f);
                CollageArt::strokeRound(sg, darkPen, Gdiplus::RectF(hx, hy, 18.0f, 22.0f), 5.0f);

                sg.Restore(clipSt);
            }
            Gdiplus::Pen scrRim(Gdiplus::Color(255, 130, 128, 120), 3.0f);
            CollageArt::strokeRound(sg, scrRim, scr, 12.0f);

            // 显示器下边框型号铭牌 "FOCUS TERMINAL 3000" + 绿灯电源键 + 扬声器圆点阵（100% 图3！）
            auto fBrand = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 13.5f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush brandBr(Gdiplus::Color(255, 92, 90, 86));
            sg.DrawString(L"FOCUS TERMINAL 3000", -1, fBrand.get(), Gdiplus::PointF(132.0f, 282.0f), &brandBr);

            // 电源按键 + 翠绿指示灯 + 喇叭孔
            sg.DrawRectangle(&darkPen, 286.0f, 308.0f, 38.0f, 20.0f);
            Gdiplus::SolidBrush pwrGreen(Dopamine::IosGreen());
            sg.FillEllipse(&pwrGreen, 296.0f, 314.0f, 8.0f, 8.0f);
            sg.DrawRectangle(&darkPen, 336.0f, 308.0f, 44.0f, 20.0f);
            for (int gx = 0; gx < 4; ++gx) {
                for (int gy = 0; gy < 2; ++gy) {
                    sg.FillEllipse(&inkBr, 345.0f + gx * 8.0f, 313.0f + gy * 7.0f, 3.2f, 3.2f);
                }
            }

            // 图3 灵魂贴纸 1：左下角斜贴明黄手绘便利贴 (D-DAY 冲刺贴！)
            {
                Gdiplus::GraphicsState nst = sg.Save();
                sg.TranslateTransform(54.0f, 304.0f);
                sg.RotateTransform(-11.0f);
                Gdiplus::RectF note(-36.0f, -34.0f, 72.0f, 68.0f);
                CollageArt::softShadow(sg, note, 2.0f, 5.0f, 42);
                Gdiplus::SolidBrush yBr(Dopamine::Sunny());
                sg.FillRectangle(&yBr, note);
                auto nf = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 15.0f, Gdiplus::FontStyleBold);
                std::wstring dTxt = L"D-" + std::to_wstring(st.daysUntilExam) + L"\n一战成硕";
                Gdiplus::StringFormat cf;
                cf.SetAlignment(Gdiplus::StringAlignmentCenter);
                cf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sg.DrawString(dTxt.c_str(), -1, nf.get(), note, &cf, &inkBr);
                sg.Restore(nst);
            }

            // 图3 灵魂贴纸 2：右下角红白 FRAGILE 易碎标 + 左侧橙色笑脸圆贴 + 左上角黄黑贴标
            CollageArt::labelSticker(sg, Gdiplus::PointF(362.0f, 286.0f), L"FRAGILE", -4.0f,
                                     Dopamine::Tomato(), Gdiplus::Color(255, 255, 255, 255), 10.5f);
            CollageArt::labelSticker(sg, Gdiplus::PointF(38.0f, 18.0f), L"ALL IN!", -14.0f,
                                     Dopamine::Ink(), Dopamine::Sunny(), 10.5f);
            Gdiplus::SolidBrush smBr(Dopamine::Orange());
            sg.FillEllipse(&smBr, 8.0f, 182.0f, 18.0f, 18.0f);
            sg.DrawEllipse(&darkPen, 8.0f, 182.0f, 18.0f, 18.0f);
        });

    canvas.flush(g);
}

} // namespace FocusFlow
