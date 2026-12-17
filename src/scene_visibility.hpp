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
        append(0u,count,bounds);
    }

    template <class Bounds>
    void append(unsigned first,unsigned last,Bounds bounds) {
        if (first==last) return;
        const auto begin=static_cast<unsigned>(items_.size());
        for (unsigned id=first;id<last;++id) items_.push_back({bounds(id),id});
        index(begin,static_cast<unsigned>(items_.size()));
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
