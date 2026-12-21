#ifndef FOCUSFLOW_STUDIO_3D_H
#define FOCUSFLOW_STUDIO_3D_H

#include <windows.h>
#include <gdiplus.h>
#include <functional>
#include <vector>

namespace FocusFlow {

/**
 * @brief 三维空间向量 (Vec3)
 * 模型坐标系约定：+X 向右，+Y 向上，+Z 朝向屏幕外观察者
 */
struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vec3() = default;
    Vec3(float px, float py, float pz) : x(px), y(py), z(pz) {}

    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }

    static float dot(const Vec3& a, const Vec3& b);
    static Vec3 cross(const Vec3& a, const Vec3& b);
    Vec3 normalized() const;

    static Vec3 rotateX(const Vec3& v, float deg);
    static Vec3 rotateY(const Vec3& v, float deg);
    static Vec3 rotateZ(const Vec3& v, float deg);
    static Vec3 rotateEuler(const Vec3& v, const Vec3& eulerDeg);
};

/**
 * @brief 三维产品摄影透视相机 (Camera3D)
 * 支持 Yaw(水平转台) / Pitch(俯仰视角) / Roll(动态侧倾) 与长焦透视投影
 */
class Camera3D {
public:
    Camera3D(float centerX,
             float centerY,
             float scale,
             float yawDeg,
             float pitchDeg,
             float rollDeg = 0.0f,
             float fovDist = 680.0f);

    Vec3 worldToCam(const Vec3& p) const;
    Vec3 normalToCam(const Vec3& n) const;
    Gdiplus::PointF projectCam(const Vec3& camPt) const;
    Gdiplus::PointF project(const Vec3& worldPt) const;

    // 计算工作室双光源 + Blinn-Phong 高光着色后的材质面颜色
    Gdiplus::Color shadeColor(const Gdiplus::Color& baseCol,
                              const Vec3& camNormal,
                              float specularStrength = 0.28f) const;

private:
    float cx_;
    float cy_;
    float scale_;
    float yawDeg_;
    float pitchDeg_;
    float rollDeg_;
    float fovDist_;
};

/**
 * @brief 轻量级三维体积建模与画家算法深度排序画布 (Studio3DCanvas)
 * 支持立体倒角/锥度键帽块、半透明亚克力外壳、三维圆柱/旋钮/碟片以及贴合 3D 表面的透视文字与 UI 面板
 */
class Studio3DCanvas {
public:
    explicit Studio3DCanvas(const Camera3D& cam);

    const Camera3D& camera() const { return cam_; }

    // 添加标准三维长方体
    void addBox(const Vec3& center,
                const Vec3& size,
                const Gdiplus::Color& color,
                float specular = 0.28f,
                float strokeW = 1.2f,
                const Vec3& localEulerDeg = Vec3(0, 0, 0),
                const Vec3& pivot = Vec3(0, 0, 0),
                float depthBias = 0.0f);

    // 添加上下截面可独立缩放的锥台体（用于机械键盘立体键帽、复古 CRT 显示器外壳、屋顶等）
    void addTaperedBlock(const Vec3& center,
                         float wBottom,
                         float dBottom,
                         float wTop,
                         float dTop,
                         float height,
                         const Gdiplus::Color& color,
                         float specular = 0.30f,
                         float strokeW = 1.2f,
                         const Vec3& localEulerDeg = Vec3(0, 0, 0),
                         const Vec3& pivot = Vec3(0, 0, 0),
                         float depthBias = 0.0f);

    // 添加任意凸四边形 3D 面片
    void addQuad(const Vec3& p0,
                 const Vec3& p1,
                 const Vec3& p2,
                 const Vec3& p3,
                 const Gdiplus::Color& color,
                 float specular = 0.25f,
                 float strokeW = 1.1f,
                 bool doubleSided = false,
                 float depthBias = 0.0f);

    // 添加三维圆柱体 / 圆盘（axis: 0=X轴, 1=Y轴, 2=Z轴）
    void addCylinder(const Vec3& center,
                     float radiusBottom,
                     float radiusTop,
                     float height,
                     int axis,
                     int segments,
                     const Gdiplus::Color& color,
                     float specular = 0.38f,
                     float spinDeg = 0.0f,
                     const Vec3& localEulerDeg = Vec3(0, 0, 0),
                     float depthBias = 0.0f);

    // 添加三维圆环（用于金属钥匙圈、登山扣环等，axis: 1=Y轴平面, 2=XY正平面）
    void addTorusRing(const Vec3& center,
                      float majorRadius,
                      float tubeRadius,
                      int ringSegs,
                      const Gdiplus::Color& color,
                      const Vec3& localEulerDeg = Vec3(0, 0, 0));

    // 在三维空间平面上投射 2D 矢量/文字/贴纸/屏幕 UI（自动生成透视仿射矩阵并参与 Z 深度排序！）
    void addSurfaceLayer(const Vec3& topLeft,
                         const Vec3& topRight,
                         const Vec3& bottomLeft,
                         float logicalW,
                         float logicalH,
                         float depthBias,
                         std::function<void(Gdiplus::Graphics&)> painter,
                         bool cullBackface = true);

    // 按相机空间 Z 深度从远到近排序并一次性渲染至 GDI+
    void flush(Gdiplus::Graphics& g);

private:
    struct RenderCommand {
        float sortZ = 0.0f;
        bool isCallback = false;
        std::vector<Gdiplus::PointF> poly;
        Gdiplus::Color fillCol;
        Gdiplus::Color sheenLight;
        Gdiplus::Color sheenMid;
        Gdiplus::Color sheenDark;
        Gdiplus::Color strokeCol;
        float strokeW = 1.0f;
        bool hasSheen = false;
        bool isMetallic = false;
        bool hasRimEdge = false;
        Gdiplus::REAL matElems[6] = {1, 0, 0, 1, 0, 0};
        std::function<void(Gdiplus::Graphics&)> callback;
    };

    const Camera3D& cam_;
    std::vector<RenderCommand> cmds_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_STUDIO_3D_H
