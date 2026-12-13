#include "../include/StudyScenes.h"
#include "../include/AssetCache.h"
#include "../include/CollageArt.h"
#include <algorithm>
#include <cmath>

namespace FocusFlow {

namespace {

// 极速绘制真实手绘涂鸦贴纸 Logo（使用预缩放的 32bppPARGB 缓存，单次调用 < 0.08ms！）
void drawFastDoodleLogoBadge(Gdiplus::Graphics& g,
                             int sceneId,
                             const std::wstring& cnTitle,
                             const Gdiplus::Color& activeAccent,
                             const Gdiplus::RectF& rc,
                             bool isActive,
                             bool isHovered) {
    float lift = isActive ? -5.0f : (isHovered ? -2.0f : 0.0f);
    int stampW = static_cast<int>(rc.Width);
    int stampH = static_cast<int>(rc.Height - 20.0f);
    if (stampH < 36) stampH = static_cast<int>(rc.Height);

    int drawX = static_cast<int>(rc.X);
    int drawY = static_cast<int>(rc.Y + lift);

    Gdiplus::Bitmap* cachedStamp = AssetCache::instance().getLogoStamp(sceneId, stampW, stampH);
    if (cachedStamp) {
        Gdiplus::InterpolationMode oldMode = g.GetInterpolationMode();
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
        g.DrawImage(cachedStamp, drawX, drawY);
        g.SetInterpolationMode(oldMode);
    } else {
        Gdiplus::SolidBrush fallbackBr(Gdiplus::Color(255, 250, 246, 238));
        g.FillRectangle(&fallbackBr, drawX, drawY, stampW, stampH);
    }

    // 选中态：醒目实色粗墨框 + 顶部彩色美纹胶带条
    if (isActive) {
        Gdiplus::Pen activePen(activeAccent, 2.8f);
        CollageArt::strokeRound(g, activePen,
                                Gdiplus::RectF(static_cast<float>(drawX), static_cast<float>(drawY),
                                               static_cast<float>(stampW - 3), static_cast<float>(stampH - 3)),
                                6.0f);
        Gdiplus::SolidBrush tapeStrip(activeAccent);
        g.FillRectangle(&tapeStrip, static_cast<float>(drawX + stampW / 2 - 18),
                        static_cast<float>(drawY - 3), 36.0f, 6.0f);
    }

    // 底部极简杂志标签条
    Gdiplus::RectF lblRc(rc.X + 2.0f, static_cast<float>(drawY + stampH + 2), rc.Width - 4.0f, 17.0f);
    if (isActive) {
        Gdiplus::SolidBrush inkFill(Gdiplus::Color(255, 28, 27, 25));
        CollageArt::fillRound(g, inkFill, lblRc, 3.0f);
    }
    Gdiplus::Font f(CollageArt::cjkFamily(), 10.5f,
                    isActive ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush txtBr(isActive ? Gdiplus::Color(255, 251, 248, 240) : Gdiplus::Color(255, 28, 27, 25));
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(cnTitle.c_str(), -1, &f, lblRc, &fmt, &txtBr);
}

// 极速绘制 4:3 复古杂志画报主图（1:1 像素直接贴图，零运行时重采样开销！）
void drawFastZineHeroCard(Gdiplus::Graphics& g,
                          const std::wstring& assetKey,
                          float centerX,
                          float centerY,
                          float scale) {
    int cardW = static_cast<int>(392.0f * scale);
    int cardH = static_cast<int>(294.0f * scale);
    Gdiplus::Bitmap* bmp = AssetCache::instance().getHeroCard(assetKey, cardW, cardH);
    if (!bmp) return;

    int dx = static_cast<int>(centerX) - static_cast<int>(bmp->GetWidth()) / 2;
    int dy = static_cast<int>(centerY) - static_cast<int>(bmp->GetHeight()) / 2;

    Gdiplus::InterpolationMode oldMode = g.GetInterpolationMode();
    g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
    g.DrawImage(bmp, dx, dy);
    g.SetInterpolationMode(oldMode);
}

} // namespace

// ============================================================================
// 场景 1：深夜考研书桌 (ExamDeskScene) —— 复古切割垫绿 & 暖纸插画风
// ============================================================================

ScenePalette ExamDeskScene::getPalette() const {
    return {
        Gdiplus::Color(255, 244, 239, 226), // 暖棉杂志纸底
        Gdiplus::Color(255, 36, 98, 65),    // 复古绿装饰色
        Gdiplus::Color(255, 36, 98, 65),    // 森林墨绿
        Gdiplus::Color(255, 238, 184, 48),  // 复古芥末黄
        Gdiplus::Color(255, 224, 72, 56),   // 朱砂红印章
        Gdiplus::Color(255, 36, 98, 65)
    };
}

void ExamDeskScene::renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& rc,
                                      bool isActive, bool isHovered, float /*timeSec*/) const {
    drawFastDoodleLogoBadge(g, 0, L"深夜书桌", Gdiplus::Color(255, 36, 98, 65), rc, isActive, isHovered);
}

void ExamDeskScene::renderAmbientMotion(Gdiplus::Graphics& /*g*/, const Gdiplus::RectF& /*stageRc*/, float /*timeSec*/) const {
    // 静态杂志网格底纹已在 MainWindow 背景缓存中一次性烘焙，此处零每帧负担
}

void ExamDeskScene::renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                                    float /*timeSec*/, float /*doorOpen01*/, bool /*musicPlaying*/) const {
    drawFastZineHeroCard(g, L"hero_exam", centerX, centerY, scale);
}

