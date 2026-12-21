#ifndef FOCUSFLOW_COLLAGE_ART_H
#define FOCUSFLOW_COLLAGE_ART_H

#include <windows.h>
#include <gdiplus.h>
#include <memory>
#include <string>
#include <vector>

namespace FocusFlow {

/**
 * @brief 美式多巴胺配色表（全系统统一取色，保证整体视觉一致）
 */
namespace Dopamine {
inline Gdiplus::Color Ink(BYTE a = 255)       { return Gdiplus::Color(a, 27, 27, 38); }
inline Gdiplus::Color Paper(BYTE a = 255)     { return Gdiplus::Color(a, 255, 250, 238); }
inline Gdiplus::Color AppleBg(BYTE a = 255)   { return Gdiplus::Color(a, 245, 245, 247); }
inline Gdiplus::Color AppleGray(BYTE a = 255) { return Gdiplus::Color(a, 134, 134, 139); }
inline Gdiplus::Color Hairline(BYTE a = 255)  { return Gdiplus::Color(a, 229, 229, 234); }
inline Gdiplus::Color Cobalt(BYTE a = 255)    { return Gdiplus::Color(a, 25, 62, 238); }
inline Gdiplus::Color Sunny(BYTE a = 255)     { return Gdiplus::Color(a, 255, 230, 16); }
inline Gdiplus::Color Tomato(BYTE a = 255)    { return Gdiplus::Color(a, 255, 46, 76); }
inline Gdiplus::Color Kelly(BYTE a = 255)     { return Gdiplus::Color(a, 26, 198, 94); }
inline Gdiplus::Color Locker(BYTE a = 255)    { return Gdiplus::Color(a, 48, 226, 108); }
inline Gdiplus::Color Pink(BYTE a = 255)      { return Gdiplus::Color(a, 255, 42, 126); }
inline Gdiplus::Color Sky(BYTE a = 255)       { return Gdiplus::Color(a, 34, 156, 255); }
inline Gdiplus::Color IosBlue(BYTE a = 255)   { return Gdiplus::Color(a, 29, 155, 240); }
inline Gdiplus::Color IosSkyBody(BYTE a = 255){ return Gdiplus::Color(a, 196, 230, 255); }
inline Gdiplus::Color IosGreen(BYTE a = 255)  { return Gdiplus::Color(a, 52, 199, 89); }
inline Gdiplus::Color Orange(BYTE a = 255)    { return Gdiplus::Color(a, 255, 122, 24); }
inline Gdiplus::Color Purple(BYTE a = 255)    { return Gdiplus::Color(a, 124, 72, 252); }
inline Gdiplus::Color Lime(BYTE a = 255)      { return Gdiplus::Color(a, 146, 248, 56); }
inline Gdiplus::Color Cork(BYTE a = 255)      { return Gdiplus::Color(a, 198, 150, 96); }
} // namespace Dopamine

/**
 * @brief 美式拼贴 + 苹果风通用绘制工具类 (CollageArt)
 * 封装所有场景与界面共用的绘制原语：气泡描边大字、爆炸星贴纸、和纸胶带、撕边纸片、
 * 网格纸 / 波点 / 棋盘格底纹、图钉、毛玻璃卡片、柔和投影以及 SF Symbols 风格的矢量图标。
 * 全部为静态成员函数，不持有状态（工具类职责单一）。
 */
class CollageArt {
public:
    enum class Icon {
        Play, Pause, Next, Prev, Check, Reset, Note, Plus, Trash, Clock,
        Calendar, Tomato, Door, Speaker, SpeakerMute, List, Export,
        ChevronLeft, ChevronRight, Sparkle, Heart
    };

    // ---------- 基础几何 ----------
    static void addRoundRect(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& rc, float radius);
    static void fillRound(Gdiplus::Graphics& g, const Gdiplus::Brush& br, const Gdiplus::RectF& rc, float radius);
    static void strokeRound(Gdiplus::Graphics& g, const Gdiplus::Pen& pen, const Gdiplus::RectF& rc, float radius);

    // ---------- 苹果 iOS Core 质感原语（对应参考图2 ios core） ----------
    static void softShadow(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float radius, float spread, BYTE alpha);
    static void frostedCard(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float radius, BYTE whiteAlpha = 214);
    static void iosSwitch(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float knob01, const Gdiplus::Color& onColor);
    static void iosCard(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float radius,
                        const Gdiplus::Color& fillCol = Gdiplus::Color(255, 255, 255, 255),
                        float shadowSpread = 10.0f, BYTE shadowAlpha = 36);
    static void iosTwoToneWidget(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float radius, float headerH,
                                 const Gdiplus::Color& headerCol, const Gdiplus::Color& bodyCol);
    static void iosFolderWidget(Gdiplus::Graphics& g, const Gdiplus::RectF& rc,
                                const Gdiplus::Color& tabCol, const Gdiplus::Color& bodyCol);
    static void iosSegmentedBar(Gdiplus::Graphics& g, const Gdiplus::RectF& rc,
                                const std::vector<std::wstring>& labels,
                                int activeIdx, int hoverIdx, bool darkTheme,
                                float fontPx = 12.5f, bool showPointer = true);
    static void iosScrubBar(Gdiplus::Graphics& g, const Gdiplus::RectF& trackRc, float progress01,
                            const Gdiplus::Color& fillCol = Gdiplus::Color(255, 28, 28, 34));
    static void specCalloutTag(Gdiplus::Graphics& g, const Gdiplus::PointF& center,
                               const std::wstring& text,
                               const Gdiplus::Color& bg = Gdiplus::Color(255, 255, 255, 255),
                               const Gdiplus::Color& fg = Gdiplus::Color(255, 24, 24, 32),
                               float fontPx = 11.5f);

