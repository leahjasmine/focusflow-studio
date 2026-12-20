#ifndef FOCUSFLOW_STUDY_SCENES_H
#define FOCUSFLOW_STUDY_SCENES_H

#include <windows.h>
#include <gdiplus.h>
#include <string>

namespace FocusFlow {

struct ScenePalette {
    Gdiplus::Color stageBaseBg;      // 舞台多巴胺主底色
    Gdiplus::Color stageCardBg;      // 舞台中心拼贴画板底色
    Gdiplus::Color primaryPop;       // 场景主高饱和强调色
    Gdiplus::Color secondaryPop;     // 场景撞色副色
    Gdiplus::Color stickerHighlight; // 贴纸亮色
    Gdiplus::Color tagAccent;        // 右侧 #标签 强调色
};

/**
 * @brief 同步给多态场景用于舞台实时贴纸与总览馆渲染的统计快照
 */
struct SceneLiveStats {
    int totalFocusedMinutes = 0;
    int todayFocusedMinutes = 0;
    int totalPomodoros      = 0;
    int totalPoints         = 0;
    int activeDays          = 0;
    int daysUntilExam       = 10;
    int sceneMinutes[6]     = {0, 0, 0, 0, 0, 0};
    int subjectMinutes[4]   = {0, 0, 0, 0}; // 数学 / 英语 / 政治 / 专业课
};

/**
 * @brief 三维场景切换与实时交互姿态参数 (Scene3DMotion)
 * 驱动 6 大 3D 模型的轮播三维翻转、鼠标跟随视差、点击弹性反馈与专注运行态机械律动
 */
struct Scene3DMotion {
    float carouselRel  = 0.0f;  // 轮播相对位移 (-1.2 ~ +1.2)，驱动 3D 旋转飞入飞出
    float mouseYaw     = 0.0f;  // 鼠标水平视差 (-1 ~ +1)
    float mousePitch   = 0.0f;  // 鼠标垂直视差 (-1 ~ +1)
    float clickPulse   = 0.0f;  // 点击或切入时的弹性脉冲 (1.0 -> 0.0)
    bool  timerRunning = false; // 当前场景番茄钟是否正在运行
};

/**
 * @brief 沉浸式自习与放松场景抽象基类 (StudyScene)
 * 体现面向对象继承与多态核心考点 1：
 * 5 个派生子类各自多态实现：
 * - 美式剪贴画风专属场景切换 Logo (renderCollageLogo)
 * - 多巴胺拼贴舞台底纹与动态粒子 (renderAmbientMotion)
 * - 舞台中央主视觉物件 / 可推门交互小木屋 (renderHeroTotem)
 */
class StudyScene {
public:
    virtual ~StudyScene() = default;

    virtual int getSceneId() const = 0;
    virtual std::wstring getSceneName() const = 0;
    virtual std::wstring getEnglishStickerWord() const = 0;

    virtual std::wstring getPosterLine1() const = 0;
    virtual std::wstring getPosterLine2() const = 0;
    virtual std::wstring getBottomSlogan() const = 0;
    virtual std::wstring getCompanionQuote() const = 0;

    virtual ScenePalette getPalette() const = 0;
    virtual double getFocusScoreMultiplier() const = 0;

    // 各场景专属策划默认专注分钟数与策划主题说明（独立计时器初始值）
    virtual int getDefaultFocusMinutes() const { return 25; }
    virtual std::wstring getCuratedPlanTag() const { return L"标准番茄专注舱"; }

    // 是否为音乐放松室（五月天小木屋返回 true，支持推门交互与音乐播放舱）
    virtual bool isMusicRelaxScene() const { return false; }

    // 是否为 Landing Page 累计专注总时长拼贴总览场景
    virtual bool isSummaryOverviewScene() const { return false; }

    void updateLiveStats(const SceneLiveStats& stats) { liveStats_ = stats; }
    const SceneLiveStats& getLiveStats() const { return liveStats_; }

    /**
     * @brief 多态绘制美式拼贴风场景切换贴纸 Logo（白边模切贴纸 + 气泡描边字 + 迷你拼贴装饰）
     */
    virtual void renderCollageLogo(Gdiplus::Graphics& g,
                                   const Gdiplus::RectF& badgeRc,
                                   bool isActive,
                                   bool isHovered,
                                   float timeSec) const = 0;

    /**
     * @brief 多态绘制场景拼贴背景纹理与环境动效
     */
    virtual void renderAmbientMotion(Gdiplus::Graphics& g,
                                     const Gdiplus::RectF& stageRc,
                                     float timeSec) const = 0;