// ============================================================================
// 场景 2：雨夜静音窗台 (RainyLibraryScene) —— 靛蓝 Risograph 版画风
// ============================================================================

ScenePalette RainyLibraryScene::getPalette() const {
    return {
        Gdiplus::Color(255, 238, 242, 246), // 清冷蓝灰棉纸底
        Gdiplus::Color(255, 38, 84, 168),
        Gdiplus::Color(255, 38, 84, 168),   // 靛青蓝
        Gdiplus::Color(255, 238, 184, 48),
        Gdiplus::Color(255, 224, 72, 56),
        Gdiplus::Color(255, 38, 84, 168)
    };
}

void RainyLibraryScene::renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& rc,
                                          bool isActive, bool isHovered, float /*timeSec*/) const {
    drawFastDoodleLogoBadge(g, 1, L"雨夜窗台", Gdiplus::Color(255, 38, 84, 168), rc, isActive, isHovered);
}

void RainyLibraryScene::renderAmbientMotion(Gdiplus::Graphics& /*g*/, const Gdiplus::RectF& /*stageRc*/, float /*timeSec*/) const {}

void RainyLibraryScene::renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                                        float /*timeSec*/, float /*doorOpen01*/, bool /*musicPlaying*/) const {
    drawFastZineHeroCard(g, L"hero_rain", centerX, centerY, scale);
}

// ============================================================================
// 场景 3：早咖野餐手账桌 (AmberCafeScene) —— 暖阳奶油格纹风
// ============================================================================

ScenePalette AmberCafeScene::getPalette() const {
    return {
        Gdiplus::Color(255, 248, 242, 224), // 暖阳黄油纸底
        Gdiplus::Color(255, 208, 102, 36),
        Gdiplus::Color(255, 208, 102, 36),  // 焦糖琥珀橙
        Gdiplus::Color(255, 48, 138, 78),   // 野餐格纹绿
        Gdiplus::Color(255, 238, 184, 48),
        Gdiplus::Color(255, 196, 88, 24)
    };
}

void AmberCafeScene::renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& rc,
                                       bool isActive, bool isHovered, float /*timeSec*/) const {
    drawFastDoodleLogoBadge(g, 2, L"早咖手账", Gdiplus::Color(255, 208, 102, 36), rc, isActive, isHovered);
}

void AmberCafeScene::renderAmbientMotion(Gdiplus::Graphics& /*g*/, const Gdiplus::RectF& /*stageRc*/, float /*timeSec*/) const {}

