#include "../include/AssetCache.h"
#include "../include/CollageArt.h"
#include <algorithm>

namespace FocusFlow {

AssetCache& AssetCache::instance() {
    static AssetCache inst;
    return inst;
}

AssetCache::~AssetCache() {
    shutdown();
}

void AssetCache::initialize(const std::wstring& assetsDir) {
    shutdown();
    assetsDir_ = assetsDir;

    loadSourcePng(L"logo_0",       L"logo_exam");
    loadSourcePng(L"logo_1",       L"logo_rain");
    loadSourcePng(L"logo_2",       L"logo_cafe");
    loadSourcePng(L"logo_3",       L"logo_grove");
    loadSourcePng(L"logo_4",       L"logo_mayday");

    loadSourcePng(L"hero_exam",    L"hero_exam");
    loadSourcePng(L"hero_rain",    L"hero_rain");
    loadSourcePng(L"hero_cafe",    L"hero_cafe");
    loadSourcePng(L"hero_grove",   L"hero_grove");
    loadSourcePng(L"cabin_closed", L"cabin_closed");
    loadSourcePng(L"cabin_open",   L"cabin_open");
}

void AssetCache::shutdown() {
    scaledCache_.clear();
    sourceBitmaps_.clear();
}

void AssetCache::loadSourcePng(const std::wstring& key, const std::wstring& baseName) {
    // 兼容 .jpg 与 .png 素材文件
    std::wstring fullPath = assetsDir_ + L"\\" + baseName + L".jpg";
    DWORD attr = GetFileAttributesW(fullPath.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY)) {
        fullPath = assetsDir_ + L"\\" + baseName + L".png";
        attr = GetFileAttributesW(fullPath.c_str());
        if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY)) {
            return;
        }
    }

    Gdiplus::Bitmap src(fullPath.c_str());
    if (src.GetLastStatus() != Gdiplus::Ok || src.GetWidth() == 0 || src.GetHeight() == 0) {
        return;
    }

    // 一次性解码为原生屏幕极速格式 PixelFormat32bppPARGB，彻底释放磁盘文件句柄
    auto copy = std::make_unique<Gdiplus::Bitmap>(
        static_cast<INT>(src.GetWidth()),
        static_cast<INT>(src.GetHeight()),
        PixelFormat32bppPARGB);
    Gdiplus::Graphics g(copy.get());
    g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
    g.DrawImage(&src, 0, 0, static_cast<INT>(src.GetWidth()), static_cast<INT>(src.GetHeight()));

    sourceBitmaps_[key] = std::move(copy);
}

bool AssetCache::hasAsset(const std::wstring& key) const {
    return sourceBitmaps_.find(key) != sourceBitmaps_.end();
}

Gdiplus::Bitmap* AssetCache::getRawScaled(const std::wstring& key, int targetW, int targetH) {
    if (targetW <= 8 || targetH <= 8) return nullptr;
    auto itSrc = sourceBitmaps_.find(key);
    if (itSrc == sourceBitmaps_.end() || !itSrc->second) return nullptr;

    int qw = (targetW / 2) * 2;
    int qh = (targetH / 2) * 2;
    std::wstring cacheKey = L"raw_" + key + L"_" + std::to_wstring(qw) + L"x" + std::to_wstring(qh);
    auto itCache = scaledCache_.find(cacheKey);
    if (itCache != scaledCache_.end()) {
        return itCache->second.get();
    }

    auto dst = std::make_unique<Gdiplus::Bitmap>(qw, qh, PixelFormat32bppPARGB);
    {
        Gdiplus::Graphics g(dst.get());
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        Gdiplus::Bitmap* src = itSrc->second.get();
        float sx = static_cast<float>(qw) / static_cast<float>(src->GetWidth());
        float sy = static_cast<float>(qh) / static_cast<float>(src->GetHeight());
        float sc = (std::max)(sx, sy);
        float dw = src->GetWidth() * sc;
        float dh = src->GetHeight() * sc;
        g.DrawImage(src, Gdiplus::RectF((qw - dw) * 0.5f, (qh - dh) * 0.5f, dw, dh));
    }

    Gdiplus::Bitmap* ptr = dst.get();
    scaledCache_[cacheKey] = std::move(dst);
    return ptr;
}

