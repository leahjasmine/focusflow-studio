#include "../include/StudyScenes.h"
#include "../include/CollageArt.h"
#include <cmath>

namespace FocusFlow {

namespace {

// 通用美式剪贴画贴纸 Logo 底座：苹果圆角卡片 + 白色模切贴纸边 + 彩色底卡 + 胶带装饰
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

    // 白色模切贴纸外框 (Die-cut white sticker backing)
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    CollageArt::fillRound(g, whiteBr, card, 15.0f);

    // 内部高饱和多巴胺色块
    Gdiplus::RectF inner(card.X + 3.5f, card.Y + 3.5f, card.Width - 7.0f, card.Height - 7.0f);
    Gdiplus::SolidBrush bgBr(cardBg);
    CollageArt::fillRound(g, bgBr, inner, 12.0f);

    // 选中态粗黑+高饱和双层描边，未选中态苹果极细分割边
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

} // namespace

// ============================================================================
// 场景 1：美式软木板深夜考研室 (ExamDeskScene)
// ============================================================================

ScenePalette ExamDeskScene::getPalette() const {
    return {
        Gdiplus::Color(255, 26, 128, 68),   // 美式切割垫复古森林绿底（参考图1）
        Gdiplus::Color(255, 206, 158, 104), // 软木板暖棕
        Dopamine::Cobalt(),                 // 皇家克莱因蓝
        Dopamine::Sunny(),                  // 明亮多巴胺黄
        Dopamine::Tomato(),                 // 番茄红图钉强调色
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

    // 迷你软木板底块 + 紫色爆炸星 + 气泡贴纸字 "EXAM"（完全致敬图1 Beri's PORTFOLIO!）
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
    // 绿色切割垫网格线 + 四角拼贴爆炸星与浮动微光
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
                                    bool /*musicPlaying*/) const {
    float bob = std::sin(timeSec * 2.0f) * 3.5f * scale;
    CollageArt::floorShadow(g, centerX, centerY + 130.0f * scale, 138.0f * scale, 22.0f * scale, 54);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(scale, scale);

    // 1. 美式木框软木留言板 (Corkboard Bulletin Frame - 致敬参考图1)
    Gdiplus::RectF frameRc(-138.0f, -112.0f, 276.0f, 208.0f);
    Gdiplus::LinearGradientBrush woodFrame(
        Gdiplus::PointF(-138.0f, -112.0f), Gdiplus::PointF(138.0f, 96.0f),
        Gdiplus::Color(255, 178, 122, 68), Gdiplus::Color(255, 128, 82, 38));
    CollageArt::fillRound(g, woodFrame, frameRc, 14.0f);
    Gdiplus::Pen inkOutline(Dopamine::Ink(), 3.0f);
    CollageArt::strokeRound(g, inkOutline, frameRc, 14.0f);

    Gdiplus::RectF corkRc(-124.0f, -98.0f, 248.0f, 180.0f);
    Gdiplus::SolidBrush corkBr(Dopamine::Cork());
    CollageArt::fillRound(g, corkBr, corkRc, 8.0f);
    CollageArt::halftone(g, corkRc, 14.0f, 1.5f, Gdiplus::Color(45, 110, 68, 28));

    // 2. 软木板上钉着的黄色便利贴、和纸胶带、黑胶圆贴与气泡大字 "TOP 1%"
    CollageArt::tornPaper(g, Gdiplus::RectF(-112.0f, -84.0f, 84.0f, 68.0f), -7.0f, Dopamine::Sunny(), 11u);
    CollageArt::tape(g, Gdiplus::PointF(-70.0f, -84.0f), 36.0f, 11.0f, -5.0f, Dopamine::Pink(185));

    CollageArt::tornPaper(g, Gdiplus::RectF(36.0f, -82.0f, 80.0f, 70.0f), 8.0f, Dopamine::Paper(), 22u);
    CollageArt::pushPin(g, Gdiplus::PointF(78.0f, -78.0f), Dopamine::Tomato());

    drawMiniVinyl(g, 92.0f, 22.0f, 26.0f, Dopamine::Orange());

    // 中心白底模切贴纸字 "DREAM '26"
    CollageArt::bubbleText(g, L"DREAM", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           42.0f, Gdiplus::PointF(-10.0f, -12.0f), -4.0f,
                           Dopamine::Cobalt(), Gdiplus::Color(255, 255, 255, 255), 6.5f,
                           Dopamine::Ink(), Gdiplus::PointF(3.5f, 4.5f));

    // 3. 底部叠放考研真题精装书 + 亮黄复古小台灯
    Gdiplus::SolidBrush bookBlue(Dopamine::Cobalt());
    CollageArt::fillRound(g, bookBlue, Gdiplus::RectF(-110.0f, 68.0f, 170.0f, 28.0f), 6.0f);
    CollageArt::strokeRound(g, inkOutline, Gdiplus::RectF(-110.0f, 68.0f, 170.0f, 28.0f), 6.0f);

    Gdiplus::SolidBrush bookRed(Dopamine::Tomato());
    CollageArt::fillRound(g, bookRed, Gdiplus::RectF(-96.0f, 42.0f, 146.0f, 26.0f), 6.0f);
    CollageArt::strokeRound(g, inkOutline, Gdiplus::RectF(-96.0f, 42.0f, 146.0f, 26.0f), 6.0f);

    // 多巴胺冲刺口号与分场景独立累计贴纸 + Pinterest D-DAY 撕历徽章
    std::wstring ddayTag = L"D-" + std::to_wstring(liveStats_.daysUntilExam);
    CollageArt::labelSticker(g, Gdiplus::PointF(0.0f, -72.0f), ddayTag, -3.0f,
                             Dopamine::Cobalt(), Gdiplus::Color(255, 255, 255, 255), 11.5f);
    CollageArt::labelSticker(g, Gdiplus::PointF(-70.0f, -50.0f), L"数一 140+", -7.0f,
                             Dopamine::Lime(), Dopamine::Ink(), 11.0f);
    CollageArt::labelSticker(g, Gdiplus::PointF(75.0f, -46.0f), L"肖四全背", 8.0f,
                             Dopamine::Sky(), Dopamine::Ink(), 11.0f);
    std::wstring examStat = L"50m深潜 · 已专注 " + std::to_wstring(liveStats_.sceneMinutes[0]) + L"m";
    CollageArt::labelSticker(g, Gdiplus::PointF(-16.0f, 82.0f), examStat, 1.5f,
                             Dopamine::Sunny(), Dopamine::Ink(), 11.0f);

    g.Restore(st);
}

// ============================================================================
// 场景 2：波普雨夜图书馆 (RainyLibraryScene)
// ============================================================================

ScenePalette RainyLibraryScene::getPalette() const {
    return {
        Dopamine::Cobalt(),                  // 克莱因电光蓝（致敬参考图2 左上电光蓝波普海报）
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
    // 波普半调网点 + 丝滑白色斜雨丝 + 亮绿爆炸星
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
                                        bool /*musicPlaying*/) const {
    float bob = std::sin(timeSec * 1.9f + 1.0f) * 3.8f * scale;
    CollageArt::floorShadow(g, centerX, centerY + 130.0f * scale, 132.0f * scale, 22.0f * scale, 65);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(scale, scale);

    // 1. 倾斜摊开的美式手账速写本（致敬参考图2 "HOW TO USE YOUR SKETCHBOOK WITHOUT FEAR!"）
    CollageArt::tornPaper(g, Gdiplus::RectF(-126.0f, -96.0f, 252.0f, 186.0f), -6.0f, Dopamine::Orange(), 33u);
    CollageArt::tornPaper(g, Gdiplus::RectF(-114.0f, -84.0f, 228.0f, 162.0f), 3.0f, Dopamine::Paper(), 44u);

    // 胶带贴角与红色波普笑脸印章
    CollageArt::tape(g, Gdiplus::PointF(-96.0f, -80.0f), 46.0f, 14.0f, -28.0f, Dopamine::Sky(200));
    CollageArt::tape(g, Gdiplus::PointF(94.0f, 72.0f), 46.0f, 14.0f, -24.0f, Dopamine::Pink(200));

    Gdiplus::Pen redStamp(Dopamine::Tomato(), 3.2f);
    g.DrawEllipse(&redStamp, -108.0f, 36.0f, 46.0f, 46.0f);
    g.DrawArc(&redStamp, -98.0f, 48.0f, 26.0f, 22.0f, 15.0f, 150.0f);
    Gdiplus::SolidBrush redDot(Dopamine::Tomato());
    g.FillEllipse(&redDot, -95.0f, 48.0f, 5.0f, 7.0f);
    g.FillEllipse(&redDot, -81.0f, 48.0f, 5.0f, 7.0f);

    // 2. 中央波普红金琥珀沙漏 + 粗黑漫画描边
    Gdiplus::Pen boldInk(Dopamine::Ink(), 3.2f);
    Gdiplus::SolidBrush capRed(Dopamine::Tomato());
    CollageArt::fillRound(g, capRed, Gdiplus::RectF(-56.0f, -74.0f, 112.0f, 18.0f), 7.0f);
    CollageArt::strokeRound(g, boldInk, Gdiplus::RectF(-56.0f, -74.0f, 112.0f, 18.0f), 7.0f);
    CollageArt::fillRound(g, capRed, Gdiplus::RectF(-56.0f, 64.0f, 112.0f, 18.0f), 7.0f);
    CollageArt::strokeRound(g, boldInk, Gdiplus::RectF(-56.0f, 64.0f, 112.0f, 18.0f), 7.0f);

    Gdiplus::LinearGradientBrush glassGrad(
        Gdiplus::PointF(-42.0f, -56.0f), Gdiplus::PointF(42.0f, 64.0f),
        Dopamine::Sunny(), Dopamine::Orange());
    g.FillEllipse(&glassGrad, -42.0f, -56.0f, 84.0f, 64.0f);
    g.DrawEllipse(&boldInk, -42.0f, -56.0f, 84.0f, 64.0f);
    g.FillEllipse(&glassGrad, -42.0f, 2.0f, 84.0f, 64.0f);
    g.DrawEllipse(&boldInk, -42.0f, 2.0f, 84.0f, 64.0f);

    // 3. 贴纸标签 + Pinterest 手账条形码贴纸
    Gdiplus::SolidBrush bcWhite(Gdiplus::Color(245, 255, 255, 255));
    CollageArt::fillRound(g, bcWhite, Gdiplus::RectF(56.0f, 40.0f, 52.0f, 22.0f), 4.0f);
    drawMiniBarcode(g, 61.0f, 44.0f, 42.0f, 14.0f, Dopamine::Ink());

    CollageArt::labelSticker(g, Gdiplus::PointF(76.0f, -52.0f), L"90m 全真模考", 10.0f,
                             Dopamine::Lime(), Dopamine::Ink(), 11.0f);
    std::wstring libStat = L"已刷 " + std::to_wstring(liveStats_.sceneMinutes[1]) + L"m ★";
    CollageArt::labelSticker(g, Gdiplus::PointF(78.0f, 10.0f), libStat, -8.0f,
                             Dopamine::Sunny(), Dopamine::Ink(), 11.0f);

    g.Restore(st);
}

// ============================================================================
// 场景 3：多巴胺野餐早咖舱 (AmberCafeScene)
// ============================================================================

ScenePalette AmberCafeScene::getPalette() const {
    return {
        Gdiplus::Color(255, 255, 214, 52),  // 多巴胺暖阳黄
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

    // 迷你绿白野餐棋盘格底条（致敬参考图3 BREAKFAST 格纹桌布）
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
    // 顶部与底部美式绿黄野餐棋盘格餐垫装饰带（致敬图3 BREAKFAST 海报）
    CollageArt::checker(g, Gdiplus::RectF(stageRc.X, stageRc.Y, stageRc.Width, 34.0f),
                        17.0f, Dopamine::Kelly(180), Gdiplus::Color(180, 255, 250, 230));
    CollageArt::halftone(g, stageRc, 28.0f, 2.0f, Gdiplus::Color(36, 217, 95, 14));

    // 上升咖啡香气爱心波纹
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
                                     bool /*musicPlaying*/) const {
    float bob = std::sin(timeSec * 2.1f + 2.0f) * 3.8f * scale;
    CollageArt::floorShadow(g, centerX, centerY + 130.0f * scale, 128.0f * scale, 22.0f * scale, 52);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(scale, scale);

    // 1. 蓝白撕纸拼贴底衬（致敬参考图3 蓝色撕纸红苹果海报）
    CollageArt::tornPaper(g, Gdiplus::RectF(-122.0f, -96.0f, 244.0f, 192.0f), -4.0f, Dopamine::Sky(), 55u);
    CollageArt::tape(g, Gdiplus::PointF(0.0f, -96.0f), 58.0f, 15.0f, 3.0f, Dopamine::Sunny(220));

    // 2. 白色模切贴纸外轮廓 + 多巴胺琥珀冰美式冷萃杯（带粉白条纹吸管！）
    Gdiplus::Pen whiteStickerRim(Gdiplus::Color(255, 255, 255, 255), 11.0f);
    whiteStickerRim.SetLineJoin(Gdiplus::LineJoinRound);
    CollageArt::strokeRound(g, whiteStickerRim, Gdiplus::RectF(-58.0f, -48.0f, 116.0f, 134.0f), 22.0f);

    // 吸管
    Gdiplus::Pen strawWhite(Gdiplus::Color(255, 255, 255, 255), 10.0f);
    strawWhite.SetStartCap(Gdiplus::LineCapRound);
    g.DrawLine(&strawWhite, 12.0f, -92.0f, 28.0f, -44.0f);
    Gdiplus::Pen strawPink(Dopamine::Pink(), 5.0f);
    strawPink.SetStartCap(Gdiplus::LineCapRound);
    g.DrawLine(&strawPink, 12.0f, -92.0f, 28.0f, -44.0f);

    // 杯体与奶盖
    Gdiplus::LinearGradientBrush brewGrad(
        Gdiplus::PointF(-58.0f, -48.0f), Gdiplus::PointF(58.0f, 86.0f),
        Dopamine::Orange(), Gdiplus::Color(255, 146, 64, 14));
    CollageArt::fillRound(g, brewGrad, Gdiplus::RectF(-58.0f, -48.0f, 116.0f, 134.0f), 22.0f);

    Gdiplus::SolidBrush creamFoam(Dopamine::Paper());
    CollageArt::fillRound(g, creamFoam, Gdiplus::RectF(-62.0f, -56.0f, 124.0f, 30.0f), 14.0f);

    Gdiplus::Pen boldInk(Dopamine::Ink(), 3.2f);
    CollageArt::strokeRound(g, boldInk, Gdiplus::RectF(-58.0f, -48.0f, 116.0f, 134.0f), 22.0f);
    CollageArt::strokeRound(g, boldInk, Gdiplus::RectF(-62.0f, -56.0f, 124.0f, 30.0f), 14.0f);

    // 杯身美式贴纸徽章
    CollageArt::bubbleText(g, L"A+", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           32.0f, Gdiplus::PointF(0.0f, 16.0f), -6.0f,
                           Dopamine::Sunny(), Gdiplus::Color(255, 255, 255, 255), 4.5f,
                           Dopamine::Ink(), Gdiplus::PointF(2.5f, 3.0f));

    CollageArt::labelSticker(g, Gdiplus::PointF(-78.0f, -20.0f), L"25m 单词快冲", -11.0f,
                             Dopamine::Pink(), Gdiplus::Color(255, 255, 255, 255), 11.0f);
    std::wstring cafeStat = L"早咖 " + std::to_wstring(liveStats_.sceneMinutes[2]) + L"m";
    CollageArt::labelSticker(g, Gdiplus::PointF(78.0f, 44.0f), cafeStat, 9.0f,
                             Dopamine::Lime(), Dopamine::Ink(), 11.0f);

    g.Restore(st);
}

// ============================================================================
// 场景 4：美式校园储物柜绿植室 (ForestBonsaiScene)
// ============================================================================

ScenePalette ForestBonsaiScene::getPalette() const {
    return {
        Dopamine::Locker(),                 // 美式高中墨绿铁皮柜底色（致敬参考图3 中间 2025 储物柜）
        Dopamine::Paper(),
        Dopamine::Pink(),                   // 芭比粉撞墨绿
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
    // 美式铁皮储物柜百叶通风槽装饰纹（参考图3 中间绿色储物柜）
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
                                        bool /*musicPlaying*/) const {
    float bob = std::sin(timeSec * 1.8f + 3.1f) * 3.5f * scale;
    CollageArt::floorShadow(g, centerX, centerY + 130.0f * scale, 130.0f * scale, 22.0f * scale, 60);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(scale, scale);

    // 1. 粉色长尾夹夹住的米白日历海报板（致敬参考图3 2025 绿色柜子里的粉色夹子拼贴板！）
    CollageArt::tornPaper(g, Gdiplus::RectF(-118.0f, -94.0f, 236.0f, 188.0f), 1.5f, Dopamine::Paper(), 77u);
    // 顶部粉色长尾夹
    Gdiplus::SolidBrush clipPink(Dopamine::Pink());
    Gdiplus::Pen boldInk(Dopamine::Ink(), 2.8f);
    CollageArt::fillRound(g, clipPink, Gdiplus::RectF(-24.0f, -110.0f, 48.0f, 24.0f), 7.0f);
    CollageArt::strokeRound(g, boldInk, Gdiplus::RectF(-24.0f, -110.0f, 48.0f, 24.0f), 7.0f);

    // 拍立得小相框拼贴 + 储物柜粉色星星与迷你条形码贴纸
    Gdiplus::SolidBrush polWhite(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::RectF p1(-98.0f, -64.0f, 64.0f, 78.0f);
    CollageArt::fillRound(g, polWhite, p1, 4.0f);
    CollageArt::strokeRound(g, boldInk, p1, 4.0f);
    Gdiplus::SolidBrush p1Pic(Dopamine::Sky());
    g.FillRectangle(&p1Pic, -91.0f, -57.0f, 50.0f, 44.0f);
    drawMiniBarcode(g, -88.0f, -7.0f, 44.0f, 12.0f, Dopamine::Ink());
    CollageArt::starburst(g, Gdiplus::PointF(-96.0f, -62.0f), 13.0f, 6.5f, 5, -15.0f,
                          Dopamine::Pink(), Dopamine::Ink(), 1.6f);

    // 2. 多巴胺圆润绿植盆栽与大眼睛贴纸（参考图3 右上黑白卡通大眼睛贴纸！）
    Gdiplus::SolidBrush leafLime(Dopamine::Lime());
    Gdiplus::SolidBrush leafKelly(Dopamine::Kelly());
    g.FillEllipse(&leafKelly, -24.0f, -56.0f, 92.0f, 84.0f);
    g.DrawEllipse(&boldInk, -24.0f, -56.0f, 92.0f, 84.0f);
    g.FillEllipse(&leafLime, -2.0f, -74.0f, 68.0f, 76.0f);
    g.DrawEllipse(&boldInk, -2.0f, -74.0f, 68.0f, 76.0f);

    Gdiplus::SolidBrush potPink(Dopamine::Pink());
    CollageArt::fillRound(g, potPink, Gdiplus::RectF(-10.0f, 8.0f, 76.0f, 64.0f), 14.0f);
    CollageArt::strokeRound(g, boldInk, Gdiplus::RectF(-10.0f, 8.0f, 76.0f, 64.0f), 14.0f);

    // 俏皮卡通双大眼贴纸
    for (int e = 0; e < 2; ++e) {
        float ex = 66.0f + e * 22.0f;
        float ey = -78.0f;
        g.FillEllipse(&polWhite, ex, ey, 22.0f, 28.0f);
        g.DrawEllipse(&boldInk, ex, ey, 22.0f, 28.0f);
        Gdiplus::SolidBrush pupil(Dopamine::Ink());
        g.FillEllipse(&pupil, ex + 6.0f, ey + 8.0f, 11.0f, 14.0f);
        g.FillEllipse(&polWhite, ex + 9.0f, ey + 10.0f, 4.0f, 4.0f);
    }

    CollageArt::labelSticker(g, Gdiplus::PointF(-56.0f, 48.0f), L"40m 记忆复盘", -8.0f,
                             Dopamine::Sunny(), Dopamine::Ink(), 11.0f);
    std::wstring groveStat = L"已专注 " + std::to_wstring(liveStats_.sceneMinutes[3]) + L"m ♥";
    CollageArt::labelSticker(g, Gdiplus::PointF(34.0f, 84.0f), groveStat, 5.0f,
                             Dopamine::Lime(), Dopamine::Ink(), 11.0f);

    g.Restore(st);
}

// ============================================================================
// 场景 5：五月天 · MojoFamily 音乐小木屋 (MaydayCabinScene)
// ============================================================================

ScenePalette MaydayCabinScene::getPalette() const {
    return {
        Gdiplus::Color(255, 24, 68, 214),   // 五月天演唱会荧光海星空蓝！
        Gdiplus::Color(255, 255, 246, 228), // 暖木屋内壁奶油光
        Gdiplus::Color(255, 255, 122, 26),  // 倔强暖木橙
        Dopamine::Pink(),                   // 恋爱ING 派对粉
        Dopamine::Sunny(),                  // 串灯星光黄
        Gdiplus::Color(255, 30, 94, 255)    // 荧光棒蓝
    };
}

void MaydayCabinScene::renderCollageLogo(Gdiplus::Graphics& g,
                                         const Gdiplus::RectF& rc,
                                         bool isActive,
                                         bool isHovered,
                                         float timeSec) const {
    float lift = isActive ? -3.0f : (isHovered ? -1.5f : 0.0f);
    drawCollageBadgeBase(g, rc, Gdiplus::Color(255, 28, 84, 238), Dopamine::Sunny(), isActive, isHovered);

    // 迷你小木屋三角屋顶 + 旋转黑胶 + 气泡贴纸 "5525" / "MAYDAY"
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
    // 演唱会蓝色荧光海星点 + 屋檐彩色串灯 + 飘浮音符
    CollageArt::halftone(g, stageRc, 30.0f, 1.6f, Gdiplus::Color(35, 135, 195, 255));

    // 顶部横跨舞台的暖黄/粉蓝露营小木屋串灯 (Fairy String Lights)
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

    // 飘浮音符与荧光海星光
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
    // MojoFamily 风格圆润治愈卡通伙伴（圆脸团子 + 萌耳/皇冠角 + 头戴耳机 + 蓝色荧光棒！）
    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(cx, cy + bounce);
    g.ScaleTransform(s, s);

    Gdiplus::Pen ink(Dopamine::Ink(), 2.6f);
    Gdiplus::SolidBrush bodyBr(bodyCol);
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));

    // 白色贴纸模切外边
    Gdiplus::Pen whiteSticker(Gdiplus::Color(255, 255, 255, 255), 7.0f);
    whiteSticker.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawEllipse(&whiteSticker, -26.0f, -24.0f, 52.0f, 48.0f);

    // 耳朵（buddyKind 0=圆熊耳, 1=长兔耳, 2=小怪兽呆毛角）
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

    // 圆滚滚团子身体与脸庞
    g.FillEllipse(&bodyBr, -26.0f, -24.0f, 52.0f, 48.0f);
    g.DrawEllipse(&ink, -26.0f, -24.0f, 52.0f, 48.0f);

    // 头戴复古音乐耳机
    Gdiplus::Pen bandPen(Dopamine::Tomato(), 3.5f);
    g.DrawArc(&bandPen, -28.0f, -28.0f, 56.0f, 44.0f, 185.0f, 170.0f);
    Gdiplus::SolidBrush cupBr(Dopamine::Tomato());
    CollageArt::fillRound(g, cupBr, Gdiplus::RectF(-31.0f, -10.0f, 9.0f, 18.0f), 4.0f);
    CollageArt::strokeRound(g, ink, Gdiplus::RectF(-31.0f, -10.0f, 9.0f, 18.0f), 4.0f);
    CollageArt::fillRound(g, cupBr, Gdiplus::RectF(22.0f, -10.0f, 9.0f, 18.0f), 4.0f);
    CollageArt::strokeRound(g, ink, Gdiplus::RectF(22.0f, -10.0f, 9.0f, 18.0f), 4.0f);

    // 豆豆眼、红扑扑腮红与开心微笑
    Gdiplus::SolidBrush eyeBr(Dopamine::Ink());
    g.FillEllipse(&eyeBr, -12.0f, -7.0f, 5.5f, 6.5f);
    g.FillEllipse(&eyeBr, 6.5f, -7.0f, 5.5f, 6.5f);
    g.FillEllipse(&whiteBr, -10.5f, -6.0f, 2.2f, 2.2f);
    g.FillEllipse(&whiteBr, 8.0f, -6.0f, 2.2f, 2.2f);

    Gdiplus::SolidBrush chkBr(cheekCol);
    g.FillEllipse(&chkBr, -19.0f, 0.0f, 8.0f, 5.5f);
    g.FillEllipse(&chkBr, 11.0f, 0.0f, 8.0f, 5.5f);

    g.DrawArc(&ink, -5.0f, -2.0f, 10.0f, 8.0f, 15.0f, 150.0f);

    // 手持五月天演唱会蓝色荧光棒！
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
                                       bool musicPlaying) const {
    float openEase = CollageArt::easeInOutCubic(doorOpen01);
    float zoom = scale * (1.0f + 0.07f * openEase);
    float bob = std::sin(timeSec * (musicPlaying ? 3.8f : 1.8f)) * 2.5f * scale;

    CollageArt::floorShadow(g, centerX, centerY + 134.0f * scale, 156.0f * scale, 24.0f * scale, 68);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(zoom, zoom);

    Gdiplus::Pen boldInk(Dopamine::Ink(), 3.0f);
    boldInk.SetLineJoin(Gdiplus::LineJoinRound);

    // ==================== 1. 小木屋外墙与三角尖顶结构 ====================
    // 木屋主体温暖雪松木墙面
    Gdiplus::RectF cabinWall(-136.0f, -52.0f, 272.0f, 168.0f);
    Gdiplus::LinearGradientBrush timberBr(
        Gdiplus::PointF(-136.0f, -52.0f), Gdiplus::PointF(136.0f, 116.0f),
        Gdiplus::Color(255, 214, 142, 76), Gdiplus::Color(255, 162, 96, 42));
    CollageArt::fillRound(g, timberBr, cabinWall, 10.0f);

    // 横向原木板拼接纹理线
    Gdiplus::Pen plankPen(Gdiplus::Color(70, 82, 42, 12), 1.6f);
    for (float py = -24.0f; py < 110.0f; py += 26.0f) {
        g.DrawLine(&plankPen, -134.0f, py, 134.0f, py);
    }
    CollageArt::strokeRound(g, boldInk, cabinWall, 10.0f);

    // 门前台阶木廊 (Wooden Porch Deck)
    Gdiplus::SolidBrush deckBr(Gdiplus::Color(255, 132, 74, 32));
    CollageArt::fillRound(g, deckBr, Gdiplus::RectF(-152.0f, 110.0f, 304.0f, 18.0f), 7.0f);
    CollageArt::strokeRound(g, boldInk, Gdiplus::RectF(-152.0f, 110.0f, 304.0f, 18.0f), 7.0f);

    // A字形波普番茄红斜屋顶 + 白色模切贴纸檐边
    Gdiplus::PointF roofOuter[3] = {
        Gdiplus::PointF(0.0f, -138.0f),
        Gdiplus::PointF(-162.0f, -44.0f),
        Gdiplus::PointF(162.0f, -44.0f)
    };
    Gdiplus::Pen whiteRoofRim(Gdiplus::Color(255, 255, 255, 255), 8.0f);
    whiteRoofRim.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPolygon(&whiteRoofRim, roofOuter, 3);

    Gdiplus::LinearGradientBrush roofBr(
        Gdiplus::PointF(0.0f, -138.0f), Gdiplus::PointF(0.0f, -44.0f),
        Dopamine::Tomato(), Gdiplus::Color(255, 208, 44, 38));
    g.FillPolygon(&roofBr, roofOuter, 3);
    g.DrawPolygon(&boldInk, roofOuter, 3);

    // 屋顶阁楼美式拼贴牌匾："MAYDAY 5525"
    CollageArt::bubbleText(g, L"MAYDAY", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                           24.0f, Gdiplus::PointF(0.0f, -74.0f), -2.0f,
                           Dopamine::Sunny(), Gdiplus::Color(255, 255, 255, 255), 4.2f,
                           Dopamine::Ink(), Gdiplus::PointF(2.5f, 3.0f));

    // 左右两侧圆拱小木窗（透出暖黄灯光，左边小窗趴着一只探头的 MojoFamily 伙伴！）
    Gdiplus::RectF leftWin(-118.0f, -16.0f, 44.0f, 52.0f);
    Gdiplus::RectF rightWin(74.0f, -16.0f, 44.0f, 52.0f);
    Gdiplus::SolidBrush warmRoomGlow(Gdiplus::Color(255, 255, 236, 178));
    CollageArt::fillRound(g, warmRoomGlow, leftWin, 10.0f);
    CollageArt::fillRound(g, warmRoomGlow, rightWin, 10.0f);
    CollageArt::strokeRound(g, boldInk, leftWin, 10.0f);
    CollageArt::strokeRound(g, boldInk, rightWin, 10.0f);

    // 外墙五月天经典歌曲拼贴贴纸
    CollageArt::labelSticker(g, Gdiplus::PointF(-96.0f, 64.0f), L"倔强 ★", -9.0f,
                             Dopamine::Sunny(), Dopamine::Ink(), 10.5f);
    CollageArt::labelSticker(g, Gdiplus::PointF(96.0f, 64.0f), L"知足 ♥", 8.0f,
                             Dopamine::Pink(), Gdiplus::Color(255, 255, 255, 255), 10.5f);

    // ==================== 2. 中央大门门框与【推门进入后】的木屋音乐室内景 ====================
    // 当木门推开 (openEase > 0) 时，门框视口平滑拓宽成温馨宽敞的室内音乐放松空间！
    float roomHalfW = 52.0f + 56.0f * openEase; // 从 104px 宽的门洞平滑展开到 216px 宽的室内全景窗！
    float roomTopY  = -34.0f - 10.0f * openEase;
    Gdiplus::RectF doorwayRc(-roomHalfW, roomTopY, roomHalfW * 2.0f, 110.0f - roomTopY);

    // 室内暖奶油音乐室空间（裁剪在门洞内，门越推开看到的室内越丰富！）
    {
        Gdiplus::GraphicsState roomSt = g.Save();
        Gdiplus::GraphicsPath doorClip;
        CollageArt::addRoundRect(doorClip, doorwayRc, 12.0f);
        g.SetClip(&doorClip, Gdiplus::CombineModeIntersect);

        Gdiplus::LinearGradientBrush roomBg(
            Gdiplus::PointF(0.0f, doorwayRc.Y), Gdiplus::PointF(0.0f, doorwayRc.GetBottom()),
            Gdiplus::Color(255, 255, 244, 214), Gdiplus::Color(255, 246, 206, 146));
        g.FillRectangle(&roomBg, doorwayRc);

        // 室内后墙五月天拼贴海报墙（《干杯》《恋爱ING》《5525》）
        CollageArt::tornPaper(g, Gdiplus::RectF(-86.0f, -26.0f, 52.0f, 40.0f), -6.0f, Dopamine::Sky(), 88u, false);
        CollageArt::labelSticker(g, Gdiplus::PointF(-60.0f, -6.0f), L"干杯!", -6.0f,
                                 Dopamine::Cobalt(), Gdiplus::Color(255, 255, 255, 255), 9.5f);

        CollageArt::tornPaper(g, Gdiplus::RectF(36.0f, -26.0f, 54.0f, 40.0f), 7.0f, Dopamine::Pink(180), 99u, false);
        CollageArt::labelSticker(g, Gdiplus::PointF(62.0f, -6.0f), L"L·O·V·E", 7.0f,
                                 Dopamine::Pink(), Gdiplus::Color(255, 255, 255, 255), 9.5f);

        // 室内中央旋转黑胶唱机 (Spinning Vinyl Turntable)
        float spinDeg = musicPlaying ? std::fmod(timeSec * 140.0f, 360.0f) : 0.0f;
        Gdiplus::SolidBrush deckBox(Dopamine::Tomato());
        CollageArt::fillRound(g, deckBox, Gdiplus::RectF(-30.0f, 22.0f, 60.0f, 36.0f), 8.0f);
        CollageArt::strokeRound(g, boldInk, Gdiplus::RectF(-30.0f, 22.0f, 60.0f, 36.0f), 8.0f);

        Gdiplus::GraphicsState vSt = g.Save();
        g.TranslateTransform(0.0f, 18.0f);
        g.RotateTransform(spinDeg);
        drawMiniVinyl(g, 0.0f, 0.0f, 20.0f, Dopamine::Sunny());
        CollageArt::starburst(g, Gdiplus::PointF(0.0f, 0.0f), 6.0f, 3.0f, 5, 0.0f,
                              Dopamine::Cobalt(), Gdiplus::Color(255, 255, 255, 255), 0.8f);
        g.Restore(vSt);

        // 动态音乐律动均衡器光柱 (Equalizer Bars)
        for (int b = 0; b < 7; ++b) {
            float eqH = musicPlaying
                ? (8.0f + 14.0f * (0.5f + 0.5f * std::sin(timeSec * 8.5f + b * 1.1f)))
                : 5.0f;
            float bx = -24.0f + b * 7.5f;
            Gdiplus::SolidBrush eqBr((b % 2 == 0) ? Dopamine::Cobalt() : Dopamine::Sunny());
            CollageArt::fillRound(g, eqBr, Gdiplus::RectF(bx, 102.0f - eqH, 5.0f, eqH), 2.5f);
        }

        // 两只可爱的 MojoFamily 萌团伙伴在木屋里戴着耳机挥舞蓝色荧光棒听歌！
        float beatBounceL = musicPlaying ? std::sin(timeSec * 6.5f) * 4.5f : std::sin(timeSec * 2.0f) * 1.5f;
        float beatBounceR = musicPlaying ? std::cos(timeSec * 6.5f) * 4.5f : std::cos(timeSec * 2.0f) * 1.5f;

        drawMojoBuddy(g, -62.0f, 70.0f, 0.88f,
                      Gdiplus::Color(255, 255, 245, 225), Dopamine::Pink(190), 0, beatBounceL);
        drawMojoBuddy(g, 60.0f, 72.0f, 0.86f,
                      Gdiplus::Color(255, 186, 232, 255), Dopamine::Tomato(170), 2, beatBounceR);

        g.Restore(roomSt);
    }

    // 推门时的金色迎宾地板光束
    if (openEase > 0.05f) {
        Gdiplus::PointF beam[4] = {
            Gdiplus::PointF(-roomHalfW * 0.85f, 110.0f),
            Gdiplus::PointF(roomHalfW * 0.85f, 110.0f),
            Gdiplus::PointF(roomHalfW * 1.25f, 132.0f),
            Gdiplus::PointF(-roomHalfW * 1.25f, 132.0f)
        };
        Gdiplus::LinearGradientBrush spillBr(
            Gdiplus::PointF(0.0f, 108.0f), Gdiplus::PointF(0.0f, 134.0f),
            Gdiplus::Color(static_cast<BYTE>(130 * openEase), 255, 230, 128),
            Gdiplus::Color(0, 255, 230, 128));
        g.FillPolygon(&spillBr, beam, 4);
    }

    // 门框粗黑描边
    CollageArt::strokeRound(g, boldInk, doorwayRc, 12.0f);

    // ==================== 3. 3D 透视旋转推开的木门门扇 (Hinged Wooden Door Leaf) ====================
    if (openEase < 0.98f) {
        // 门铰链在左侧 doorwayRc.X，随着 openEase (0 -> 1)，门扇向屋内透视折入变窄
        float closedW = doorwayRc.Width;
        float leafW   = closedW * (1.0f - 0.86f * openEase);
        float skewY   = 14.0f * openEase; // 3D 透视上沿下倾、下沿上收

        Gdiplus::PointF doorQuad[4] = {
            Gdiplus::PointF(doorwayRc.X, doorwayRc.Y),
            Gdiplus::PointF(doorwayRc.X + leafW, doorwayRc.Y + skewY),
            Gdiplus::PointF(doorwayRc.X + leafW, doorwayRc.GetBottom() - skewY * 0.6f),
            Gdiplus::PointF(doorwayRc.X, doorwayRc.GetBottom())
        };

        Gdiplus::LinearGradientBrush doorWood(
            Gdiplus::PointF(doorwayRc.X, doorwayRc.Y),
            Gdiplus::PointF(doorwayRc.X + leafW + 1.0f, doorwayRc.GetBottom()),
            Gdiplus::Color(255, 138, 76, 34), Gdiplus::Color(255, 98, 50, 20));
        g.FillPolygon(&doorWood, doorQuad, 4);
        g.DrawPolygon(&boldInk, doorQuad, 4);

        // 门未完全推开时，绘制门上的五月天皇冠 5 号贴纸与闪光黄铜门把手！
        if (openEase < 0.65f) {
            float midX = doorwayRc.X + leafW * 0.52f;
            CollageArt::starburst(g, Gdiplus::PointF(midX, doorwayRc.Y + 42.0f),
                                  20.0f * (1.0f - openEase * 0.6f), 11.0f * (1.0f - openEase * 0.6f),
                                  5, 0.0f, Dopamine::Cobalt(), Gdiplus::Color(255, 255, 255, 255), 2.2f);
            CollageArt::bubbleText(g, L"5", CollageArt::bubbleFamily(), Gdiplus::FontStyleBold,
                                   18.0f, Gdiplus::PointF(midX, doorwayRc.Y + 43.0f), 0.0f,
                                   Dopamine::Sunny(), Dopamine::Ink(), 2.2f,
                                   Gdiplus::Color(0, 0, 0, 0), Gdiplus::PointF(0, 0));

            // 呼吸闪光的黄铜圆门把手
            float knobX = doorwayRc.X + leafW * 0.82f;
            float knobY = doorwayRc.Y + doorwayRc.Height * 0.56f;
            float pulse = 3.0f * (0.5f + 0.5f * std::sin(timeSec * 4.0f));
            Gdiplus::SolidBrush knobGlow(Gdiplus::Color(110, 255, 220, 60));
            g.FillEllipse(&knobGlow, knobX - 10.0f - pulse, knobY - 10.0f - pulse,
                          20.0f + pulse * 2.0f, 20.0f + pulse * 2.0f);
            Gdiplus::SolidBrush brassKnob(Dopamine::Sunny());
            g.FillEllipse(&brassKnob, knobX - 6.5f, knobY - 6.5f, 13.0f, 13.0f);
            g.DrawEllipse(&boldInk, knobX - 6.5f, knobY - 6.5f, 13.0f, 13.0f);
        }
    }

    // 门外台阶右侧站着迎接你的 MojoFamily 小兔伙伴（进门后移步屋内狂欢！）
    if (openEase < 0.45f) {
        drawMojoBuddy(g, 118.0f, 88.0f, 0.78f,
                      Gdiplus::Color(255, 255, 224, 152), Dopamine::Tomato(180),
                      1, std::sin(timeSec * 2.6f) * 2.5f);
    }

    // 底部交互引导胶囊贴纸
    if (openEase < 0.25f) {
        CollageArt::labelSticker(g, Gdiplus::PointF(0.0f, 125.0f),
                                 L"点击小木屋 · 推开门听五月天放松一下", 0.0f,
                                 Dopamine::Sunny(), Dopamine::Ink(), 11.0f);
    } else if (openEase > 0.85f) {
        CollageArt::labelSticker(g, Gdiplus::PointF(0.0f, 125.0f),
                                 musicPlaying ? L"♪ MojoFamily 音乐派对进行中 · 点击门框可掩门" : L"已进入音乐小木屋 · 点击下方播放音乐",
                                 0.0f, Dopamine::Lime(), Dopamine::Ink(), 10.5f);
    }

    g.Restore(st);
}

// ============================================================================
// 场景 6：多巴胺时光总览馆 (FocusArchiveScene) —— Landing Page 累计总时长拼贴展馆
// 融合 Pinterest 美式潮牌小票 SUMMARY BLOCK、D-DAY 撕历拍立得与 Y2K 贴纸勋章
// ============================================================================

ScenePalette FocusArchiveScene::getPalette() const {
    return {
        Gdiplus::Color(255, 52, 110, 242),  // Pinterest 晴空矢车菊蓝舞台底色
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

    // 迷你白底小票贴纸 + 荧光绿爆炸星 + 气泡大字 "TOTAL"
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
    // Pinterest 蓝图网格线 + 波点 + D-DAY 爆炸星与浮动星芒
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

    for (int i = 0; i < 6; ++i) {
        float x = stageRc.X + stageRc.Width * (0.14f + 0.72f * ((i * 37 % 100) / 100.0f));
        float y = stageRc.Y + 160.0f + (i % 3) * 75.0f + std::sin(timeSec * 2.0f + i) * 6.0f;
        CollageArt::sparkle(g, Gdiplus::PointF(x, y), 8.0f, (i % 2 == 0) ? Dopamine::Sunny(185) : Dopamine::Pink(185));
    }
}

void FocusArchiveScene::renderHeroTotem(Gdiplus::Graphics& g,
                                        float centerX,
                                        float centerY,
                                        float scale,
                                        float timeSec,
                                        float /*doorOpen01*/,
                                        bool /*musicPlaying*/) const {
    float bob = std::sin(timeSec * 1.85f) * 3.0f * scale;
    CollageArt::floorShadow(g, centerX, centerY + 132.0f * scale, 154.0f * scale, 22.0f * scale, 62);

    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(centerX, centerY + bob);
    g.ScaleTransform(scale, scale);

    Gdiplus::Pen boldInk(Dopamine::Ink(), 3.0f);
    boldInk.SetLineJoin(Gdiplus::LineJoinRound);
    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));

    // ==================== 1. 左侧倾斜 D-DAY 拍立得撕历卡（致敬 Pinterest D-DAY 日历图） ====================
    {
        Gdiplus::GraphicsState leftSt = g.Save();
        g.TranslateTransform(-114.0f, -10.0f);
        g.RotateTransform(-7.0f);

        Gdiplus::RectF polCard(-48.0f, -72.0f, 96.0f, 128.0f);
        Gdiplus::SolidBrush polShadow(Dopamine::Ink());
        CollageArt::fillRound(g, polShadow, Gdiplus::RectF(polCard.X + 4.0f, polCard.Y + 5.0f, polCard.Width, polCard.Height), 10.0f);
        Gdiplus::SolidBrush polPink(Dopamine::Pink());
        CollageArt::fillRound(g, polPink, polCard, 10.0f);
        CollageArt::strokeRound(g, boldInk, polCard, 10.0f);

        Gdiplus::RectF calInner(-39.0f, -58.0f, 78.0f, 82.0f);
        Gdiplus::SolidBrush calYellow(Dopamine::Sunny());
        CollageArt::fillRound(g, calYellow, calInner, 7.0f);
        CollageArt::strokeRound(g, boldInk, calInner, 7.0f);

        // 顶部红色日历横幅 "D-DAY!"
        Gdiplus::RectF ddayHead(-39.0f, -58.0f, 78.0f, 22.0f);
        Gdiplus::SolidBrush redBr(Dopamine::Tomato());
        CollageArt::fillRound(g, redBr, ddayHead, 6.0f);
        CollageArt::strokeRound(g, boldInk, ddayHead, 6.0f);

        Gdiplus::StringFormat cFmt;
        cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
        cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        auto fSmall = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 11.5f, Gdiplus::FontStyleBold);
        auto fBig   = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 23.0f, Gdiplus::FontStyleBold);
        g.DrawString(L"D-DAY!", -1, fSmall.get(), ddayHead, &cFmt, &whiteBr);

        std::wstring dNum = L"D-" + std::to_wstring(liveStats_.daysUntilExam);
        g.DrawString(dNum.c_str(), -1, fBig.get(),
                     Gdiplus::RectF(-39.0f, -34.0f, 78.0f, 54.0f), &cFmt, &inkBr);

        g.DrawString(L"冲刺倒计时", -1, fSmall.get(),
                     Gdiplus::RectF(-44.0f, 28.0f, 88.0f, 22.0f), &cFmt, &whiteBr);

        CollageArt::tape(g, Gdiplus::PointF(0.0f, -72.0f), 42.0f, 12.0f, 4.0f, Dopamine::Lime(215));
        g.Restore(leftSt);
    }

    // ==================== 2. 中央美式潮牌小票总览板 SUMMARY BLOCK（致敬 Pinterest ASPECT 小票拼贴） ====================
    Gdiplus::RectF board(-60.0f, -106.0f, 224.0f, 212.0f);
    Gdiplus::SolidBrush boardShadow(Dopamine::Ink());
    CollageArt::fillRound(g, boardShadow, Gdiplus::RectF(board.X + 6.0f, board.Y + 6.0f, board.Width, board.Height), 12.0f);

    Gdiplus::SolidBrush paperBr(Gdiplus::Color(255, 255, 253, 246));
    CollageArt::fillRound(g, paperBr, board, 12.0f);
    CollageArt::strokeRound(g, boldInk, board, 12.0f);

    // 小票顶部锯齿孔洞装饰与条形码
    Gdiplus::SolidBrush holeBr(Dopamine::Cobalt());
    for (int k = 0; k < 11; ++k) {
        float hx = board.X + 14.0f + k * 19.5f;
        g.FillEllipse(&holeBr, hx, board.Y + 7.0f, 5.5f, 5.5f);
    }
    drawMiniBarcode(g, board.GetRight() - 58.0f, board.Y + 21.0f, 44.0f, 13.0f, Dopamine::Ink());

    auto fCap   = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 11.5f, Gdiplus::FontStyleBold);
    auto fHero  = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 26.0f, Gdiplus::FontStyleBold);
    auto fPill  = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 11.0f, Gdiplus::FontStyleBold);
    auto fBar   = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 11.0f, Gdiplus::FontStyleBold);

    Gdiplus::SolidBrush cobaltBr(Dopamine::Cobalt());
    g.DrawString(L"SUMMARY · 专注总览", -1, fCap.get(),
                 Gdiplus::PointF(board.X + 14.0f, board.Y + 20.0f), &cobaltBr);

    // 超醒目 Mac Heavy 大号累计总时长
    int totMins = liveStats_.totalFocusedMinutes;
    std::wstring heroTimeStr = (totMins >= 60)
        ? (std::to_wstring(totMins / 60) + L" 小时 " + std::to_wstring(totMins % 60) + L" 分")
        : (std::to_wstring(totMins) + L" 分钟");
    g.DrawString(heroTimeStr.c_str(), -1, fHero.get(),
                 Gdiplus::PointF(board.X + 12.0f, board.Y + 38.0f), &inkBr);

    // 三枚高饱和胶囊核心指标（今日专注 / 累计番茄 / 打卡天数）
    Gdiplus::StringFormat cFmt;
    cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    struct MiniKpi {
        std::wstring text;
        Gdiplus::Color bg;
        Gdiplus::Color fg;
    };
    MiniKpi kpis[3] = {
        {L"今日 " + std::to_wstring(liveStats_.todayFocusedMinutes) + L"m", Dopamine::Sunny(), Dopamine::Ink()},
        {std::to_wstring(liveStats_.totalPomodoros) + L" 番茄", Dopamine::Tomato(), Gdiplus::Color(255, 255, 255, 255)},
        {L"坚持 " + std::to_wstring(liveStats_.activeDays) + L"天", Dopamine::Lime(), Dopamine::Ink()}
    };
    float pillW = 63.0f;
    for (int i = 0; i < 3; ++i) {
        Gdiplus::RectF pRc(board.X + 13.0f + i * (pillW + 4.5f), board.Y + 76.0f, pillW, 22.0f);
        Gdiplus::SolidBrush pBg(kpis[i].bg);
        Gdiplus::SolidBrush pFg(kpis[i].fg);
        Gdiplus::Pen pRim(Dopamine::Ink(), 1.6f);
        CollageArt::fillRound(g, pBg, pRc, 11.0f);
        CollageArt::strokeRound(g, pRim, pRc, 11.0f);
        g.DrawString(kpis[i].text.c_str(), -1, fPill.get(), pRc, &cFmt, &pFg);
    }

    // 分割虚线
    Gdiplus::Pen dashPen(Dopamine::Ink(90), 1.4f);
    dashPen.SetDashStyle(Gdiplus::DashStyleDash);
    g.DrawLine(&dashPen, board.X + 14.0f, board.Y + 105.0f, board.GetRight() - 14.0f, board.Y + 105.0f);

    // 四大考研科目时长能量条
    const wchar_t* subjNames[4] = {L"数学", L"英语", L"政治", L"专业"};
    const Gdiplus::Color subjCols[4] = {Dopamine::Cobalt(), Dopamine::Pink(), Dopamine::Tomato(), Dopamine::Kelly()};
    int maxSubjMin = 30;
    for (int i = 0; i < 4; ++i) {
        if (liveStats_.subjectMinutes[i] > maxSubjMin) maxSubjMin = liveStats_.subjectMinutes[i];
    }

    Gdiplus::StringFormat rFmt;
    rFmt.SetAlignment(Gdiplus::StringAlignmentFar);
    rFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    for (int i = 0; i < 4; ++i) {
        float ry = board.Y + 112.0f + i * 21.5f;
        g.DrawString(subjNames[i], -1, fBar.get(), Gdiplus::PointF(board.X + 13.0f, ry), &inkBr);

        Gdiplus::RectF trackRc(board.X + 48.0f, ry + 3.0f, 116.0f, 11.5f);
        Gdiplus::SolidBrush trackBg(Gdiplus::Color(255, 234, 236, 242));
        CollageArt::fillRound(g, trackBg, trackRc, 5.5f);

        float ratio = static_cast<float>(liveStats_.subjectMinutes[i]) / static_cast<float>(maxSubjMin);
        if (liveStats_.subjectMinutes[i] > 0) {
            float fw = (std::max)(12.0f, trackRc.Width * ratio);
            Gdiplus::SolidBrush fillBr(subjCols[i]);
            CollageArt::fillRound(g, fillBr, Gdiplus::RectF(trackRc.X, trackRc.Y, fw, trackRc.Height), 5.5f);
        }
        Gdiplus::Pen trackRim(Dopamine::Ink(), 1.3f);
        CollageArt::strokeRound(g, trackRim, trackRc, 5.5f);

        std::wstring mTxt = std::to_wstring(liveStats_.subjectMinutes[i]) + L"m";
        g.DrawString(mTxt.c_str(), -1, fBar.get(),
                     Gdiplus::RectF(trackRc.GetRight() + 2.0f, ry - 1.0f, 44.0f, 18.0f), &rFmt, &inkBr);
    }

    // 角落斜贴荧光潮牌贴纸（致敬 Pinterest ASPECT 荧光绿椭圆贴纸与 ALL IN 贴纸）
    CollageArt::labelSticker(g, Gdiplus::PointF(board.GetRight() - 10.0f, board.Y - 4.0f),
                             L"ALL IN ★", 9.0f, Dopamine::Lime(), Dopamine::Ink(), 11.0f);
    std::wstring ptsSticker = L"+" + std::to_wstring(liveStats_.totalPoints) + L" PTS";
    CollageArt::labelSticker(g, Gdiplus::PointF(-106.0f, 84.0f),
                             ptsSticker, -8.0f, Dopamine::Sunny(), Dopamine::Ink(), 11.0f);

    g.Restore(st);
}

} // namespace FocusFlow