void AmberCafeScene::renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                                     float /*timeSec*/, float /*doorOpen01*/, bool /*musicPlaying*/) const {
    drawFastZineHeroCard(g, L"hero_cafe", centerX, centerY, scale);
}

// ============================================================================
// 场景 4：红苹果草坪时钟 (ForestBonsaiScene) —— 致敬 'No Monday Here' 海报风
// ============================================================================

ScenePalette ForestBonsaiScene::getPalette() const {
    return {
        Gdiplus::Color(255, 242, 245, 235), // 清新草本棉纸底
        Gdiplus::Color(255, 218, 64, 52),
        Gdiplus::Color(255, 218, 64, 52),   // 复古红苹果色
        Gdiplus::Color(255, 46, 138, 72),   // 草坪绿
        Gdiplus::Color(255, 238, 184, 48),
        Gdiplus::Color(255, 46, 138, 72)
    };
}

void ForestBonsaiScene::renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& rc,
                                          bool isActive, bool isHovered, float /*timeSec*/) const {
    drawFastDoodleLogoBadge(g, 3, L"苹果草坪", Gdiplus::Color(255, 218, 64, 52), rc, isActive, isHovered);
}

void ForestBonsaiScene::renderAmbientMotion(Gdiplus::Graphics& /*g*/, const Gdiplus::RectF& /*stageRc*/, float /*timeSec*/) const {}

void ForestBonsaiScene::renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                                        float /*timeSec*/, float /*doorOpen01*/, bool /*musicPlaying*/) const {
    drawFastZineHeroCard(g, L"hero_grove", centerX, centerY, scale);
}

// ============================================================================
// 场景 5：五月天 5525 · MojoFamily 森林音乐小木屋 (MaydayCabinScene)
// ============================================================================

ScenePalette MaydayCabinScene::getPalette() const {
    return {
        Gdiplus::Color(255, 238, 241, 247), // 星空灰蓝棉纸底
        Gdiplus::Color(255, 32, 74, 158),
        Gdiplus::Color(255, 32, 74, 158),   // 五月天荧光海深蓝
        Gdiplus::Color(255, 232, 110, 44),  // 卜卜胡萝卜暖橙
        Gdiplus::Color(255, 242, 198, 64),
        Gdiplus::Color(255, 32, 74, 158)
    };
}

void MaydayCabinScene::renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& rc,
                                         bool isActive, bool isHovered, float /*timeSec*/) const {
    drawFastDoodleLogoBadge(g, 4, L"5525音乐屋", Gdiplus::Color(255, 232, 110, 44), rc, isActive, isHovered);
}

void MaydayCabinScene::renderAmbientMotion(Gdiplus::Graphics& /*g*/, const Gdiplus::RectF& /*stageRc*/, float /*timeSec*/) const {}

void MaydayCabinScene::drawMojoBuddy(Gdiplus::Graphics& /*g*/, float /*cx*/, float /*cy*/, float /*s*/,
                                     const Gdiplus::Color& /*bodyCol*/, const Gdiplus::Color& /*cheekCol*/,
                                     int /*buddyKind*/, float /*bounce*/) {}

