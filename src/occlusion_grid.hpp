#pragma once

#include <frontier/culling.hpp>
#include <span>

namespace relay {

struct OpaqueFacade {
    rf::V3 corner,horizontal,vertical,normal;
    unsigned buildingLod=~0u;
    bool skyline{};
};

class OcclusionGrid {
public:
    static constexpr float reachMetres=320.f;
    explicit OcclusionGrid(const rf::Mat4& viewProjection,float cameraNear=.1f)
        :viewProjection_(viewProjection),clipDepth_(std::max(near,cameraNear+.05f)) {}

    void add(const OpaqueFacade& face,rf::V3 eye,float range) {
        const auto middle=face.corner+(face.horizontal+face.vertical)*.5f;
        const auto radius=(rf::length(face.horizontal)+rf::length(face.vertical))*.5f;
        add(face,eye,range,middle,radius);
    }

    void add(const OpaqueFacade& face,rf::V3 eye,float range,rf::V3 middle,float radius) {
        if (rf::dot(face.normal,eye-face.corner)<=.08f) return;
        const auto delta=middle-eye;
        const float reach=std::min(reachMetres+radius,range-radius);
        if (reach<=0.f || rf::dot(delta,delta)>reach*reach) return;
        const std::array quad{clip(face.corner),clip(face.corner+face.horizontal),
            clip(face.corner+face.horizontal+face.vertical),clip(face.corner+face.vertical)};
        // A wall alongside the car often straddles the camera plane. Clip in
        // homogeneous coordinates first. Projecting a vertex behind the eye
        // can invert the polygon and hide the wrong side of the street.
        std::array<Point,6> polygon{};
        unsigned count=0;
        auto prev=quad.back();
        for (auto next:quad) {
            if ((prev.depth>=clipDepth_)!=(next.depth>=clipDepth_)) {
                const float t=(clipDepth_-prev.depth)/(next.depth-prev.depth);
                polygon[count++]=screen({std::lerp(prev.x,next.x,t),std::lerp(prev.y,next.y,t),clipDepth_});
            }
            if (next.depth>=clipDepth_) polygon[count++]=screen(next);
            prev=next;
        }
        if (count<3u) return;
        const auto corners=std::span<const Point>{polygon}.first(count);
        const auto rectangle=bounds(corners);
        const int x0=std::max(0,int(std::ceil(rectangle.left))),x1=std::min(columns,int(std::floor(rectangle.right)));
        const int y0=std::max(0,int(std::ceil(rectangle.bottom))),y1=std::min(rows,int(std::floor(rectangle.top)));
        if (x1<=x0 || y1<=y0) return;
        // A clipped edge can be very short. Use the best conditioned
        // triangle of the fan for the reciprocal depth plane.
        const auto& origin=corners[0];
        float turn=0.f;
        unsigned pivot=1;
        for (unsigned i=1;i+1u<count;++i) {
            const auto& a=corners[i];
            const auto& b=corners[i+1u];
            const float area=(a.x-origin.x)*(b.y-origin.y)-(a.y-origin.y)*(b.x-origin.x);
            if (std::abs(area)>std::abs(turn)) { turn=area; pivot=i; }
        }
        if (std::abs(turn)<.001f) return;
        const float orientation=std::copysign(1.f,turn);
        // Reciprocal depth is affine across a projected plane. Bound its
        // minimum over each cell so one distant corner cannot weaken an
        // entire diagonal façade, including the part closest to the camera.
        sealed_=false;
        const auto& east=corners[pivot];
        const auto& far=corners[pivot+1u];
        const float originDepth=1.f/origin.depth;
        const float eastDepth=1.f/east.depth-originDepth,farDepth=1.f/far.depth-originDepth;
        const float depthX=(eastDepth*(far.y-origin.y)-farDepth*(east.y-origin.y))/turn;
        const float depthY=(farDepth*(east.x-origin.x)-eastDepth*(far.x-origin.x))/turn;
        const float minimumDepth=1.f/rectangle.farDepth;
        constexpr float cellRadius=.62f;
        const float depthSlack=cellRadius*(std::abs(depthX)+std::abs(depthY));
        struct Edge { float x,y,limit; };
        std::array<Edge,6> edges;
        unsigned edgeCount=0;
        for (unsigned i=0;i<corners.size();++i) {
            const auto& a=corners[i];
            const auto& b=corners[(i+1u)%corners.size()];
            const float dx=(a.y-b.y)*orientation,dy=(b.x-a.x)*orientation;
            // Every corner of a cell must be inside one solid face, with slack for projection jitter.
            if (dx==0.f && dy==0.f) continue;
            edges[edgeCount++]={dx,dy,dx*a.x+dy*a.y+cellRadius*(std::abs(dx)+std::abs(dy))};
        }
        if (edgeCount<3u) return;
        const auto sides=std::span<const Edge>{edges}.first(edgeCount);
        // A clipped facade is convex. Intersect each edge half-plane
        // once per row, then write the contiguous run of covered cells.
        // This keeps long walls crossing the camera plane cheap to rasterise.
        for (int y=y0;y<y1;++y) {
            const float centerY=float(y)+.5f;
            float left=float(x0),right=float(x1);
            for (const auto& e:sides) {
                const float limit=e.limit-e.y*centerY;
                if (e.x>0.f) left=std::max(left,limit/e.x);
                else if (e.x<0.f) right=std::min(right,limit/e.x);
                else if (limit>=0.f) { right=left; break; }
            }
            if (!(left<right)) continue;
            const int begin=int(std::floor(left+.5f));
            const int end=int(std::ceil(right-.5f));
            if (begin>=end) continue;
            active_=true;
            const float rowDepth=originDepth+depthY*(centerY-origin.y)-depthSlack;
            for (int x=begin;x<end;++x) {
                const float cellDepth=rowDepth+depthX*(float(x)+.5f-origin.x);
                auto& depth=inverseDepth_[std::size_t(y)*columns+x];
                depth=std::max({depth,minimumDepth,cellDepth});
            }
        }
    }

