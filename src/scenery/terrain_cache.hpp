#pragma once

#include "terrain.hpp"
#include <jsd/texture_build_cache.hpp>
#include <algorithm>
#include <array>
#include <cstring>
#include <type_traits>

// The cache never contains pointers, scene handles, gameplay state or live
// material bindings. The same upload and district recipes run on both paths.
namespace relay::scenery::terrain_cache {
namespace disk=jsd::texture_build;
using Bytes=std::vector<unsigned char>;
constexpr int groupSize=8;
constexpr std::size_t maxGroup=12u<<20;

struct Writer {
    Bytes bytes;
    template<class T> void put(const T& value) {
        static_assert(std::is_trivially_copyable_v<T>);
        const auto* p=reinterpret_cast<const unsigned char*>(&value);
        bytes.insert(bytes.end(),p,p+sizeof(T));
    }
    template<class T> void list(const std::vector<T>& values) {
        static_assert(std::is_trivially_copyable_v<T>);
        put(unsigned(values.size()));
        if (values.empty()) return;
        const auto* p=reinterpret_cast<const unsigned char*>(values.data());
        bytes.insert(bytes.end(),p,p+values.size()*sizeof(T));
    }

    // The indexer only reuses one of the last eight unique corners. Record
    // the backward distance in one byte. Preserve signed zero differences
    // (and any future non-identical reuse) using the raw representation.
    void mesh(const Mesh& raw,const gfx::IndexedTriangles& indexed) {
        const auto start=bytes.size();
        if (!indexed.indices.empty() && indexed.indices.size()==raw.size()) {
            put(1u);
            list(indexed.vertices);
            put(unsigned(raw.size()));
            unsigned next=0;
            for (std::size_t i=0;i<raw.size();++i) {
                const auto n=indexed.indices[i];
                if (n>next || next-n>8u || std::memcmp(&raw[i],&indexed.vertices[n],sizeof(gfx::Vertex))!=0) break;
                bytes.push_back(static_cast<unsigned char>(next-n));
                if (next==n) ++next;
                if (i+1==raw.size()) return;
            }
            bytes.resize(start);
        }
        put(indexed.indices.empty()?0u:2u);
        list(raw);
    }

    template<class Tile> void write(const Tile& t) {
        put(t.heights);
        put(unsigned(t.refine));
        put(unsigned(t.terrain.surfaces.size()));
        for (const auto& s:t.terrain.surfaces) {
            put(unsigned(s.finish)); put(s.low); put(s.high);
            list(s.manholeVents);
            mesh(s.vertices,s.indexed);
            mesh(s.fineVertices,s.fineIndexed);
        }
    }
};

struct Reader {
    std::span<const unsigned char> bytes;
    template<class T> bool get(T& value) {
        static_assert(std::is_trivially_copyable_v<T>);
        if (bytes.size()<sizeof(T)) return false;
        std::memcpy(&value,bytes.data(),sizeof(T));
        bytes=bytes.subspan(sizeof(T));
        return true;
    }
    template<class T> bool list(std::vector<T>& values) {
        static_assert(std::is_trivially_copyable_v<T>);
        unsigned count;
        if (!get(count) || count>bytes.size()/sizeof(T)) return false;
        values.resize(count);
        if (count) std::memcpy(values.data(),bytes.data(),count*sizeof(T));
        bytes=bytes.subspan(count*sizeof(T));
        return true;
    }
    bool mesh(Mesh& raw,gfx::IndexedTriangles& indexed) {
        unsigned mode;
        if (!get(mode) || mode>2u) return false;
        if (mode!=1u) {
            if (!list(raw) || raw.size()%3u) return false;
            if (mode==2u) indexed=gfx::indexTriangleSoup(raw);
            return true;
        }
        unsigned count;
        if (!list(indexed.vertices) || !get(count) || count%3u || count>bytes.size() ||
            count>9u*indexed.vertices.size()) return false;
        raw.reserve(count);
        indexed.indices.reserve(count);
        unsigned next=0;
        for (const unsigned distance:bytes.first(count)) {
            if (distance>next || distance>8u || next-distance>=indexed.vertices.size()) return false;
            const auto n=next-distance;
            raw.push_back(indexed.vertices[n]);
            indexed.indices.push_back(n);
            if (!distance) ++next;
        }
        bytes=bytes.subspan(count);
        return next==indexed.vertices.size();
    }
    template<class Tile> bool read(Tile& t,unsigned index) {
        unsigned refine,count;
        if (!get(t.heights) || !get(refine) || refine>1u || !get(count) || count>Count) return false;
        t.refine=refine!=0;
        t.terrain.tile=index;
        t.terrain.surfaces.resize(count);
        for (auto& s:t.terrain.surfaces) {
            unsigned finish;
            if (!get(finish) || finish>=Count || !get(s.low) || !get(s.high) || !list(s.manholeVents) ||
                !mesh(s.vertices,s.indexed) || s.vertices.empty() || !mesh(s.fineVertices,s.fineIndexed)) return false;
            s.finish=static_cast<Finish>(finish);
        }
        return true;
    }
};

struct Cache {
    std::filesystem::path dir;
    std::uint64_t build{};
    bool writable{};

    explicit Cache(bool enabled) {
#ifdef RELAY_TERRAIN_BUILD
        if (!enabled) return;
        const auto root=disk::directory();
        if (root.empty()) return;
        constexpr char id[]=RELAY_TERRAIN_BUILD;
        build=disk::checksum({reinterpret_cast<const unsigned char*>(id),sizeof(id)});
        dir=root.parent_path()/"glassport-terrain";
        std::error_code ec;
        std::filesystem::create_directories(dir,ec);
        if (ec) { dir.clear(); return; }
        const auto space=std::filesystem::space(dir,ec);
        writable=!ec && space.available>=(1024ull<<20);
#else
        (void)enabled; // No reproducible build key in standalone tools.
#endif
    }

    template<class Tile,class Bake>
    std::vector<Tile> group(int first,int count,unsigned mask,const Bake& bake,std::atomic_uint& reused) const {
        std::vector<Tile> tiles(count);
        const auto name="tiles-"+std::to_string(first);
        const disk::Slot file(dir,name,{build,std::uint64_t(first),std::uint64_t(count),mask});
        if (file.present()) {
            std::error_code ec;
            const auto size=std::filesystem::file_size(dir/(name+".bin"),ec);
            constexpr auto overhead=sizeof(disk::Key)+sizeof(std::uint64_t);
            if (!ec && size>overhead && size-overhead<=maxGroup) {
                std::array<Bytes,1> payload{Bytes(std::size_t(size-overhead))};
                if (file.load(payload)) {
                    Reader r{payload[0]};
                    int i=0;
                    while (i<count && r.read(tiles[i],unsigned(first+i))) ++i;
                    if (i==count && r.bytes.empty()) {
                        reused.fetch_add(unsigned(count),std::memory_order_relaxed);
                        return tiles;
                    }
                }
            }
        }
        Writer writer;
        for (int i=0;i<count;++i) {
            tiles[i]=bake(first+i);
            if (writable && writer.bytes.size()<=maxGroup) writer.write(tiles[i]);
        }
        if (writable && writer.bytes.size()<=maxGroup)
            file.save(std::array{std::span<const unsigned char>(writer.bytes)});
        return tiles;
    }
};
}