Gdiplus::Bitmap* AssetCache::getLogoStamp(int sceneId, int targetW, int targetH) {
    if (targetW <= 12 || targetH <= 12) return nullptr;
    std::wstring key = L"logo_" + std::to_wstring(sceneId);
    auto itSrc = sourceBitmaps_.find(key);
    if (itSrc == sourceBitmaps_.end() || !itSrc->second) return nullptr;

    std::wstring cacheKey = L"stamp_" + key + L"_" + std::to_wstring(targetW) + L"x" + std::to_wstring(targetH);
    auto itCache = scaledCache_.find(cacheKey);
    if (itCache != scaledCache_.end()) {
        return itCache->second.get();
    }

    // 预烘焙为手绘涂鸦邮票贴纸块（聚焦中心 72% 涂鸦核心区域 + 墨线外框 + 3px 版画硬阴影）
    auto dst = std::make_unique<Gdiplus::Bitmap>(targetW, targetH, PixelFormat32bppPARGB);
    {
        Gdiplus::Graphics g(dst.get());
        g.Clear(Gdiplus::Color(0, 0, 0, 0));
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        // 3px 实色炭黑硬阴影
        Gdiplus::RectF shRc(3.0f, 3.0f, static_cast<float>(targetW - 4), static_cast<float>(targetH - 4));
        Gdiplus::SolidBrush inkShadow(Gdiplus::Color(255, 28, 27, 25));
        CollageArt::fillRound(g, inkShadow, shRc, 6.0f);

        Gdiplus::RectF cardRc(1.0f, 1.0f, static_cast<float>(targetW - 5), static_cast<float>(targetH - 5));
        Gdiplus::SolidBrush paperBr(Gdiplus::Color(255, 250, 246, 238));
        CollageArt::fillRound(g, paperBr, cardRc, 6.0f);

        Gdiplus::RectF artRc(cardRc.X + 2.0f, cardRc.Y + 2.0f, cardRc.Width - 4.0f, cardRc.Height - 4.0f);
        {
            Gdiplus::GraphicsState st = g.Save();
            Gdiplus::GraphicsPath clip;
            CollageArt::addRoundRect(clip, artRc, 4.5f);
            g.SetClip(&clip, Gdiplus::CombineModeIntersect);

            Gdiplus::Bitmap* src = itSrc->second.get();
            float sw = static_cast<float>(src->GetWidth());
            float sh = static_cast<float>(src->GetHeight());
            // 裁去外圈多余空白，使手绘涂鸦主体饱满充盈整个贴纸徽章！
            Gdiplus::RectF cropSrc(sw * 0.14f, sh * 0.14f, sw * 0.72f, sh * 0.72f);
            g.DrawImage(src, artRc, cropSrc.X, cropSrc.Y, cropSrc.Width, cropSrc.Height, Gdiplus::UnitPixel);
            g.Restore(st);
        }

        Gdiplus::Pen inkPen(Gdiplus::Color(255, 28, 27, 25), 1.8f);
        CollageArt::strokeRound(g, inkPen, cardRc, 6.0f);
    }

    Gdiplus::Bitmap* ptr = dst.get();
    scaledCache_[cacheKey] = std::move(dst);
    return ptr;
}

Gdiplus::Bitmap* AssetCache::getHeroCard(const std::wstring& key, int targetW, int targetH) {
    if (targetW <= 24 || targetH <= 24) return nullptr;
    auto itSrc = sourceBitmaps_.find(key);
    if (itSrc == sourceBitmaps_.end() || !itSrc->second) return nullptr;

    int qw = (targetW / 8) * 8;
    int qh = (targetH / 8) * 8;
    std::wstring cacheKey = L"hero_" + key + L"_" + std::to_wstring(qw) + L"x" + std::to_wstring(qh);
    auto itCache = scaledCache_.find(cacheKey);
    if (itCache != scaledCache_.end()) {
        return itCache->second.get();
    }

    // 预烘焙为复古杂志独立插画卡（棉纸边框 + 5px 实色炭黑硬阴影 + 顶部和纸胶带贴条）
    auto dst = std::make_unique<Gdiplus::Bitmap>(qw + 14, qh + 18, PixelFormat32bppPARGB);
    {
        Gdiplus::Graphics g(dst.get());
        g.Clear(Gdiplus::Color(0, 0, 0, 0));
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        Gdiplus::RectF shRc(8.0f, 11.0f, static_cast<float>(qw), static_cast<float>(qh));
        Gdiplus::SolidBrush shBr(Gdiplus::Color(255, 28, 27, 25));
        CollageArt::fillRound(g, shBr, shRc, 6.0f);

        Gdiplus::RectF frameRc(2.0f, 5.0f, static_cast<float>(qw), static_cast<float>(qh));
        Gdiplus::SolidBrush paperBr(Gdiplus::Color(255, 251, 248, 240));
        CollageArt::fillRound(g, paperBr, frameRc, 6.0f);

        Gdiplus::RectF imgRc(frameRc.X + 8.0f, frameRc.Y + 8.0f, frameRc.Width - 16.0f, frameRc.Height - 16.0f);
        {
            Gdiplus::GraphicsState st = g.Save();
            g.SetClip(imgRc, Gdiplus::CombineModeIntersect);

            Gdiplus::Bitmap* src = itSrc->second.get();
            float sx = imgRc.Width / static_cast<float>(src->GetWidth());
            float sy = imgRc.Height / static_cast<float>(src->GetHeight());
            float sc = (std::max)(sx, sy);
            float dw = src->GetWidth() * sc;
            float dh = src->GetHeight() * sc;
            g.DrawImage(src, Gdiplus::RectF(imgRc.X + (imgRc.Width - dw) * 0.5f,
                                            imgRc.Y + (imgRc.Height - dh) * 0.5f, dw, dh));
            g.Restore(st);
        }

        Gdiplus::Pen innerInk(Gdiplus::Color(160, 28, 27, 25), 1.2f);
        g.DrawRectangle(&innerInk, imgRc.X, imgRc.Y, imgRc.Width, imgRc.Height);

        Gdiplus::Pen outerInk(Gdiplus::Color(255, 28, 27, 25), 2.2f);
        CollageArt::strokeRound(g, outerInk, frameRc, 6.0f);

        // 顶部一条淡芥末黄手账胶带
        CollageArt::tape(g, Gdiplus::PointF(frameRc.X + frameRc.Width * 0.5f, 6.0f),
                         68.0f, 13.0f, -1.8f, Gdiplus::Color(210, 244, 201, 72));
    }

    Gdiplus::Bitmap* ptr = dst.get();
    scaledCache_[cacheKey] = std::move(dst);
    return ptr;
}

} // namespace FocusFlow