    /**
     * @brief 多态绘制舞台中央主视觉物件（小木屋场景同时根据 doorOpen01 渲染推门进屋过程）
     * @param doorOpen01 0.0f=门外木屋外观, 0~1=木门透视推开中, 1.0f=进入屋内音乐放松空间
     * @param musicPlaying 当前音乐是否正在播放（驱动黑胶旋转与 MojoFamily 律动）
     */
    virtual void renderHeroTotem(Gdiplus::Graphics& g,
                                 float centerX,
                                 float centerY,
                                 float scale,
                                 float timeSec,
                                 float doorOpen01 = 0.0f,
                                 bool musicPlaying = false,
                                 const Scene3DMotion& motion = Scene3DMotion{}) const = 0;

protected:
    SceneLiveStats liveStats_;
};

/**
 * @brief 派生场景 1：美式软木板深夜考研室 (ExamDeskScene)
 * 致敬参考图1 Beri's PORTFOLIO 软木留言板 + 图钉 + 亮黄/克莱因蓝贴纸 + 护眼台灯真题书
 */
class ExamDeskScene : public StudyScene {
public:
    int getSceneId() const override { return 0; }
    std::wstring getSceneName() const override { return L"深夜考研室"; }
    std::wstring getEnglishStickerWord() const override { return L"EXAM '26"; }
    std::wstring getPosterLine1() const override { return L"STUDY"; }
    std::wstring getPosterLine2() const override { return L"HARD!"; }
    std::wstring getBottomSlogan() const override { return L"BACK TO DREAM · 一战成硕"; }
    std::wstring getCompanionQuote() const override { return L"软木板上钉满目标贴纸，每一页真题都在发光。"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.25; }
    int getDefaultFocusMinutes() const override { return 50; }
    std::wstring getCuratedPlanTag() const override { return L"50m 真题深潜舱 · 推荐高数/专业课大题攻坚"; }

    void renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& badgeRc,
                           bool isActive, bool isHovered, float timeSec) const override;
    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                         float timeSec, float doorOpen01 = 0.0f, bool musicPlaying = false,
                         const Scene3DMotion& motion = Scene3DMotion{}) const override;
};

/**
 * @brief 派生场景 2：波普雨夜图书馆 (RainyLibraryScene)
 * 致敬参考图2 克莱因电光蓝 + 亮红/明黄爆炸星 + 手账网格纸 + 琥珀计时沙漏
 */
class RainyLibraryScene : public StudyScene {
public:
    int getSceneId() const override { return 1; }
    std::wstring getSceneName() const override { return L"雨夜图书馆"; }
    std::wstring getEnglishStickerWord() const override { return L"QUIET!"; }
    std::wstring getPosterLine1() const override { return L"PURE"; }
    std::wstring getPosterLine2() const override { return L"FOCUS"; }
    std::wstring getBottomSlogan() const override { return L"DEEP FLOW · 窗外雨声心流"; }
    std::wstring getCompanionQuote() const override { return L"雨点敲打玻璃窗，思路比任何时候都清晰。"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.30; }
    int getDefaultFocusMinutes() const override { return 90; }
    std::wstring getCuratedPlanTag() const override { return L"90m 全真模考舱 · 推荐整套卷沉浸心流"; }

    void renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& badgeRc,
                           bool isActive, bool isHovered, float timeSec) const override;
    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                         float timeSec, float doorOpen01 = 0.0f, bool musicPlaying = false,
                         const Scene3DMotion& motion = Scene3DMotion{}) const override;
};

/**
 * @brief 派生场景 3：多巴胺野餐早咖舱 (AmberCafeScene)
 * 致敬参考图3 绿黄复古野餐格纹 BREAKFAST + 撕纸冰美式冷萃壶 + 活力橙粉贴纸
 */
class AmberCafeScene : public StudyScene {
public:
    int getSceneId() const override { return 2; }
    std::wstring getSceneName() const override { return L"早咖自习舱"; }
    std::wstring getEnglishStickerWord() const override { return L"BREW!"; }
    std::wstring getPosterLine1() const override { return L"FRESH"; }
    std::wstring getPosterLine2() const override { return L"MIND!"; }
    std::wstring getBottomSlogan() const override { return L"MORNING BOOST · 早八满电"; }
    std::wstring getCompanionQuote() const override { return L"多巴胺早咖唤醒大脑，英语阅读一篇全对。"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.15; }
    int getDefaultFocusMinutes() const override { return 25; }
    std::wstring getCuratedPlanTag() const override { return L"25m 早咖快冲舱 · 推荐高频单词与晨读唤醒"; }
    void renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& badgeRc,
                           bool isActive, bool isHovered, float timeSec) const override;
    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                         float timeSec, float doorOpen01 = 0.0f, bool musicPlaying = false,
                         const Scene3DMotion& motion = Scene3DMotion{}) const override;
};

/**
 * @brief 派生场景 4：美式校园储物柜绿植室 (ForestBonsaiScene)
 * 致敬参考图3 复古墨绿铁皮柜 2025 + 粉色长尾夹 + 拍立得照片拼贴 + 治愈盆栽
 */
