#pragma once

#include <frontier/culling.hpp>
#include <algorithm>
#include <vector>

namespace relay {

// Small, static visibility hierarchy for scene items that keep their original IDs.
class SceneVisibility {
public:
    template <class Bounds>
    void build(unsigned count, Bounds bounds) {
        nodes_.clear();
        items_.clear();
        items_.reserve(count);
        tailItem_=tailNode_=0;
        append(0u,count,bounds,true);
    }

    template <class Bounds>
    void append(unsigned first,unsigned last,Bounds bounds,bool seal=false) {
        if (first==last) return;
        auto begin=static_cast<unsigned>(items_.size());
        for (unsigned id=first;id<last;++id) items_.push_back({bounds(id),id});
        const auto end=static_cast<unsigned>(items_.size());
        // Repack only the newest small trees. Once sealed, a root is never
        // sorted again on the driving thread. Large appends stand alone.
        constexpr unsigned maxTail=512u;
        const unsigned size=end-tailItem_;
        if (size>=maxTail) seal=true;
        if (seal && begin>tailItem_) {
            nodes_.resize(tailNode_);
            if (size<=maxTail) begin=tailItem_;
            else index(tailItem_,begin);
        }
        index(begin,end);
        if (seal) {
            tailItem_=end;
            tailNode_=static_cast<unsigned>(nodes_.size());
        }
    }

    template <class Test, class Visit>
    void query(Test test,Visit visit) const {
        for (unsigned index=0;index<nodes_.size();) {
            const auto& node=nodes_[index];
            if (!test(node.bounds)) {
                index=node.next;
                continue;
            }
            for (unsigned item=node.begin;item<node.end;++item)
                visit(items_[item].id,items_[item].bounds);
            ++index;
        }
    }

    // A child cannot cross a plane its parent is fully inside. Appended
    // chunks have independent roots and must start with all six planes.
    // Range predicates can measure ground distance or full 3D distance.
    // The remaining mask also applies to smaller bounds inside an item.
    template <class Within,class Visit>
    void queryClipped(const rf::CullingFrustum& frustum,Within within,Visit visit) const {
        const auto walk=[&](auto&& recurse,unsigned index,int mask)->void {
            const auto& node=nodes_[index];
            if (!within(node.bounds)) return;
            if (mask) mask=frustum.clip(node.bounds,mask);
            if (mask==rf::CullingFrustum::outside) return;
            for (unsigned child=index+1;child<node.next;child=nodes_[child].next)
                recurse(recurse,child,mask);
            for (unsigned i=node.begin;i<node.end;++i) {
                const auto& item=items_[i];
                if (!within(item.bounds)) continue;
                const int planes=mask?frustum.clip(item.bounds,mask):0;
                if (planes!=rf::CullingFrustum::outside) visit(item.id,item.bounds,planes);
            }
        };
        for (unsigned root=0;root<nodes_.size();root=nodes_[root].next)
            walk(walk,root,rf::CullingFrustum::allPlanes);
    }

    template <class Visit>
    void queryFrustum(const rf::CullingFrustum& frustum,rf::V3 eye,float range,Visit visit) const {
        if (range<=0.f) return;
        const float reach=range*range;
        queryClipped(frustum,[&](const rf::VisibilityBounds& bounds) {
            return bounds.distanceSquared(eye)<=reach;
        },[&](unsigned id,const rf::VisibilityBounds& bounds,int) { visit(id,bounds); });
    }

private:
    struct Item {
        rf::VisibilityBounds bounds;
        unsigned id;
    };
    struct Node {
        rf::VisibilityBounds bounds;
        unsigned begin{},end{},next{};
    };
    std::vector<Item> items_;
    std::vector<Node> nodes_;
    unsigned tailItem_{},tailNode_{};

    void index(unsigned begin,unsigned end) {
        auto lower=items_[begin].bounds.center-items_[begin].bounds.halfExtent;
        auto upper=items_[begin].bounds.center+items_[begin].bounds.halfExtent;
        for (unsigned item=begin+1;item<end;++item) {
            const auto& bounds=items_[item].bounds;
            const auto a=bounds.center-bounds.halfExtent,b=bounds.center+bounds.halfExtent;
            lower={std::min(lower.x,a.x),std::min(lower.y,a.y),std::min(lower.z,a.z)};
            upper={std::max(upper.x,b.x),std::max(upper.y,b.y),std::max(upper.z,b.z)};
        }
        const auto id=unsigned(nodes_.size());
        const auto span=upper-lower;
        nodes_.push_back({{(lower+upper)*.5f,span*.5f}});
        if (end-begin<=12) {
            nodes_[id].begin=begin;
            nodes_[id].end=end;
        } else {
            const unsigned middle=begin+(end-begin)/2;
            const float rf::V3::*axis=span.x>span.z?&rf::V3::x:&rf::V3::z;
            std::nth_element(items_.begin()+begin,items_.begin()+middle,items_.begin()+end,
                [axis](const Item& a,const Item& b) {
                    const float first=a.bounds.center.*axis,second=b.bounds.center.*axis;
                    return first==second?a.id<b.id:first<second;
                });
            index(begin,middle);
            index(middle,end);
        }
        nodes_[id].next=unsigned(nodes_.size());
    }
};

}