    enum class FontRole {
        Heavy,      // Mac 重黑体大数字/核心指标（PingFang SC Semibold / Noto Sans SC Black）
        Poster,     // 苹果风加粗标题/按钮/标签（PingFang SC / Noto Sans SC Medium Bold）
        Sticker,    // 拼贴贴纸加粗字（PingFang SC / Noto Sans SC Medium Bold）
        Editorial   // 正文与任务列表（PingFang SC / Noto Sans SC Bold/Medium）
    };

    // ---------- 苹果与美式拼贴字体族 ----------
    static const wchar_t* bubbleFamily();   // Cooper Black → Arial Rounded MT Bold → Arial Black
    static const wchar_t* displayFamily();  // SF Pro Display → Segoe UI Variable Display → Segoe UI
    static const wchar_t* cjkFamily(FontRole role = FontRole::Editorial);
    static const Gdiplus::FontCollection* cjkCollection(FontRole role = FontRole::Editorial);
    static std::unique_ptr<Gdiplus::Font> createCjkFont(FontRole role, float px, int style = Gdiplus::FontStyleRegular);
    static const wchar_t* gdiFontName(FontRole role);

    // ---------- 美式拼贴元素 ----------
    static Gdiplus::RectF bubbleTextBounds(const std::wstring& text, const wchar_t* family, int style, float emSize);
    static void bubbleText(Gdiplus::Graphics& g, const std::wstring& text, const wchar_t* family, int style,
                           float emSize, const Gdiplus::PointF& center, float angleDeg,
                           const Gdiplus::Color& fill, const Gdiplus::Color& outline, float outlineW,
                           const Gdiplus::Color& shadow, const Gdiplus::PointF& shadowOffset,
                           float maxWidth = 0.0f, const Gdiplus::FontCollection* fontColl = nullptr);
    static void starburst(Gdiplus::Graphics& g, const Gdiplus::PointF& c, float rOuter, float rInner, int points,
                          float rotDeg, const Gdiplus::Color& fill, const Gdiplus::Color& outline, float outlineW);
    static void tape(Gdiplus::Graphics& g, const Gdiplus::PointF& c, float w, float h, float angleDeg,
                     const Gdiplus::Color& col);
    static void tornPaper(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float angleDeg, const Gdiplus::Color& col,
                          unsigned seed, bool withShadow = true);
    static void gridPaper(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float spacing, const Gdiplus::Color& line);
    static void halftone(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float spacing, float dotR,
                         const Gdiplus::Color& dot);
    static void stripes(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float bandW, float angleDeg,
                        const Gdiplus::Color& col);
    static void checker(Gdiplus::Graphics& g, const Gdiplus::RectF& rc, float cell,
                        const Gdiplus::Color& a, const Gdiplus::Color& b);
    static void pushPin(Gdiplus::Graphics& g, const Gdiplus::PointF& p, const Gdiplus::Color& head);
    static void sparkle(Gdiplus::Graphics& g, const Gdiplus::PointF& c, float r, const Gdiplus::Color& col);
    static void labelSticker(Gdiplus::Graphics& g, const Gdiplus::PointF& c, const std::wstring& text, float angleDeg,
                             const Gdiplus::Color& bg, const Gdiplus::Color& ink, float fontPx);
    static void floorShadow(Gdiplus::Graphics& g, float cx, float floorY, float rx, float ry, BYTE strength = 46);

    // ---------- SF Symbols 风格矢量图标（避免 GDI+ 无法显示 emoji 的问题） ----------
    static void icon(Gdiplus::Graphics& g, Icon which, const Gdiplus::RectF& box, const Gdiplus::Color& col,
                     float stroke = 2.0f);

    // ---------- 动画缓动与颜色工具 ----------
    static float clamp01(float t);
    static float easeOutCubic(float t);
    static float easeInOutCubic(float t);
    static float easeOutBack(float t);
    static Gdiplus::Color lerp(const Gdiplus::Color& a, const Gdiplus::Color& b, float t);
    static Gdiplus::Color withAlpha(const Gdiplus::Color& c, BYTE a);
    static Gdiplus::Color darker(const Gdiplus::Color& c, float factor);
};

} // namespace FocusFlow

#endif // FOCUSFLOW_COLLAGE_ART_H