class ForestBonsaiScene : public StudyScene {
public:
    int getSceneId() const override { return 3; }
    std::wstring getSceneName() const override { return L"绿植储物柜"; }
    std::wstring getEnglishStickerWord() const override { return L"GROVE"; }
    std::wstring getPosterLine1() const override { return L"KEEP"; }
    std::wstring getPosterLine2() const override { return L"GROWING"; }
    std::wstring getBottomSlogan() const override { return L"STEADY STREAK · 稳步上岸"; }
    std::wstring getCompanionQuote() const override { return L"把每一天的小进步贴进储物柜，静待花开。"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.20; }
    int getDefaultFocusMinutes() const override { return 40; }
    std::wstring getCuratedPlanTag() const override { return L"40m 记忆复盘舱 · 推荐政治背诵与错题整理"; }

    void renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& badgeRc,
                           bool isActive, bool isHovered, float timeSec) const override;
    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                         float timeSec, float doorOpen01 = 0.0f, bool musicPlaying = false,
                         const Scene3DMotion& motion = Scene3DMotion{}) const override;
};

/**
 * @brief 派生场景 5：五月天 · MojoFamily 音乐小木屋 (MaydayCabinScene)
 * 专属交互：门外为挂着串灯与 "MAYDAY 5525" 拼贴木牌的森林暖木屋，点击木门可 3D 推门而入；
 * 屋内有黑胶唱机、蓝色荧光海灯棒、MojoFamily 萌系圆润伙伴与《倔强》《知足》《干杯》拼贴海报墙，
 * 支持边听音乐边放松充电！
 */
class MaydayCabinScene : public StudyScene {
public:
    int getSceneId() const override { return 4; }
    std::wstring getSceneName() const override { return L"五月天音乐屋"; }
    std::wstring getEnglishStickerWord() const override { return L"MAYDAY 5"; }
    std::wstring getPosterLine1() const override { return L"MOJO"; }
    std::wstring getPosterLine2() const override { return L"CABIN 5"; }
    std::wstring getBottomSlogan() const override { return L"MAYDAY 5525 · 推开木门听首歌充充电"; }
    std::wstring getCompanionQuote() const override { return L"累了就推开小木屋的门，和 MojoFamily 一起听首五月天吧！"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.30; }
    bool isMusicRelaxScene() const override { return true; }

    void renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& badgeRc,
                           bool isActive, bool isHovered, float timeSec) const override;
    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                         float timeSec, float doorOpen01 = 0.0f, bool musicPlaying = false,
                         const Scene3DMotion& motion = Scene3DMotion{}) const override;

private:
    static void drawMojoBuddy(Gdiplus::Graphics& g,
                              float cx,
                              float cy,
                              float s,
                              const Gdiplus::Color& bodyCol,
                              const Gdiplus::Color& cheekCol,
                              int buddyKind,
                              float bounce);
};

/**
 * @brief 派生场景 6：多巴胺时光总览馆 (FocusArchiveScene)
 * Landing Page 专属总时长可视化场景：融合 Pinterest 美式小票 SUMMARY BLOCK、D-DAY 拍立得日历贴纸与邮票边框，
 * 在主舞台直观展示累计专注总时长、今日进度、四大科目分布及各房间专注足迹！
 */
class FocusArchiveScene : public StudyScene {
public:
    int getSceneId() const override { return 5; }
    std::wstring getSceneName() const override { return L"时光总览馆"; }
    std::wstring getEnglishStickerWord() const override { return L"TOTAL"; }
    std::wstring getPosterLine1() const override { return L"ALL IN"; }
    std::wstring getPosterLine2() const override { return L"SUMMARY!"; }
    std::wstring getBottomSlogan() const override { return L"FOCUS ARCHIVE · 每一分钟都算数"; }
    std::wstring getCompanionQuote() const override { return L"把攒下的每一分钟贴成勋章，回头看全是上岸的足迹。"; }
    ScenePalette getPalette() const override;
    double getFocusScoreMultiplier() const override { return 1.00; }
    bool isSummaryOverviewScene() const override { return true; }
    std::wstring getCuratedPlanTag() const override { return L"累计专注总时长拼贴展馆 · 实时汇总全场景打卡数据"; }

    void renderCollageLogo(Gdiplus::Graphics& g, const Gdiplus::RectF& badgeRc,
                           bool isActive, bool isHovered, float timeSec) const override;
    void renderAmbientMotion(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc, float timeSec) const override;
    void renderHeroTotem(Gdiplus::Graphics& g, float centerX, float centerY, float scale,
                         float timeSec, float doorOpen01 = 0.0f, bool musicPlaying = false,
                         const Scene3DMotion& motion = Scene3DMotion{}) const override;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_STUDY_SCENES_H
