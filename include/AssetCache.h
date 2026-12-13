#ifndef FOCUSFLOW_ASSET_CACHE_H
#define FOCUSFLOW_ASSET_CACHE_H

#include <windows.h>
#include <gdiplus.h>
#include <map>
#include <memory>
#include <string>

namespace FocusFlow {

/**
 * @brief 高性能位图素材加载与预缩放缓存管理器 (AssetCache)
 * 彻底解决 GDI+ 每帧解码与实时缩放高分辨率 PNG 造成的场景切换卡顿：
 * 1. 启动时从 assets/ 目录读取真实手绘涂鸦 Logo 与场景插画 PNG
 * 2. 按目标显示尺寸一次性高质量预渲染为 PixelFormat32bppPARGB（预乘 Alpha 原生屏幕格式）
 * 3. 绘制时执行 1:1 像素级极速贴图（单帧耗时 < 1ms），无任何运行时缩放开销
 */
class AssetCache {
public:
    static AssetCache& instance();

    void initialize(const std::wstring& assetsDir);
    void shutdown();

    /**
     * @brief 获取按指定宽高预缩放并带拍立得/邮票纸质边框的 32bppPARGB 极速位图
     * 若对应尺寸尚未缓存则合成一次并永久驻留内存缓存；若磁盘无该 PNG 返回 nullptr
     */
    Gdiplus::Bitmap* getLogoStamp(int sceneId, int targetW, int targetH);

    /**
     * @brief 获取按指定宽高预缩放并带复古画报杂志画框的 32bppPARGB 主视觉插画位图
     * @param key 例如 L"hero_exam", L"hero_rain", L"hero_cafe", L"hero_grove", L"cabin_closed", L"cabin_open"
     */
    Gdiplus::Bitmap* getHeroCard(const std::wstring& key, int targetW, int targetH);

    /**
     * @brief 获取原始或轻量缩放的纯净贴图（不附加外框）
     */
    Gdiplus::Bitmap* getRawScaled(const std::wstring& key, int targetW, int targetH);

    bool hasAsset(const std::wstring& key) const;

private:
    AssetCache() = default;
    ~AssetCache();
    AssetCache(const AssetCache&) = delete;
    AssetCache& operator=(const AssetCache&) = delete;

    void loadSourcePng(const std::wstring& key, const std::wstring& filename);

    std::wstring assetsDir_;
    std::map<std::wstring, std::unique_ptr<Gdiplus::Bitmap>> sourceBitmaps_;
    std::map<std::wstring, std::unique_ptr<Gdiplus::Bitmap>> scaledCache_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_ASSET_CACHE_H