    // Build on the owner thread before the parallel visibility queries.
    // The minimum includes zero for holes. A partial tile with a weak
    // minimum must still be checked at cell resolution.
    void seal() {
        if (!active_ || sealed_) return;
        for (int by=0;by<rows;by+=tile) for (int bx=0;bx<columns;bx+=tile) {
            float depth=inverseDepth_[by*columns+bx];
            for (int y=by;y<by+tile && depth>0.f;++y)
                for (int x=bx;x<bx+tile;++x) depth=std::min(depth,inverseDepth_[y*columns+x]);
            coarse_[(by/tile)*(columns/tile)+bx/tile]=depth;
        }
        sealed_=true;
    }

    // Bound a rotated, scaled local box, including vehicles leaning on
    // banked turns and the scaled placeholder used during model streaming.
    bool hidesTransformed(const rf::Mat4& pose,const rf::VisibilityBounds& local) const {
        if (!active_) return false;
        const auto h=local.halfExtent;
        const auto& m=pose.m;
        const auto extent=[&](unsigned i) {
            return std::abs(m[i])*h.x+std::abs(m[i+4])*h.y+std::abs(m[i+8])*h.z;
        };
        return hides({rf::transformPoint(pose,local.center),{extent(0),extent(1),extent(2)}});
    }