void MaydayCabinScene::renderHeroTotem(Gdiplus::Graphics& g,
                                       float centerX,
                                       float centerY,
                                       float scale,
                                       float /*timeSec*/,
                                       float doorOpen01,
                                       bool musicPlaying) const {
    int cardW = static_cast<int>(408.0f * scale);
    int cardH = static_cast<int>(306.0f * scale);

    // 门完全关着：极速贴图门外小木屋 (卜卜胡萝卜在门廊招手)
    if (doorOpen01 <= 0.02f) {
        Gdiplus::Bitmap* closedBmp = AssetCache::instance().getHeroCard(L"cabin_closed", cardW, cardH);
        if (closedBmp) {
            int dx = static_cast<int>(centerX) - static_cast<int>(closedBmp->GetWidth()) / 2;
            int dy = static_cast<int>(centerY) - static_cast<int>(closedBmp->GetHeight()) / 2;
            Gdiplus::InterpolationMode oldMode = g.GetInterpolationMode();
            g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
            g.DrawImage(closedBmp, dx, dy);
            g.SetInterpolationMode(oldMode);
        }
        CollageArt::labelSticker(g, Gdiplus::PointF(centerX, centerY + cardH * 0.5f + 2.0f),
                                 L"点击木屋大门 · 推门进去听五月天 5525", 0.0f,
                                 Gdiplus::Color(255, 247, 208, 70), Gdiplus::Color(255, 28, 27, 25), 11.0f);
        return;
    }

    // 门完全推开：极速贴图木屋室内 (五球 + 卜卜戴耳机挥舞荧光棒围绕黑胶唱机)
    Gdiplus::Bitmap* openBmp = AssetCache::instance().getHeroCard(L"cabin_open", cardW, cardH);
    if (doorOpen01 >= 0.98f) {
        if (openBmp) {
            int dx = static_cast<int>(centerX) - static_cast<int>(openBmp->GetWidth()) / 2;
            int dy = static_cast<int>(centerY) - static_cast<int>(openBmp->GetHeight()) / 2;
            Gdiplus::InterpolationMode oldMode = g.GetInterpolationMode();
            g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
            g.DrawImage(openBmp, dx, dy);
            g.SetInterpolationMode(oldMode);
        }
        CollageArt::labelSticker(g, Gdiplus::PointF(centerX, centerY + cardH * 0.5f + 2.0f),
                                 musicPlaying ? L"♪ 5525 木屋派对播放中 · 点击画面可掩门" : L"已在木屋内 · 点击下方播放音乐",
                                 0.0f, Gdiplus::Color(255, 168, 228, 112), Gdiplus::Color(255, 28, 27, 25), 11.0f);
        return;
    }

    // 推门过渡中 (0 < doorOpen01 < 1)：底层展现亮起暖光的木屋内景，外层门外画面从中轴向左右双扇门一样拉开！
    float ease = CollageArt::easeInOutCubic(doorOpen01);
    Gdiplus::Bitmap* closedBmp = AssetCache::instance().getHeroCard(L"cabin_closed", cardW, cardH);
    if (openBmp && closedBmp) {
        int bw = static_cast<int>(openBmp->GetWidth());
        int bh = static_cast<int>(openBmp->GetHeight());
        int dx = static_cast<int>(centerX) - bw / 2;
        int dy = static_cast<int>(centerY) - bh / 2;

        Gdiplus::InterpolationMode oldMode = g.GetInterpolationMode();
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);

        // 1. 先画完整的室内画面
        g.DrawImage(openBmp, dx, dy);

        // 2. 将门外木屋画面沿中线像推开两扇木门一样向左右滑开裁切，露出中间温暖的音乐室！
        int halfW = bw / 2;
        int slidePx = static_cast<int>(halfW * ease);
        int remainW = halfW - slidePx;
        if (remainW > 2) {
            Gdiplus::GraphicsState stL = g.Save();
            g.SetClip(Gdiplus::Rect(dx, dy, remainW, bh), Gdiplus::CombineModeIntersect);
            g.DrawImage(closedBmp, dx - slidePx, dy);
            g.Restore(stL);

            Gdiplus::GraphicsState stR = g.Save();
            g.SetClip(Gdiplus::Rect(dx + bw - remainW, dy, remainW, bh), Gdiplus::CombineModeIntersect);
            g.DrawImage(closedBmp, dx + slidePx, dy);
            g.Restore(stR);

            // 门缝边缘木框墨线
            Gdiplus::Pen seamPen(Gdiplus::Color(220, 48, 28, 14), 3.0f);
            g.DrawLine(&seamPen, dx + remainW, dy + 8, dx + remainW, dy + bh - 12);
            g.DrawLine(&seamPen, dx + bw - remainW, dy + 8, dx + bw - remainW, dy + bh - 12);
        }

        g.SetInterpolationMode(oldMode);
    }
}

} // namespace FocusFlow
