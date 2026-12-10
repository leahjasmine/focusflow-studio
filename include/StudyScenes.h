#ifndef FOCUSFLOW_STUDY_SCENES_H
#define FOCUSFLOW_STUDY_SCENES_H

#include <windows.h>
#include <gdiplus.h>
#include <string>

namespace FocusFlow {

struct ScenePalette {
    Gdiplus::Color stageOuterBg;   // 画报舞台边缘冷暖灰底色
    Gdiplus::Color stageInnerGlow; // 舞台中心柔光聚光灯色
    Gdiplus::Color stickerNeon;    // 标志性高饱和荧光贴纸色 (如 CashApp 荧光绿 #00D632)
    Gdiplus::Color primaryAccent;  // 右侧主操作按钮强调色
    Gdiplus::Color tagBlue;        // 右侧 #标签 强调色
};

/**
 * @brief 沉浸式自习室场景抽象基类 (StudyScene)
 * 体现继承与多态核心考点 1：
 * 每个派生场景类拥有独立的大字海报宣言、3D质感主视觉主体绘制、荧光贴纸组、环境粒子动效与专属加成系数
 */
class StudyScene {
public:
    virtual ~StudyScene() = default;

    virtual int getSceneId() const = 0;
    virtual std::wstring getSceneName() const = 0;

    // 背景巨幅双行粗黑无衬线宣言（致敬参考视频 "FOOD. / NO FEES." 叠层排版）
    virtual std::wstring getPosterLine1() const = 0;
    virtual std::wstring getPosterLine2() const = 0;
    virtual std::wstring getBottomSlogan() const = 0;
    virtual std::wstring getCompanionQuote() const = 0;

    // 多态获取当前场景视觉色板与专注能量加成倍率
    virtual ScenePalette getPalette() const = 0;
    virtual double getFocusScoreMultiplier() const = 0;

    /**
     * @brief 多态绘制场景环境粒子动效（雨丝、台灯微尘、咖啡热气、森林光斑）
     */
    virtual void renderAmbientMotion(Gdiplus::Graphics& g,
                                     const Gdiplus::RectF& stageRc,
                                     float timeSec) const = 0;

    /**
     * @brief 多态绘制舞台中央（或左右窥视位）的 3D 光影主视觉物件与荧光绿贴纸标签
     * @param centerX 物件水平中心坐标（支持水平无限轮播平滑位移！）
     * @param centerY 物件垂直中心坐标
     * @param scale   缩放比例（主舞台 1.0，左右边缘窥视位 0.86）
     * @param timeSec 全局动画秒数（用于微悬浮呼吸动效）
     */
    virtual void renderHeroTotem(Gdiplus::Graphics& g,
                                 float centerX,
                                 float centerY,
                                 float scale,
                                 float timeSec) const = 0;

protected:
    // 绘制参考视频标志性的荧光绿倾斜价格签贴纸 (Acid-Green Mini Price-Tag Sticker)
    static void drawNeonSticker(Gdiplus::Graphics& g,
                                float cx,
                                float cy,
                                float angleDeg,
                                const wchar_t* label,
                                const Gdiplus::Color& bgCol);

    // 绘制舞台地面柔和接触椭圆阴影 (Realistic Studio Floor Contact Shadow)
    static void drawFloorShadow(Gdiplus::Graphics& g,
                                float cx,
                                float floorY,
                                float rx,
                                float ry);
};

/**
 * @brief 派生场景 1：深夜考研自习室 (ExamDeskScene)
 * 主视觉：琥珀黄铜复古护眼台灯 + 叠放考研真题厚书 + 荧光绿上岸知识点贴纸
 */
class ExamDeskScene : public StudyScene {
public:
    int getSceneId() const override { return 0; }
    std::wstring getSceneName() const override { return L"深夜考研自习室"; }
    std::wstring getPosterLine1() const override { return L"STUDY."; }
    std::wstring getPosterLine2() const override { return L"NO LIMITS."; }
    std::wstring getBottomSlogan() const override { return L"NO DISTRACTIONS. EVER."; }
    std::wstring getCompanionQuote() const override { return L"星光不问赶路人，每一页真题都在靠近录取通知书。"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.25; }

    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale, float timeSec) const override;
};

/**
 * @brief 派生场景 2：雨夜静音图书馆 (RainyLibraryScene)
 * 主视觉：高透琥珀玻璃沙漏与头戴降噪耳机 + 荧光绿静音心流贴纸 + 动态斜落雨丝
 */
class RainyLibraryScene : public StudyScene {
public:
    int getSceneId() const override { return 1; }
    std::wstring getSceneName() const override { return L"雨夜静音图书馆"; }
    std::wstring getPosterLine1() const override { return L"FOCUS."; }
    std::wstring getPosterLine2() const override { return L"NO NOISE."; }
    std::wstring getBottomSlogan() const override { return L"PURE DEEP WORK. ALWAYS."; }
    std::wstring getCompanionQuote() const override { return L"窗外雨声淅沥，馆内笔尖沙沙，此刻心流只属于你。"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.20; }

    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale, float timeSec) const override;
};

/**
 * @brief 派生场景 3：街角早咖自习舱 (AmberCafeScene)
 * 主视觉：高光金琥珀冷萃玻璃壶（致敬参考视频高光黄色瓶身质感）+ 荧光绿清醒贴纸 + 袅袅蒸汽
 */
class AmberCafeScene : public StudyScene {
public:
    int getSceneId() const override { return 2; }
    std::wstring getSceneName() const override { return L"街角早咖自习舱"; }
    std::wstring getPosterLine1() const override { return L"AWAKE."; }
    std::wstring getPosterLine2() const override { return L"NO SLUMP."; }
    std::wstring getBottomSlogan() const override { return L"ZERO PROCRASTINATION. EVER."; }
    std::wstring getCompanionQuote() const override { return L"一杯冰美式唤醒清晨脑力，攻克最难的数学压轴题。"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.15; }

    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale, float timeSec) const override;
};

/**
 * @brief 派生场景 4：森林氧吧木屋 (ForestBonsaiScene)
 * 主视觉：圆润暖陶盆琴叶榕绿植与计时器 + 荧光绿连胜贴纸 + 浮动森系微光
 */
class ForestBonsaiScene : public StudyScene {
public:
    int getSceneId() const override { return 3; }
    std::wstring getSceneName() const override { return L"清晨森林木屋"; }
    std::wstring getPosterLine1() const override { return L"CALM."; }
    std::wstring getPosterLine2() const override { return L"NO DOUBT."; }
    std::wstring getBottomSlogan() const override { return L"STEADY PROGRESS. EVERY DAY."; }
    std::wstring getCompanionQuote() const override { return L"不急不躁，按自己的节奏把单词和专业课背得滚瓜烂熟。"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.10; }

    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale, float timeSec) const override;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_STUDY_SCENES_H