    bool hides(const rf::VisibilityBounds& box) const {
        if (!active_) return false;
        const auto centre=clip(box.center);
        const auto middle=screen(centre);
        const auto& m=viewProjection_.m;
        const auto size=box.halfExtent;
        const float closest=middle.depth-(std::abs(m[3])*size.x+std::abs(m[7])*size.y+std::abs(m[11])*size.z)-.14f;
        if (!(closest>clipDepth_)) return false;
        const float threshold=1.f/closest;
        // A visible sliver at the viewport edge can have an offscreen
        // centre. Only reject it after testing every on-screen cell.
        if (middle.x>=0.f && middle.x<columns && middle.y>=0.f && middle.y<rows &&
            inverseDepth_[std::size_t(middle.y)*columns+std::size_t(middle.x)]<=threshold) return false;
        std::array<Point,8> corners;
        unsigned i=0;
        // Transform the centre once. Opposite corners are symmetric
        // before division by depth, even with a rolled or pitched camera.
        for (const float x:{-size.x,size.x}) for (const float y:{-size.y,size.y}) {
            const float dx=m[0]*x+m[4]*y+m[8]*size.z;
            const float dy=m[1]*x+m[5]*y+m[9]*size.z;
            const float dz=m[3]*x+m[7]*y+m[11]*size.z;
            corners[i++]=screen({centre.x+dx,centre.y+dy,centre.depth+dz});
            corners[i++]=screen({centre.x-dx,centre.y-dy,centre.depth-dz});
        }
        const auto rectangle=bounds(corners);
        const int x0=std::max(0,int(std::floor(rectangle.left))),x1=std::min(columns-1,int(std::floor(rectangle.right)));
        const int y0=std::max(0,int(std::floor(rectangle.bottom))),y1=std::min(rows-1,int(std::floor(rectangle.top)));
        if (x1<x0 || y1<y0) return false;
        const auto covered=[&](int left,int bottom,int right,int top) {
            for (int y=bottom;y<=top;++y) for (int x=left;x<=right;++x)
                if (inverseDepth_[std::size_t(y)*columns+x]<=threshold) return false;
            return true;
        };
        if (!sealed_ || (x1-x0+1)*(y1-y0+1)<tile*tile) return covered(x0,y0,x1,y1);
        for (int by=y0/tile;by<=y1/tile;++by) for (int bx=x0/tile;bx<=x1/tile;++bx) {
            if (coarse_[by*(columns/tile)+bx]>threshold) continue;
            const int l=bx*tile,b=by*tile,r=l+tile-1,t=b+tile-1;
            if (x0<=l && y0<=b && x1>=r && y1>=t) return false;
            if (!covered(std::max(x0,l),std::max(y0,b),std::min(x1,r),std::min(y1,t))) return false;
        }
        return true;
    }

private:
    static constexpr int columns=128,rows=72;
    static constexpr float near=.30f;
    struct Point { float x,y,depth; };
    struct Rectangle { float left,right,bottom,top,farDepth; };
    rf::Mat4 viewProjection_;
    float clipDepth_;
    std::array<float,columns*rows> inverseDepth_{};
    static constexpr int tile=8;
    static_assert(columns%tile==0 && rows%tile==0);
    std::array<float,(columns/tile)*(rows/tile)> coarse_{};
    bool active_{},sealed_{};

    Point clip(rf::V3 p) const {
        const auto& m=viewProjection_.m;
        const float depth=m[3]*p.x+m[7]*p.y+m[11]*p.z+m[15];
        const float x=m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12];
        const float y=m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13];
        return {x,y,depth};
    }
    static Point screen(Point p) {
        const float scale=.5f/std::max(near,p.depth);
        return {(p.x*scale+.5f)*columns,(p.y*scale+.5f)*rows,p.depth};
    }

    static Rectangle bounds(std::span<const Point> points) {
        Rectangle box{points.front().x,points.front().x,points.front().y,points.front().y,points.front().depth};
        for (const auto& p:points.subspan(1)) {
            box.left=std::min(box.left,p.x);
            box.right=std::max(box.right,p.x);
            box.bottom=std::min(box.bottom,p.y);
            box.top=std::max(box.top,p.y);
            box.farDepth=std::max(box.farDepth,p.depth);
        }
        return box;
    }
};
}
