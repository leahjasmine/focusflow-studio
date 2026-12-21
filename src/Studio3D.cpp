#include "../include/Studio3D.h"
#include "../include/CollageArt.h"
#include <algorithm>
#include <cmath>

namespace FocusFlow {

namespace {
const float kDeg2Rad = 3.1415926535f / 180.0f;

BYTE clampByte(float v) {
    if (v < 0.0f) return 0;
    if (v > 255.0f) return 255;
    return static_cast<BYTE>(v + 0.5f);
}

Vec3 applyLocalTransform(const Vec3& pt,
                         const Vec3& center,
                         const Vec3& eulerDeg,
                         const Vec3& pivot) {
    Vec3 p = pt + center;
    if (std::fabs(eulerDeg.x) > 0.001f ||
        std::fabs(eulerDeg.y) > 0.001f ||
        std::fabs(eulerDeg.z) > 0.001f) {
        p = Vec3::rotateEuler(p - pivot, eulerDeg) + pivot;
    }
    return p;
}
} // namespace

// ============================================================================
// Vec3
// ============================================================================

float Vec3::dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Vec3::cross(const Vec3& a, const Vec3& b) {
    return Vec3(a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x);
}

Vec3 Vec3::normalized() const {
    float len = std::sqrt(x * x + y * y + z * z);
    if (len < 1e-5f) return Vec3(0.0f, 0.0f, 1.0f);
    return Vec3(x / len, y / len, z / len);
}

Vec3 Vec3::rotateX(const Vec3& v, float deg) {
    float r = deg * kDeg2Rad;
    float c = std::cos(r);
    float s = std::sin(r);
    return Vec3(v.x, v.y * c - v.z * s, v.y * s + v.z * c);
}

Vec3 Vec3::rotateY(const Vec3& v, float deg) {
    float r = deg * kDeg2Rad;
    float c = std::cos(r);
    float s = std::sin(r);
    return Vec3(v.x * c + v.z * s, v.y, -v.x * s + v.z * c);
}

Vec3 Vec3::rotateZ(const Vec3& v, float deg) {
    float r = deg * kDeg2Rad;
    float c = std::cos(r);
    float s = std::sin(r);
    return Vec3(v.x * c - v.y * s, v.x * s + v.y * c, v.z);
}

Vec3 Vec3::rotateEuler(const Vec3& v, const Vec3& eulerDeg) {
    Vec3 r = v;
    if (std::fabs(eulerDeg.z) > 0.001f) r = rotateZ(r, eulerDeg.z);
    if (std::fabs(eulerDeg.x) > 0.001f) r = rotateX(r, eulerDeg.x);
    if (std::fabs(eulerDeg.y) > 0.001f) r = rotateY(r, eulerDeg.y);
    return r;
}

// ============================================================================
// Camera3D
// ============================================================================

Camera3D::Camera3D(float centerX,
                   float centerY,
                   float scale,
                   float yawDeg,
                   float pitchDeg,
                   float rollDeg,
                   float fovDist)
    : cx_(centerX),
      cy_(centerY),
      scale_(scale),
      yawDeg_(yawDeg),
      pitchDeg_(pitchDeg),
      rollDeg_(rollDeg),
      fovDist_(fovDist) {}

Vec3 Camera3D::worldToCam(const Vec3& p) const {
    Vec3 r = Vec3::rotateY(p, yawDeg_);
    r = Vec3::rotateX(r, pitchDeg_);
    if (std::fabs(rollDeg_) > 0.001f) {
        r = Vec3::rotateZ(r, rollDeg_);
    }
    return r;
}

Vec3 Camera3D::normalToCam(const Vec3& n) const {
    return worldToCam(n).normalized();
}

Gdiplus::PointF Camera3D::projectCam(const Vec3& camPt) const {
    float denom = (std::max)(110.0f, fovDist_ - camPt.z);
    float persp = fovDist_ / denom;
    return Gdiplus::PointF(cx_ + camPt.x * persp * scale_,
                           cy_ - camPt.y * persp * scale_);
}

Gdiplus::PointF Camera3D::project(const Vec3& worldPt) const {
    return projectCam(worldToCam(worldPt));
}

Gdiplus::Color Camera3D::shadeColor(const Gdiplus::Color& baseCol,
                                    const Vec3& camNormal,
                                    float specularStrength) const {
    Vec3 N = camNormal.normalized();
    // 图4 级工作室三灯摄影棚布光：主暖白柔光箱 + 右后电光轮廓光 + 底部反光板补光
    const Vec3 keyLight    = Vec3(-0.42f, 0.70f, 0.58f).normalized();
    const Vec3 rimLight    = Vec3(0.72f, 0.28f, 0.42f).normalized();
    const Vec3 bounceLight = Vec3(0.08f, -0.68f, 0.36f).normalized();
    const Vec3 viewDir     = Vec3(0.0f, 0.0f, 1.0f);

    float diffKey    = (std::max)(0.0f, Vec3::dot(N, keyLight));
    float diffRim    = (std::max)(0.0f, Vec3::dot(N, rimLight));
    float diffBounce = (std::max)(0.0f, Vec3::dot(N, bounceLight));

    bool metallic = (specularStrength >= 0.44f);
    float ambient = metallic ? 0.38f : 0.46f;
    float lightFactor = ambient + (metallic ? 0.62f : 0.50f) * diffKey +
                        0.22f * diffRim + 0.14f * diffBounce;

    // 鲜明 Blinn-Phong 高光（金属带色高光 + 亮面漆白高光）
    Vec3 halfKey = (keyLight + viewDir).normalized();
    float specAngle = (std::max)(0.0f, Vec3::dot(N, halfKey));
    float specPow = metallic ? 28.0f : 18.0f;
    float specAmt = std::pow(specAngle, specPow) * specularStrength;

    // 轮廓菲涅尔亮边
    float fresnel = std::pow(1.0f - (std::max)(0.0f, N.z), 3.0f) * (metallic ? 0.34f : 0.16f);

    float r = baseCol.GetR() * lightFactor + (metallic ? (baseCol.GetR() * 0.5f + 128.0f) : 255.0f) * specAmt + 210.0f * fresnel;
    float g = baseCol.GetG() * lightFactor + (metallic ? (baseCol.GetG() * 0.5f + 128.0f) : 255.0f) * specAmt + 225.0f * fresnel;
    float b = baseCol.GetB() * lightFactor + (metallic ? (baseCol.GetB() * 0.5f + 128.0f) : 255.0f) * specAmt + 255.0f * fresnel;

    return Gdiplus::Color(baseCol.GetA(), clampByte(r), clampByte(g), clampByte(b));
}

// ============================================================================
// Studio3DCanvas
// ============================================================================

Studio3DCanvas::Studio3DCanvas(const Camera3D& cam) : cam_(cam) {
    cmds_.reserve(96);
}

void Studio3DCanvas::addQuad(const Vec3& p0,
                             const Vec3& p1,
                             const Vec3& p2,
                             const Vec3& p3,
                             const Gdiplus::Color& color,
                             float specular,
                             float strokeW,
                             bool doubleSided,
                             float depthBias) {
    Vec3 c0 = cam_.worldToCam(p0);
    Vec3 c1 = cam_.worldToCam(p1);
    Vec3 c2 = cam_.worldToCam(p2);
    Vec3 c3 = cam_.worldToCam(p3);

    Vec3 n = Vec3::cross(c1 - c0, c3 - c0).normalized();
    bool translucent = (color.GetA() < 242);

    if (n.z <= 0.005f) {
        if (!doubleSided && !translucent) return;
        n = n * -1.0f;
    }

    RenderCommand cmd;
    cmd.isCallback = false;
    cmd.sortZ = (c0.z + c1.z + c2.z + c3.z) * 0.25f + depthBias;
    cmd.poly.resize(4);
    cmd.poly[0] = cam_.projectCam(c0);
    cmd.poly[1] = cam_.projectCam(c1);
    cmd.poly[2] = cam_.projectCam(c2);
    cmd.poly[3] = cam_.projectCam(c3);

    cmd.fillCol = cam_.shadeColor(color, n, specular);
    if (translucent && Vec3::cross(c1 - c0, c3 - c0).z <= 0.0f) {
        // 半透明亚克力背面内壁柔化透明度
        cmd.fillCol = Gdiplus::Color(static_cast<BYTE>(color.GetA() * 0.55f),
                                     cmd.fillCol.GetR(), cmd.fillCol.GetG(), cmd.fillCol.GetB());
    }

    // 计算图4 级金属/亮面渐变光泽色阶
    cmd.isMetallic = (specular >= 0.44f);
    cmd.hasSheen   = !translucent && (specular >= 0.16f);
    if (cmd.hasSheen) {
        float hiBoost = cmd.isMetallic ? 0.48f : 0.24f;
        float midBoost = cmd.isMetallic ? 0.66f : 0.0f;
        float dkFactor = cmd.isMetallic ? 0.62f : 0.78f;
        cmd.sheenLight = CollageArt::lerp(cmd.fillCol, Gdiplus::Color(cmd.fillCol.GetA(), 255, 255, 255), hiBoost);
        cmd.sheenMid   = cmd.isMetallic
            ? CollageArt::lerp(cmd.fillCol, Gdiplus::Color(cmd.fillCol.GetA(), 255, 255, 255), midBoost)
            : cmd.fillCol;
        cmd.sheenDark  = CollageArt::darker(cmd.fillCol, dkFactor);
    }

    cmd.strokeW = strokeW;
    cmd.hasRimEdge = (strokeW > 0.05f && !translucent && n.y > 0.15f);
    if (strokeW > 0.05f) {
        if (translucent) {
            cmd.strokeCol = Gdiplus::Color((std::min)(255, static_cast<int>(color.GetA()) + 55), 255, 255, 255);
        } else {
            // 图4 级材质同色深边（告别生硬纯黑卡通描边，让高饱和金属与烤漆质感通透！）
            cmd.strokeCol = Gdiplus::Color(125,
                                           static_cast<BYTE>(cmd.fillCol.GetR() * 0.36f),
                                           static_cast<BYTE>(cmd.fillCol.GetG() * 0.36f),
                                           static_cast<BYTE>(cmd.fillCol.GetB() * 0.36f));
            cmd.strokeW   = (std::min)(1.0f, strokeW * 0.82f);
        }
    } else {
        cmd.strokeCol = cmd.fillCol;
        cmd.strokeW   = 0.55f; // 极细同色抗锯齿缝合边，彻底消除多边形接缝白线
    }

    cmds_.push_back(std::move(cmd));
}

void Studio3DCanvas::addBox(const Vec3& center,
                            const Vec3& size,
                            const Gdiplus::Color& color,
                            float specular,
                            float strokeW,
                            const Vec3& localEulerDeg,
                            const Vec3& pivot,
                            float depthBias) {
    addTaperedBlock(center, size.x, size.z, size.x, size.z, size.y,
                    color, specular, strokeW, localEulerDeg, pivot, depthBias);
}

void Studio3DCanvas::addTaperedBlock(const Vec3& center,
                                     float wBottom,
                                     float dBottom,
                                     float wTop,
                                     float dTop,
                                     float height,
                                     const Gdiplus::Color& color,
                                     float specular,
                                     float strokeW,
                                     const Vec3& localEulerDeg,
                                     const Vec3& pivot,
                                     float depthBias) {
    float hb = height * 0.5f;
    float xb = wBottom * 0.5f, zb = dBottom * 0.5f;
    float xt = wTop * 0.5f,    zt = dTop * 0.5f;

    // 底面 4 顶点 (y = -hb) 与 顶面 4 顶点 (y = +hb)
    Vec3 v[8] = {
        Vec3(-xb, -hb,  zb), // 0: 前左下
        Vec3( xb, -hb,  zb), // 1: 前右下
        Vec3( xb, -hb, -zb), // 2: 后右下
        Vec3(-xb, -hb, -zb), // 3: 后左下
        Vec3(-xt,  hb,  zt), // 4: 前左上
        Vec3( xt,  hb,  zt), // 5: 前右上
        Vec3( xt,  hb, -zt), // 6: 后右上
        Vec3(-xt,  hb, -zt)  // 7: 后左上
    };
    for (int i = 0; i < 8; ++i) {
        v[i] = applyLocalTransform(v[i], center, localEulerDeg, pivot);
    }

    // 6 个朝外面（逆时针顶点顺序保证法线朝外：cross(p1-p0, p3-p0) 朝外！）
    addQuad(v[0], v[1], v[5], v[4], color, specular, strokeW, false, depthBias);          // Front (+Z)
    addQuad(v[1], v[2], v[6], v[5], color, specular, strokeW, false, depthBias);          // Right (+X)
    addQuad(v[2], v[3], v[7], v[6], color, specular, strokeW, false, depthBias);          // Back  (-Z)
    addQuad(v[3], v[0], v[4], v[7], color, specular, strokeW, false, depthBias);          // Left  (-X)
    addQuad(v[4], v[5], v[6], v[7], color, specular * 1.25f, strokeW, false, depthBias);  // Top   (+Y)
    addQuad(v[3], v[2], v[1], v[0], color, specular * 0.5f, strokeW, false, depthBias);   // Bottom(-Y)
}

void Studio3DCanvas::addCylinder(const Vec3& center,
                                 float radiusBottom,
                                 float radiusTop,
                                 float height,
                                 int axis,
                                 int segments,
                                 const Gdiplus::Color& color,
                                 float specular,
                                 float spinDeg,
                                 const Vec3& localEulerDeg,
                                 float depthBias) {
    if (segments < 8) segments = 8;
    float hh = height * 0.5f;

    auto makeRingPt = [&](float r, float hPos, float angRad) -> Vec3 {
        Vec3 p;
        if (axis == 1) { // Y 轴圆柱
            p = Vec3(std::cos(angRad) * r, hPos, std::sin(angRad) * r);
        } else if (axis == 2) { // Z 轴圆盘/旋钮
            p = Vec3(std::cos(angRad) * r, std::sin(angRad) * r, hPos);
        } else { // X 轴
            p = Vec3(hPos, std::cos(angRad) * r, std::sin(angRad) * r);
        }
        return applyLocalTransform(p, center, localEulerDeg, center);
    };

    std::vector<Vec3> botPts(static_cast<size_t>(segments));
    std::vector<Vec3> topPts(static_cast<size_t>(segments));
    for (int i = 0; i < segments; ++i) {
        float ang = (spinDeg * kDeg2Rad) + (static_cast<float>(i) / segments) * 6.2831853f;
        botPts[static_cast<size_t>(i)] = makeRingPt(radiusBottom, -hh, ang);
        topPts[static_cast<size_t>(i)] = makeRingPt(radiusTop,     hh, ang);
    }

    // 侧面条带（无描边，同色极细边融合出光滑金属/塑料曲面渐变！）
    for (int i = 0; i < segments; ++i) {
        int nxt = (i + 1) % segments;
        if (axis == 1) {
            addQuad(botPts[static_cast<size_t>(nxt)], botPts[static_cast<size_t>(i)],
                    topPts[static_cast<size_t>(i)], topPts[static_cast<size_t>(nxt)],
                    color, specular, 0.0f, false, depthBias);
        } else {
            addQuad(botPts[static_cast<size_t>(i)], botPts[static_cast<size_t>(nxt)],
                    topPts[static_cast<size_t>(nxt)], topPts[static_cast<size_t>(i)],
                    color, specular, 0.0f, false, depthBias);
        }
    }

    // 顶盖与底盖圆盘多边形（使用精确几何法线确保任意 3D 旋转角度下端盖永不翻转闪烁）
    auto pushCap = [&](const std::vector<Vec3>& ring, bool isTop) {
        Vec3 cCenter = makeRingPt(0.0f, isTop ? hh : -hh, 0.0f);
        Vec3 camCenter = cam_.worldToCam(cCenter);

        Vec3 localN(0.0f, 0.0f, 0.0f);
        float sgn = isTop ? 1.0f : -1.0f;
        if (axis == 1) localN = Vec3(0.0f, sgn, 0.0f);
        else if (axis == 2) localN = Vec3(0.0f, 0.0f, sgn);
        else localN = Vec3(sgn, 0.0f, 0.0f);

        Vec3 worldN = Vec3::rotateEuler(localN, localEulerDeg);
        Vec3 n = cam_.normalToCam(worldN);
        if (n.z <= 0.005f) return;

        RenderCommand cmd;
        cmd.isCallback = false;
        cmd.sortZ = camCenter.z + 0.5f + depthBias;
        cmd.poly.resize(static_cast<size_t>(segments));
        for (int i = 0; i < segments; ++i) {
            cmd.poly[static_cast<size_t>(i)] = cam_.project(ring[static_cast<size_t>(i)]);
        }
        cmd.fillCol    = cam_.shadeColor(color, n, specular * 1.3f);
        cmd.isMetallic = (specular >= 0.40f);
        cmd.hasSheen   = (specular >= 0.16f);
        cmd.sheenLight = CollageArt::lerp(cmd.fillCol, Gdiplus::Color(cmd.fillCol.GetA(), 255, 255, 255), cmd.isMetallic ? 0.52f : 0.28f);
        cmd.sheenMid   = cmd.isMetallic ? CollageArt::lerp(cmd.fillCol, Gdiplus::Color(cmd.fillCol.GetA(), 255, 255, 255), 0.72f) : cmd.fillCol;
        cmd.sheenDark  = CollageArt::darker(cmd.fillCol, cmd.isMetallic ? 0.60f : 0.78f);
        cmd.strokeCol  = Gdiplus::Color(125,
                                        static_cast<BYTE>(cmd.fillCol.GetR() * 0.36f),
                                        static_cast<BYTE>(cmd.fillCol.GetG() * 0.36f),
                                        static_cast<BYTE>(cmd.fillCol.GetB() * 0.36f));
        cmd.strokeW    = 0.9f;
        cmd.hasRimEdge = true;
        cmds_.push_back(std::move(cmd));
    };

    if (radiusTop > 0.5f) pushCap(topPts, true);
    if (radiusBottom > 0.5f) pushCap(botPts, false);
}

void Studio3DCanvas::addTorusRing(const Vec3& center,
                                  float majorRadius,
                                  float tubeRadius,
                                  int ringSegs,
                                  const Gdiplus::Color& color,
                                  const Vec3& localEulerDeg) {
    if (ringSegs < 10) ringSegs = 10;
    const int sideSegs = 8;
    for (int i = 0; i < ringSegs; ++i) {
        float u0 = (static_cast<float>(i) / ringSegs) * 6.2831853f;
        float u1 = (static_cast<float>(i + 1) / ringSegs) * 6.2831853f;
        for (int j = 0; j < sideSegs; ++j) {
            float v0 = (static_cast<float>(j) / sideSegs) * 6.2831853f;
            float v1 = (static_cast<float>(j + 1) / sideSegs) * 6.2831853f;

            auto torusPt = [&](float u, float v) -> Vec3 {
                float r = majorRadius + tubeRadius * std::cos(v);
                Vec3 p(r * std::cos(u), r * std::sin(u), tubeRadius * std::sin(v));
                return applyLocalTransform(p, center, localEulerDeg, center);
            };
            addQuad(torusPt(u0, v0), torusPt(u1, v0), torusPt(u1, v1), torusPt(u0, v1),
                    color, 0.55f, 0.0f);
        }
    }
}

void Studio3DCanvas::addSurfaceLayer(const Vec3& topLeft,
                                     const Vec3& topRight,
                                     const Vec3& bottomLeft,
                                     float logicalW,
                                     float logicalH,
                                     float depthBias,
                                     std::function<void(Gdiplus::Graphics&)> painter,
                                     bool cullBackface) {
    if (logicalW < 1.0f || logicalH < 1.0f || !painter) return;

    Vec3 c0 = cam_.worldToCam(topLeft);
    Vec3 c1 = cam_.worldToCam(topRight);
    Vec3 c2 = cam_.worldToCam(bottomLeft);
    Vec3 c3 = c1 + (c2 - c0);

    Gdiplus::PointF s0 = cam_.projectCam(c0);
    Gdiplus::PointF s1 = cam_.projectCam(c1);
    Gdiplus::PointF s2 = cam_.projectCam(c2);

    float cross2D = (s1.X - s0.X) * (s2.Y - s0.Y) - (s1.Y - s0.Y) * (s2.X - s0.X);
    if (cullBackface && cross2D <= 1.5f) return;

    RenderCommand cmd;
    cmd.isCallback  = true;
    cmd.sortZ       = (c0.z + c1.z + c2.z + c3.z) * 0.25f + depthBias;
    cmd.matElems[0] = (s1.X - s0.X) / logicalW;
    cmd.matElems[1] = (s1.Y - s0.Y) / logicalW;
    cmd.matElems[2] = (s2.X - s0.X) / logicalH;
    cmd.matElems[3] = (s2.Y - s0.Y) / logicalH;
    cmd.matElems[4] = s0.X;
    cmd.matElems[5] = s0.Y;
    cmd.callback    = std::move(painter);
    cmds_.push_back(std::move(cmd));
}

void Studio3DCanvas::flush(Gdiplus::Graphics& g) {
    std::stable_sort(cmds_.begin(), cmds_.end(),
                     [](const RenderCommand& a, const RenderCommand& b) {
                         return a.sortZ < b.sortZ;
                     });

    for (const auto& cmd : cmds_) {
        if (cmd.isCallback) {
            Gdiplus::GraphicsState st = g.Save();
            Gdiplus::Matrix m(cmd.matElems[0], cmd.matElems[1],
                              cmd.matElems[2], cmd.matElems[3],
                              cmd.matElems[4], cmd.matElems[5]);
            g.MultiplyTransform(&m, Gdiplus::MatrixOrderPrepend);
            cmd.callback(g);
            g.Restore(st);
        } else if (cmd.poly.size() >= 3) {
            if (cmd.hasSheen) {
                float minX = cmd.poly[0].X, maxX = cmd.poly[0].X;
                float minY = cmd.poly[0].Y, maxY = cmd.poly[0].Y;
                for (size_t i = 1; i < cmd.poly.size(); ++i) {
                    minX = (std::min)(minX, cmd.poly[i].X);
                    maxX = (std::max)(maxX, cmd.poly[i].X);
                    minY = (std::min)(minY, cmd.poly[i].Y);
                    maxY = (std::max)(maxY, cmd.poly[i].Y);
                }
                if (maxX - minX < 2.0f) maxX = minX + 2.0f;
                if (maxY - minY < 2.0f) maxY = minY + 2.0f;
                Gdiplus::LinearGradientBrush lg(
                    Gdiplus::PointF(minX, minY),
                    Gdiplus::PointF(maxX, maxY),
                    cmd.sheenLight, cmd.sheenDark);
                if (cmd.isMetallic) {
                    Gdiplus::Color cols[4] = {cmd.sheenLight, cmd.fillCol, cmd.sheenMid, cmd.sheenDark};
                    Gdiplus::REAL pos[4]   = {0.0f, 0.36f, 0.56f, 1.0f};
                    lg.SetInterpolationColors(cols, pos, 4);
                } else {
                    Gdiplus::Color cols[3] = {cmd.sheenLight, cmd.fillCol, cmd.sheenDark};
                    Gdiplus::REAL pos[3]   = {0.0f, 0.48f, 1.0f};
                    lg.SetInterpolationColors(cols, pos, 3);
                }
                g.FillPolygon(&lg, cmd.poly.data(), static_cast<INT>(cmd.poly.size()));
            } else {
                Gdiplus::SolidBrush br(cmd.fillCol);
                g.FillPolygon(&br, cmd.poly.data(), static_cast<INT>(cmd.poly.size()));
            }

            if (cmd.strokeW > 0.05f) {
                Gdiplus::Pen pen(cmd.strokeCol, cmd.strokeW);
                pen.SetLineJoin(Gdiplus::LineJoinRound);
                g.DrawPolygon(&pen, cmd.poly.data(), static_cast<INT>(cmd.poly.size()));
            }
            if (cmd.hasRimEdge && cmd.poly.size() >= 4) {
                Gdiplus::Pen rimPen(Gdiplus::Color(cmd.isMetallic ? 165 : 105, 255, 255, 255), 0.9f);
                rimPen.SetStartCap(Gdiplus::LineCapRound);
                rimPen.SetEndCap(Gdiplus::LineCapRound);
                g.DrawLine(&rimPen, cmd.poly[0], cmd.poly[1]);
            }
        }
    }
}

} // namespace FocusFlow
