//================================
// Collision.h　v1.0
//================================
#pragma once

#include "Engine/Common/Math/MathTypes.h"

namespace Game
{
    namespace Math
    {
        // ライン（無限の長さの線）
        struct Line
        {
            Common::Math::Vector3 point;  // 通過地点
            Common::Math::Vector3 vec;    // 線の方向ベクトル
        };

        // プレーン(無限の広さの平面)
        struct Plane
        {
            Common::Math::Vector3 point;   // 平面上の1点
            Common::Math::Vector3 normal;  // 平面の法線ベクトル
            //float d;         // 平面の方程式: ax + by + cz + d = 0 の d
        };

        // セグメント（有限の長さの線分）
        struct Segment
        {
            Common::Math::Vector3 start;  // 始点
            Common::Math::Vector3 end;    // 終点
        };

        // 三角形ポリゴン（有限の広さの平面）
        struct Polygon
        {
            const Common::Math::Vector3 p0;  //頂点0
            const Common::Math::Vector3 p1;  //頂点1
            const Common::Math::Vector3 p2;  //頂点2
        };

        // 球体
        struct Sphere
        {
            Common::Math::Vector3 center;  //中心
            float radius = 0.0f;           // 半径
        };

        // BOX定義
        struct AABB
        {
            Common::Math::Vector3 min;
            Common::Math::Vector3 max;
        };

        // OBB（有向境界箱）構造体の追加
        struct OBB
        {
            Common::Math::Vector3 center;   // 中心座標
            Common::Math::Vector3 extents;  // 中心からの広がり（各軸のサイズの半分）
            Common::Math::Vector3 axis[3];  // ローカル座標のX, Y, Z軸の方向ベクトル（正規化済み）
        };

        //当たり判定
        bool CheckHit(const Line& line, const Plane& plane);        //線(無限の長さ)と平面(無限の大きさ)
        bool CheckHit(const Segment& segment, const Plane& plane);  //線分と平面(無限の大きさ)
        bool CheckHit(const Line& line, const Polygon& polygon);    //線(無限の長さ)とポリゴン
        bool CheckHit(const Line& line, const Polygon& polygon,
                      Common::Math::Vector3& contact);                  //同上
        bool CheckHit(const Segment& segment, const Polygon& polygon);  //線分とポリゴン
        bool CheckHit(const Segment& segment, const Polygon& polygon,
                      Common::Math::Vector3& contact);                //同上
        bool CheckHit(const Sphere& sphere, const Plane& plane);      //球体と平面(無限の大きさ)
        bool CheckHit(const Sphere& sphere, const Polygon& polygon);  //球体とポリゴン
        bool CheckHit(const Sphere& sphere, const Polygon& polygon,
                      Common::Math::Vector3& contact);  //同上
        bool CheckHit(Sphere sphere1, Sphere sphere2);  //球体と球体
        bool CheckHit(Sphere sphere1, Sphere sphere2,
                      Common::Math::Vector3& contact);                                             //同上
        bool CheckHit(AABB p1, AABB p2);                                                           // AABBとAABB
        bool CheckHit(const AABB& a, const AABB& b, Common::Math::Vector3& normal, float& depth);  //同上
        bool CheckHit(const Sphere& sphere, const AABB& aabb, Common::Math::Vector3& contact);     // 球体とAABB
        bool CheckHit(const AABB& aabb, const Polygon& polygon, Common::Math::Vector3& contact);   // Box vs 壁/床

        Common::Math::Vector3 ClosestPointOnAABB(const Common::Math::Vector3& point, const AABB& aabb);

        //内積・外積
        float Dot(const Common::Math::Vector3& v1, const Common::Math::Vector3& v2);
        Common::Math::Vector3 Cross(const Common::Math::Vector3& v1, const Common::Math::Vector3& v2);

        Common::Math::Vector3 ClosestPointOnSegment(const Common::Math::Vector3& point, const Segment& segment);
        float DistanceSquaredPointToSegment(const Common::Math::Vector3& point, const Segment& segment);
        float DistanceSquaredPointToSegment(const Common::Math::Vector3& point, const Segment& segment, Common::Math::Vector3& contact);
        float DistancePointToSegment(const Common::Math::Vector3& point, const Segment& segment);
        float DistancePointToSegment(const Common::Math::Vector3& point, const Segment& segment, Common::Math::Vector3& contact);
        float DistancePointToPlane(const Common::Math::Vector3& point, const Plane& plane);
        Common::Math::Vector3 ProjectPointToPlane(const Common::Math::Vector3& point, const Plane& plane);
        bool PointInTriangle(const Common::Math::Vector3& point, const Polygon& polygon);
        Common::Math::Vector3 ClosestPointOnTriangle(const Common::Math::Vector3& point, const Polygon& polygon);
        Common::Math::Vector3 GetNormal(const Polygon& polygon);

        //球体を当たった後の地点に動かす
        Common::Math::Vector3 MoveSphere(const Segment& capsule,
                                         const float& radius,
                                         const Polygon& polygon,
                                         const Common::Math::Vector3& contact,
                                         float& distance);
        Common::Math::Vector3 MoveSphere(const Sphere& sphere, const Polygon& polygon, const Common::Math::Vector3& contact);

        AABB SetAABB(Common::Math::Vector3 centerposition, float width, float height, float depth);

        // OBB用の衝突判定を追加
        bool CheckHit(const OBB& obb1, const OBB& obb2, Common::Math::Vector3& normal, float& depth);
        bool CheckHit(const Sphere& sphere, const OBB& obb, Common::Math::Vector3& contact);
        bool CheckHit(const OBB& obb, const Polygon& polygon, Common::Math::Vector3& contact);
        Common::Math::Vector3 ClosestPointOnOBB(const Common::Math::Vector3& point, const OBB& obb);
    }  // namespace Math
}  // namespace Game