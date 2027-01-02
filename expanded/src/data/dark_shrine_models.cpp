#include "expanded/data/dark_shrine_models.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <functional>
#include <limits>
#include <map>
#include <numbers>
#include <optional>
#include <string_view>
#include <tuple>

#include "expanded/data/chr_pack.hpp"
#include "expanded/data/dark_shrine.hpp"
#include "expanded/data/model_parts.hpp"
#include "expanded/data/rig_math.hpp"

namespace expanded::shrine {

namespace {

// ---- Loose triangles: what the pieces are cut, moved and dressed as.

struct Face {
    std::array<Vec3, 3> at{};
    std::array<Vec2, 3> uv{};
    Vec3                normal{};
    std::string         picture;
};

using Faces = std::vector<Face>;
using Keep = std::function<bool(const Face &)>;

Vec3 Middle(const Face &face) {
    return Scale(Add(Add(face.at[0], face.at[1]), face.at[2]), 1.0 / 3.0);
}

double Low(const Face &face, std::size_t axis) {
    return std::min({face.at[0][axis], face.at[1][axis], face.at[2][axis]});
}

double High(const Face &face, std::size_t axis) {
    return std::max({face.at[0][axis], face.at[1][axis], face.at[2][axis]});
}

// The least and most of |x|.
double NearX(const Face &face) {
    return std::min({std::abs(face.at[0][0]), std::abs(face.at[1][0]), std::abs(face.at[2][0])});
}

double FarX(const Face &face) {
    return std::max({std::abs(face.at[0][0]), std::abs(face.at[1][0]), std::abs(face.at[2][0])});
}

struct Box {
    Vec3 low = {1e9, 1e9, 1e9}, high = {-1e9, -1e9, -1e9};

    Vec3 Middle() const { return Scale(Add(low, high), 0.5); }
};

Box Bounds(const Faces &faces) {
    Box box;
    for (const Face &face : faces) {
        for (std::size_t k = 0; k < 3; k++) {
            box.low[k] = std::min(box.low[k], Low(face, k));
            box.high[k] = std::max(box.high[k], High(face, k));
        }
    }
    return box;
}

void Move(Faces &faces, const std::function<Vec3(const Vec3 &)> &to) {
    for (Face &face : faces) {
        for (Vec3 &point : face.at) {
            point = to(point);
        }
    }
}

void Append(Faces &out, const Faces &more) {
    out.insert(out.end(), more.begin(), more.end());
}

Faces Only(const Faces &faces, const Keep &keep) {
    Faces out;
    std::ranges::copy_if(faces, std::back_inserter(out), keep);
    return out;
}

// The separate shapes in it: triangles joined where their corners meet.
std::vector<std::vector<std::size_t>> Shapes(const Faces &faces) {
    std::map<std::tuple<long, long, long>, std::size_t> corners;
    std::vector<std::size_t>                            parent;
    std::function<std::size_t(std::size_t)>             root = [&](std::size_t i) {
        while (parent[i] != i) {
            i = parent[i] = parent[parent[i]];
        }
        return i;
    };
    std::vector<std::size_t> first;
    for (const Face &face : faces) {
        std::array<std::size_t, 3> ids{};
        for (std::size_t v = 0; v < 3; v++) {
            auto round = [](double x) { return std::lround(x * 100.0); };
            auto [found, made] = corners.try_emplace({round(face.at[v][0]), round(face.at[v][1]), round(face.at[v][2])}, parent.size());
            if (made) {
                parent.push_back(parent.size());
            }
            ids[v] = found->second;
        }
        parent[root(ids[0])] = root(ids[1]);
        parent[root(ids[1])] = root(ids[2]);
        first.push_back(ids[0]);
    }
    std::map<std::size_t, std::vector<std::size_t>> shapes;
    for (std::size_t i = 0; i < faces.size(); i++) {
        shapes[root(first[i])].push_back(i);
    }
    std::vector<std::vector<std::size_t>> out;
    for (auto &[id, members] : shapes) {
        out.push_back(std::move(members));
    }
    return out;
}

Faces Of(const Faces &faces, const std::vector<std::size_t> &members) {
    Faces out;
    for (std::size_t i : members) {
        out.push_back(faces[i]);
    }
    return out;
}

// The shapes whose bounds pass.
Faces Pick(const Faces &faces, const std::function<bool(const Box &)> &keep) {
    Faces out;
    for (const std::vector<std::size_t> &members : Shapes(faces)) {
        if (Faces shape = Of(faces, members); keep(Bounds(shape))) {
            Append(out, shape);
        }
    }
    return out;
}

void Turn(Face &face) {
    std::swap(face.at[1], face.at[2]);
    std::swap(face.uv[1], face.uv[2]);
    face.normal = Scale(face.normal, -1.0);
}

void FindNormal(Face &face) {
    const Vec3   across = Cross(Add(face.at[1], Scale(face.at[0], -1.0)), Add(face.at[2], Scale(face.at[0], -1.0)));
    const double length = std::sqrt(Dot(across, across));
    face.normal = length > 0.0 ? Scale(across, 1.0 / length) : across;
}

// Each triangle wound to face the way toward says: a value under 0 for its middle and normal turns it.
void FaceBy(Faces &faces, const std::function<double(const Vec3 &, const Vec3 &)> &toward) {
    for (Face &face : faces) {
        FindNormal(face);
        if (toward(Middle(face), face.normal) < 0.0) {
            Turn(face);
        }
    }
}

// Each wound to face out of its own shape.
void FaceOut(Faces &faces) {
    for (const std::vector<std::size_t> &members : Shapes(faces)) {
        const Vec3 middle = Bounds(Of(faces, members)).Middle();
        for (std::size_t i : members) {
            FindNormal(faces[i]);
            if (Dot(Add(Middle(faces[i]), Scale(middle, -1.0)), faces[i].normal) < 0.0) {
                Turn(faces[i]);
            }
        }
    }
}

// Four corners in order round, and where they lie on the picture.
void Quad(Faces &out, const std::string &picture, const std::array<Vec3, 4> &at, const std::array<Vec2, 4> &uv) {
    for (auto [b, c] : {
             std::pair<std::size_t, std::size_t>{1, 2},
             {2, 3}
    }) {
        out.push_back({
            .at = {at[0], at[b], at[c]},
            .uv = {uv[0], uv[b], uv[c]},
            .picture = picture
        });
    }
}

// ---- Meshes read into them, and laid out from them.

std::string PictureOf(const MdtMesh &mesh, int material) {
    return NameAt(mesh.materials.at(static_cast<std::size_t>(material)), MdtMesh::kMaterialTexture, 0x20);
}

// A submesh's triangles as its records: a strip's every other one turned.
std::vector<std::array<std::vector<int>, 3>> Triangles(const MdtMesh::Submesh &sub) {
    std::vector<std::array<std::vector<int>, 3>> out;
    const auto                                  &r = sub.records;
    for (std::size_t i = 0; i + 2 < r.size(); i += sub.prim == 3 ? 3 : 1) {
        const bool turned = sub.prim != 3 && (i & 1) != 0;
        out.push_back({r[i], r[i + (turned ? 2 : 1)], r[i + (turned ? 1 : 2)]});
    }
    return out;
}

// A frame's mesh as its model stands.
Faces ReadFaces(std::span<const unsigned char> mds, const MdsFrame &frame) {
    const MdtMesh mesh = MdtMesh::Parse(MdtAt(mds, static_cast<std::size_t>(frame.mesh)));
    Faces         out;
    for (const MdtMesh::Submesh &sub : mesh.submeshes) {
        const std::string picture = PictureOf(mesh, sub.material);
        for (const auto &triangle : Triangles(sub)) {
            if (triangle[0][0] == triangle[1][0] || triangle[1][0] == triangle[2][0] || triangle[0][0] == triangle[2][0]) {
                continue;
            }
            Face face{.picture = picture};
            for (std::size_t v = 0; v < 3; v++) {
                const auto &p = mesh.positions.at(static_cast<std::size_t>(triangle[v][0]));
                const auto &t = mesh.uvs.at(static_cast<std::size_t>(triangle[v][2]));
                face.at[v] = XformPt(frame.world, {p[0], p[1], p[2]});
                face.uv[v] = {t[0], t[1]};
            }
            out.push_back(std::move(face));
        }
    }
    return out;
}

Faces ReadFrame(std::span<const unsigned char> mds, std::string_view name) {
    const std::vector<MdsFrame> frames = ReadMdsSkeleton(mds);
    const MdsFrame             *frame = FindFrame(frames, name);
    if (frame == nullptr || frame->mesh == 0) {
        Bad(std::format("the model has no mesh {}", name));
    }
    return ReadFaces(mds, *frame);
}

constexpr std::string_view kMdsMagic("MDS\0", 4);

std::size_t FindModel(std::span<const unsigned char> file, std::size_t from) {
    auto found = std::ranges::search(file.subspan(std::min(from, file.size())), kMdsMagic,
                                     [](unsigned char a, char b) { return a == static_cast<unsigned char>(b); });
    return static_cast<std::size_t>(found.begin() - file.begin());
}

// The first mesh named frame, of count triangles when that is given, in any model of a town's scene: as it
// stands in its model, or in its own axes.
Faces ReadFromScene(std::span<const unsigned char> scene, std::string_view frame, std::size_t count = 0, bool own_axes = false) {
    for (std::size_t at = FindModel(scene, 0); at < scene.size(); at = FindModel(scene, at + 4)) {
        std::span<const unsigned char> mds = scene.subspan(at);
        if (Get32(mds, mds::kTableAt) != mds::kTable || Get32(mds, mds::kCountAt) > 4000) {
            continue;
        }
        for (MdsFrame node : ReadMdsSkeleton(mds)) {
            if (node.name == frame && node.mesh != 0) {
                if (own_axes) {
                    node.world = MatFromRT(kIdentity, {0, 0, 0});
                }
                if (Faces faces = ReadFaces(mds, node); count == 0 || faces.size() == count) {
                    return faces;
                }
            }
        }
    }
    Bad(std::format("the scene has no mesh {}", frame));
}

// A named piece of the Gallery of Time: the model after its name.
std::span<const unsigned char> GalleryPiece(std::span<const unsigned char> gallery, const std::string &name) {
    const std::string key = name + '\0';
    auto              found = std::ranges::search(gallery, key, [](unsigned char a, char b) { return a == static_cast<unsigned char>(b); });
    const std::size_t at = FindModel(gallery, static_cast<std::size_t>(found.begin() - gallery.begin()));
    if (found.empty() || at >= gallery.size()) {
        Bad(std::format("the Gallery of Time has no piece {}", name));
    }
    return gallery.subspan(at);
}

// An MDT of the triangles, flat shaded, a material a picture on the room's own.
Bytes BuildMesh(std::span<const unsigned char> room, const Faces &faces) {
    const std::vector<MdsFrame> frames = ReadMdsSkeleton(room);
    const MdsFrame             *templ = FindFrame(frames, "obj34");
    if (templ == nullptr || templ->mesh == 0) {
        Bad("the shrine has no mesh obj34");
    }
    MdtMesh     mesh = MdtMesh::Parse(MdtAt(room, static_cast<std::size_t>(templ->mesh)));
    const Bytes material = mesh.materials.at(0);
    mesh.materials.clear();
    mesh.submeshes.clear();
    mesh.positions.clear();
    mesh.normals.clear();
    mesh.uvs.clear();

    using Value = std::array<double, 4>;
    std::map<Value, int> positions, normals, uvs;
    auto                 index = [](std::map<Value, int> &known, std::vector<Value> &out, Value value) {
        for (double &v : value) {
            v = static_cast<double>(static_cast<float>(v));
        }
        auto [found, made] = known.try_emplace(value, static_cast<int>(out.size()));
        if (made) {
            out.push_back(value);
        }
        return found->second;
    };
    std::map<std::string, MdtMesh::Submesh> by_picture;
    for (const Face &face : faces) {
        const Vec3 across = Cross(Add(face.at[1], Scale(face.at[0], -1.0)), Add(face.at[2], Scale(face.at[0], -1.0)));
        if (Dot(across, across) < 1e-10) {
            continue;
        }
        MdtMesh::Submesh &sub = by_picture[face.picture];
        for (std::size_t v = 0; v < 3; v++) {
            sub.records.push_back({index(positions, mesh.positions, {face.at[v][0], face.at[v][1], face.at[v][2], 1.0}),
                                   index(normals, mesh.normals, {face.normal[0], face.normal[1], face.normal[2], 1.0}),
                                   index(uvs, mesh.uvs, {face.uv[v][0], face.uv[v][1], 1.0, 0.0})});
        }
    }
    for (auto &[picture, sub] : by_picture) {
        sub.prim = 3;
        sub.material = static_cast<int>(mesh.materials.size());
        Bytes own = material;
        std::fill_n(own.begin() + MdtMesh::kMaterialTexture, 0x20, static_cast<unsigned char>(0));
        std::ranges::copy(picture, own.begin() + MdtMesh::kMaterialTexture);
        mesh.materials.push_back(std::move(own));
        mesh.submeshes.push_back(std::move(sub));
    }
    for (auto &[block, pad] : mesh.pads) {
        pad.clear();
    }
    mesh.AlignDisplayList();
    return mesh.Build();
}

struct Part {
    std::string name;
    Faces       faces;
    Vec3        about = {0, 0, 0}; // its frame's place, which it turns about
};

// A model of named meshes under a root.
Model BuildModel(std::span<const unsigned char> room, const std::vector<Part> &parts) {
    Model                             model;
    std::vector<Bytes>                records = {FrameRecord(0, "null", -1)};
    std::vector<std::optional<Bytes>> meshes = {std::nullopt};
    for (Part part : parts) {
        auto &[name, faces, about] = part;
        Move(faces, [&about](const Vec3 &p) { return Add(p, Scale(about, -1.0)); });
        records.push_back(FrameRecord(static_cast<int>(records.size()), name, 0, kIdentity, about));
        meshes.emplace_back(BuildMesh(room, faces));
        for (const Face &face : faces) {
            model.pictures.insert(face.picture);
        }
    }
    model.mds = LayOutMds(room, std::move(records), meshes);
    return model;
}

// ---- The scaffold, in its own frame: the urn's axis at the origin and +z out from it; it stands turned half round,
// behind the urn.

// Its wood, Muska Lacka's: three weathered boards on the sheet, the grain down it, and its straw rope, in pixels.
constexpr const char                          *kWood = "e04t02", *kBannerCloth = "d06v01";
constexpr double                               kWoodSheet = 256.0;
constexpr std::array<std::array<double, 4>, 4> kWoods = {
    {{128, 2, 160, 62}, {160, 2, 190, 62}, {129, 68, 159, 158}, {180, 186, 226, 240}}
};
constexpr int kRope = 3;

// A length of wood from one end to the other, or a turn of rope round a pole: how wide and deep, which wood, and for each of its
// four sides where on the wood it starts across (and whether its grain runs on or back: a bit a side).
struct Length {
    std::array<float, 3> from, to;
    float                wide, deep;
    int                  wood;
    std::array<float, 4> across;
    unsigned             runs_on;
};

// The four poles, the sides' bearers, rails, braces and hand rails, those across, the boards, the back's hand rails, the
// ropes and the boards left lying.
constexpr Length kLengths[] = {
    {{-16.05f, -0.50f, 46.40f}, {-15.50f, 95.50f, 46.02f}, 3.10f, 3.10f, 1, {180.4f, 162.8f, 173.6f, 171.2f}, 0x5},
    {{-15.87f, -0.50f, 60.84f}, {-15.31f, 98.20f, 61.34f}, 3.10f, 3.10f, 0, {140.3f, 141.1f, 132.9f, 139.6f}, 0x8},
    {{15.71f, -0.50f, 46.14f},  {15.90f, 94.20f, 46.69f},  3.10f, 3.10f, 2, {139.2f, 130.8f, 138.4f, 143.8f}, 0xD},
    {{16.08f, -0.50f, 60.92f},  {15.13f, 84.80f, 60.96f},  3.10f, 3.10f, 0, {136.3f, 149.7f, 136.1f, 131.8f}, 0x5},
    {{-13.00f, 83.60f, 42.94f}, {-12.75f, 83.60f, 64.81f}, 2.60f, 2.80f, 2, {129.8f, 142.4f, 136.4f, 132.9f}, 0xE},
    {{-18.22f, 42.78f, 44.30f}, {-18.00f, 41.78f, 64.08f}, 2.20f, 2.40f, 0, {133.1f, 143.4f, 128.7f, 132.9f}, 0x9},
    {{-18.05f, 0.16f, 45.66f},  {-17.63f, 41.07f, 61.62f}, 1.10f, 2.30f, 0, {134.3f, 134.7f, 155.3f, 139.3f}, 0xD},
    {{-13.81f, 41.26f, 45.95f}, {-13.86f, 0.75f, 61.36f},  1.10f, 2.30f, 2, {135.6f, 146.8f, 146.9f, 147.8f}, 0x0},
    {{-17.80f, 43.42f, 45.85f}, {-17.40f, 81.63f, 61.82f}, 1.10f, 2.30f, 1, {184.2f, 160.9f, 164.4f, 163.5f}, 0xA},
    {{-13.59f, 81.80f, 45.21f}, {-13.62f, 42.42f, 61.78f}, 1.10f, 2.30f, 2, {133.3f, 130.9f, 135.3f, 131.8f}, 0x5},
    {{-13.35f, 90.68f, 44.18f}, {-13.14f, 90.98f, 62.63f}, 1.50f, 1.50f, 0, {136.9f, 153.6f, 130.4f, 155.1f}, 0x3},
    {{-13.33f, 94.46f, 43.88f}, {-13.11f, 94.45f, 63.25f}, 1.50f, 1.50f, 0, {132.0f, 129.4f, 148.2f, 149.4f}, 0x9},
    {{13.47f, 83.60f, 42.91f},  {12.41f, 83.60f, 63.70f},  2.60f, 2.80f, 0, {137.9f, 135.1f, 143.2f, 143.4f}, 0xD},
    {{18.24f, 42.66f, 43.26f},  {17.98f, 41.43f, 63.38f},  2.20f, 2.40f, 0, {142.5f, 141.4f, 153.7f, 136.4f}, 0x6},
    {{17.72f, 0.07f, 45.36f},   {17.63f, 41.27f, 61.72f},  1.10f, 2.30f, 0, {154.2f, 135.8f, 137.9f, 138.0f}, 0x8},
    {{13.78f, 42.65f, 45.64f},  {14.05f, 1.79f, 61.54f},   1.10f, 2.30f, 1, {181.1f, 173.6f, 175.0f, 176.9f}, 0x3},
    {{17.82f, 44.16f, 46.07f},  {17.14f, 82.87f, 61.82f},  1.10f, 2.30f, 2, {131.5f, 139.9f, 152.0f, 143.8f}, 0xE},
    {{13.88f, 80.93f, 46.25f},  {13.56f, 43.50f, 61.55f},  1.10f, 2.30f, 1, {183.3f, 160.3f, 172.4f, 161.1f}, 0x3},
    {{13.28f, 90.62f, 45.28f},  {20.11f, 90.80f, 68.23f},  1.50f, 1.50f, 2, {143.1f, 135.7f, 149.0f, 139.6f}, 0x5},
    {{13.42f, 94.69f, 45.75f},  {20.19f, 94.45f, 68.50f},  1.50f, 1.50f, 2, {142.3f, 130.4f, 139.1f, 144.9f}, 0xB},
    {{-17.58f, 82.40f, 58.68f}, {18.07f, 82.40f, 58.33f},  2.40f, 2.60f, 2, {150.7f, 149.6f, 138.7f, 137.5f}, 0x9},
    {{-18.71f, 82.40f, 48.62f}, {18.13f, 82.40f, 49.26f},  2.40f, 2.60f, 2, {144.8f, 150.3f, 131.8f, 149.2f}, 0x2},
    {{-18.86f, 31.10f, 58.60f}, {19.05f, 29.89f, 58.53f},  2.20f, 2.40f, 0, {132.8f, 146.6f, 146.2f, 139.6f}, 0x3},
    {{-16.81f, 3.29f, 58.86f},  {17.21f, 28.05f, 58.93f},  1.10f, 2.30f, 1, {164.3f, 171.7f, 164.5f, 169.6f}, 0xA},
    {{-16.17f, 80.59f, 59.25f}, {16.72f, 55.02f, 58.93f},  1.10f, 2.30f, 2, {143.0f, 150.9f, 150.6f, 141.6f}, 0xC},
    {{-20.46f, 85.74f, 44.65f}, {20.63f, 85.74f, 44.59f},  4.48f, 1.50f, 1, {168.6f, 171.4f, 172.1f, 160.3f}, 0x6},
    {{-21.92f, 85.56f, 49.45f}, {22.69f, 85.56f, 49.47f},  4.48f, 1.50f, 2, {140.0f, 130.8f, 135.9f, 143.7f}, 0x7},
    {{-21.30f, 85.71f, 54.34f}, {19.71f, 85.71f, 54.26f},  4.36f, 1.50f, 0, {134.6f, 129.4f, 140.9f, 154.9f}, 0x9},
    {{-22.68f, 85.65f, 59.09f}, {23.08f, 85.65f, 59.19f},  4.23f, 1.50f, 0, {145.3f, 131.6f, 132.2f, 147.3f}, 0xE},
    {{-23.23f, 85.58f, 63.98f}, {22.28f, 85.58f, 63.98f},  4.47f, 1.50f, 2, {133.6f, 146.8f, 134.4f, 136.2f}, 0xA},
    {{-17.35f, 90.90f, 63.20f}, {6.30f, 90.70f, 67.00f},   1.50f, 1.50f, 1, {181.2f, 185.4f, 168.0f, 168.0f}, 0xB},
    {{-17.33f, 94.50f, 63.22f}, {6.30f, 94.18f, 67.00f},   1.50f, 1.50f, 0, {138.9f, 134.3f, 135.9f, 147.1f}, 0x5},
    {{-15.80f, 40.70f, 46.23f}, {-15.80f, 43.30f, 46.23f}, 3.90f, 3.90f, 3, {190.6f, 205.6f, 202.0f, 186.5f}, 0x5},
    {{-15.57f, 81.50f, 46.07f}, {-15.57f, 84.10f, 46.07f}, 3.90f, 3.90f, 3, {205.3f, 208.0f, 184.8f, 204.9f}, 0x2},
    {{-15.51f, 93.00f, 46.03f}, {-15.51f, 95.60f, 46.03f}, 3.90f, 3.90f, 3, {204.5f, 192.3f, 197.3f, 213.6f}, 0x1},
    {{-15.63f, 40.70f, 61.05f}, {-15.63f, 43.30f, 61.05f}, 3.90f, 3.90f, 3, {193.9f, 213.2f, 208.7f, 196.2f}, 0x7},
    {{-15.40f, 81.50f, 61.26f}, {-15.40f, 84.10f, 61.26f}, 3.90f, 3.90f, 3, {209.0f, 185.5f, 202.6f, 209.9f}, 0x4},
    {{-15.33f, 93.20f, 61.32f}, {-15.33f, 95.80f, 61.32f}, 3.90f, 3.90f, 3, {214.5f, 198.8f, 203.0f, 198.4f}, 0xB},
    {{15.80f, 40.70f, 46.39f},  {15.80f, 43.30f, 46.39f},  3.90f, 3.90f, 3, {198.1f, 211.9f, 197.0f, 189.1f}, 0x7},
    {{15.88f, 81.50f, 46.63f},  {15.88f, 84.10f, 46.63f},  3.90f, 3.90f, 3, {191.3f, 201.3f, 185.9f, 207.7f}, 0x0},
    {{15.90f, 93.00f, 46.69f},  {15.90f, 95.60f, 46.69f},  3.90f, 3.90f, 3, {205.4f, 196.1f, 188.2f, 204.3f}, 0xC},
    {{15.61f, 40.70f, 60.94f},  {15.61f, 43.30f, 60.94f},  3.90f, 3.90f, 3, {212.5f, 209.3f, 212.2f, 185.7f}, 0x9},
    {{15.16f, 81.50f, 60.96f},  {15.16f, 84.10f, 60.96f},  3.90f, 3.90f, 3, {188.2f, 184.1f, 180.7f, 192.9f}, 0x3},
    {{26.00f, 0.80f, 54.00f},   {29.00f, 0.80f, 90.00f},   4.20f, 1.40f, 0, {143.7f, 138.9f, 130.1f, 134.3f}, 0xC},
    {{31.50f, 0.80f, 52.00f},   {30.60f, 2.00f, 85.00f},   4.20f, 1.40f, 1, {166.2f, 168.8f, 175.9f, 160.1f}, 0xE},
    {{-24.00f, 0.80f, 58.00f},  {-29.00f, 0.80f, 84.00f},  4.20f, 1.40f, 0, {141.4f, 155.2f, 147.4f, 142.7f}, 0x6},
};

Faces Wood(const Length &length) {
    Faces                        out;
    const Vec3                   from = {length.from[0], length.from[1], length.from[2]}, to = {length.to[0], length.to[1], length.to[2]};
    const Vec3                   along = Unit(Add(to, Scale(from, -1.0)));
    Vec3                         up = std::abs(along[1]) < 0.8 ? Vec3{0, 1, 0} : Vec3{0, 0, 1};
    const std::array<double, 4> &wood = kWoods[static_cast<std::size_t>(length.wood)];
    up = Unit(Add(up, Scale(along, -Dot(up, along))));
    const Vec3                side = Cross(along, up), w = Scale(side, length.wide / 2.0), h = Scale(up, length.deep / 2.0);
    const std::array<Vec3, 4> corners = {Add(w, h), Add(Scale(w, -1.0), h), Add(Scale(w, -1.0), Scale(h, -1.0)), Add(w, Scale(h, -1.0))};
    for (std::size_t i = 0; i < 4; i++) {
        const std::size_t next = (i + 1) % 4;
        const double      wide = std::min(wood[2] - wood[0], std::max(3.0, (i % 2 == 0 ? length.wide : length.deep) * 2.6));
        const bool        on = (length.runs_on >> i & 1) != 0;
        const double      x0 = length.across[i] / kWoodSheet, x1 = (length.across[i] + wide) / kWoodSheet;
        const double      a = wood[on ? 1 : 3] / kWoodSheet, b = wood[on ? 3 : 1] / kWoodSheet;
        Quad(out, kWood, {
                             Add(from, corners[i]), Add(to, corners[i]), Add(to, corners[next]), Add(from, corners[next])
        },
             {Vec2{x0, a}, {x0, b}, {x1, b}, {x1, a}});
    }
    if (length.wood != kRope) {
        const double x0 = (wood[0] + 2) / kWoodSheet, x1 = (wood[0] + 8) / kWoodSheet, y0 = (wood[1] + 2) / kWoodSheet, y1 = (wood[1] + 6) / kWoodSheet;
        for (const Vec3 &end : {from, to}) {
            Quad(out, kWood, {
                                 Add(end, corners[0]), Add(end, corners[1]), Add(end, corners[2]), Add(end, corners[3])
            },
                 {Vec2{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}});
        }
    }
    return out;
}

// The castle's carpet hung over the back rail and down past the boards, in folds, its foot a little askew.
Faces Banner() {
    constexpr int    kAcross = 4, kDown = 3;
    constexpr double kWide = 22.0, kTall = 22.0, kLeft = -7.6, kRail = kShrineDeck + 7.4, kBack = 67.15;
    Faces            out;
    auto             at = [&](int a, int b) {
        const double x = (static_cast<double>(a) / kAcross - 0.5) * kWide * (1.0 - 0.03 * b);
        const double y = static_cast<double>(b) / kDown * kTall + (b == kDown ? 0.5 * std::sin(a * 1.9) + 0.25 * a : 0.0);
        const double z = 0.45 * std::sin(a * 2.4 + b * 0.9) * b / kDown + (b > 0 ? 0.35 : 0.0);
        return Vec3{kLeft + x, kRail - y, kBack + z};
    };
    auto uv = [&](int a, int b) { return Vec2{static_cast<double>(a) / kAcross, static_cast<double>(b) / kDown}; };
    for (int b = 0; b < kDown; b++) {
        for (int a = 0; a < kAcross; a++) {
            Quad(out, kBannerCloth, {at(a, b), at(a + 1, b), at(a + 1, b + 1), at(a, b + 1)}, {uv(a, b), uv(a + 1, b), uv(a + 1, b + 1), uv(a, b + 1)});
        }
    }
    return out;
}

// Faces stood at at on their base's middle, scaled, a quarter turned or not.
Faces Stood(Faces faces, double scale, const Vec3 &at, bool quarter = false) {
    const Box  box = Bounds(faces);
    const Vec3 base = {box.Middle()[0], box.low[1], box.Middle()[2]};
    Move(faces, [&](const Vec3 &p) {
        const Vec3 q = Scale(Add(p, Scale(base, -1.0)), scale);
        return Add(quarter ? Vec3{q[2], q[1], -q[0]} : q, at);
    });
    return faces;
}

// Matataki's ladder, off its mushroom house, in the scaffold's wood and a little longer.
Faces Ladder(std::span<const unsigned char> matataki) {
    constexpr std::size_t kHouseFaces = 178;
    constexpr Vec3        kFeet = {-10.55, 0.0, -46.4};
    constexpr double      kTall = 80.2, kLong = 20.0;
    Faces                 ladder = Pick(ReadFromScene(matataki, "beranda", kHouseFaces),
                                        [](const Box &box) { return box.low[0] > -19 && box.high[0] < -2 && box.high[2] < -44; });
    Move(ladder, [&](const Vec3 &p) {
        return Vec3{p[0] - kFeet[0], (p[1] - kFeet[1]) * (kShrineDeck + 0.4) / kTall, kFeet[2] - p[2]};
    });
    for (const std::vector<std::size_t> &members : Shapes(ladder)) {
        // A rail's grain runs up it and a rung's along it, each on a narrow strip of its board.
        const Box                    box = Bounds(Of(ladder, members));
        const bool                   rail = box.high[1] - box.low[1] > kLong;
        const std::array<double, 4> &wood = kWoods[rail ? 2 : 0];
        auto                         run = [&](const Vec3 &p) { return rail ? p[1] : p[0]; };
        auto                         round = [&](const Vec3 &p) { return rail ? p[0] + p[2] : p[1] + p[2]; };
        double                       run0 = 1e9, run1 = -1e9, round0 = 1e9, round1 = -1e9;
        for (std::size_t i : members) {
            for (const Vec3 &p : ladder[i].at) {
                run0 = std::min(run0, run(p)), run1 = std::max(run1, run(p));
                round0 = std::min(round0, round(p)), round1 = std::max(round1, round(p));
            }
        }
        for (std::size_t i : members) {
            ladder[i].picture = kWood;
            for (std::size_t v = 0; v < 3; v++) {
                const Vec3 &p = ladder[i].at[v];
                ladder[i].uv[v] = {(wood[0] + 4 + (rail ? 10 : 7) * (round(p) - round0) / (round1 - round0 + 1e-9)) / kWoodSheet,
                                   (wood[1] + (wood[3] - wood[1]) * (run(p) - run0) / (run1 - run0 + 1e-9)) / kWoodSheet};
            }
        }
    }
    Move(ladder, [](const Vec3 &p) { return Vec3{p[0] - kLadderX, p[1], p[2] - kLadderZ}; });
    return ladder;
}

void TurnHalfRound(Faces &faces) {
    Move(faces, [](const Vec3 &p) { return Vec3{-p[0], p[1], -p[2]}; });
}

} // namespace

Model Scaffold(const Sources &sources) {
    Faces wood;
    for (const Length &length : kLengths) {
        Append(wood, Wood(length));
    }
    // Two of the candles round the urn, off their stands; and the sign (it stands askew in its town), square to the side it
    // has its back to and facing the ladder's.
    Faces candle = Only(Pick(ReadFrame(sources.room, "tubo__m"),
                             [](const Box &box) { return box.low[0] > 43 && box.low[2] > 42 && box.low[1] > 23.7 && box.high[1] < 41; }),
                        [](const Face &face) { return Low(face, 1) > 34; });
    Append(wood, Stood(candle, 0.62, {-18.6, kShrineDeck - 0.1, 50.2}));
    Append(wood, Stood(candle, 0.62, {18.2, kShrineDeck - 0.1, 49.2}));
    Append(wood, Stood(ReadFromScene(sources.muska_lacka, "kanban", 0, true), 0.9, {-12.3, kShrineDeck - 0.2, 54.6}, true));
    TurnHalfRound(wood);
    FaceOut(wood);

    Faces banner = Banner();
    TurnHalfRound(banner);
    FaceBy(banner, [](const Vec3 &, const Vec3 &normal) { return -normal[2]; });
    Append(wood, banner);

    Faces ladder = Ladder(sources.matataki);
    TurnHalfRound(ladder);
    FaceOut(ladder);

    // The castle's candlestick, its openwork cut out by its picture's alpha.
    Faces candlestick;
    for (std::size_t at = FindModel(sources.gallery, 0); candlestick.empty() && at < sources.gallery.size(); at = FindModel(sources.gallery, at + 4)) {
        std::span<const unsigned char> mds = sources.gallery.subspan(at);
        if (Get32(mds, mds::kTableAt) != mds::kTable || Get32(mds, mds::kCountAt) > 4000) {
            continue;
        }
        const std::vector<MdsFrame> frames = ReadMdsSkeleton(mds);
        if (const MdsFrame *frame = FindFrame(frames, "syokudai__S"); frame != nullptr && frame->mesh != 0) {
            candlestick = ReadFaces(mds, *frame);
        }
    }
    if (candlestick.empty()) {
        Bad("the Gallery of Time has no candlestick");
    }
    candlestick = Stood(candlestick, 0.84, {-19.3, kShrineDeck - 0.1, 62.4});
    TurnHalfRound(candlestick);
    FaceOut(candlestick);
    return BuildModel(sources.room, {
                                        {"yagura",        wood       },
                                        {kLadderFrame,    ladder     },
                                        {"syokudai__a40", candlestick}
    });
}

Model FloorExit(const Sources &sources) {
    const Vec3 exit = {kExitAt[0], kExitAt[1], kExitAt[2]};
    auto       placed = [&](Faces faces) {
        Move(faces, [&](const Vec3 &p) { return Add(p, exit); });
        return faces;
    };
    const Vec3 inside = {0, 135, -540}, before = {0, 135, -430};
    auto       facing = [](const Vec3 &point) {
        return [point](const Vec3 &middle, const Vec3 &normal) { return Dot(Add(point, Scale(middle, -1.0)), normal); };
    };
    // A front pillar's side: out of its own middle, 58 from the exit's.
    auto of_pillar = [](const Vec3 &middle, const Vec3 &normal) {
        return Dot(normal, {std::copysign(1.0, middle[0]) * (std::abs(middle[0]) - 58), 0.2, middle[2] + 500});
    };

    Faces fixed, long_hand, short_hand;
    // The alcove but for its own floor and carpet, looking in; and the clock, the ramp up to it and its two fires.
    std::span<const unsigned char> alcove = GalleryPiece(sources.gallery, "d06o01_1.mds"), clock = GalleryPiece(sources.gallery, "d06o02_2.mds");
    for (const MdsFrame &frame : ReadMdsSkeleton(alcove)) {
        if (frame.mesh != 0) {
            Faces faces = placed(Only(ReadFaces(alcove, frame), [](const Face &face) { return High(face, 1) > 0.5; }));
            FaceBy(faces, facing(inside));
            Append(fixed, faces);
        }
    }
    for (const MdsFrame &frame : ReadMdsSkeleton(clock)) {
        if (frame.mesh != 0) {
            Faces faces = placed(ReadFaces(clock, frame));
            FaceOut(faces);
            Append(frame.name == kLongHand ? long_hand : frame.name == kShortHand ? short_hand
                                                                                  : fixed,
                   faces);
        }
    }

    // Its front pillars. The alcove has a quarter of each; the straight corridor the floors join to it has the next, with
    // the arch's front (not the springers of the corridor's own side arches); the last is that one mirrored.
    constexpr double               kShaft = 28.7, kArchFront = 85.7, kPillarSide = 52.0;
    std::span<const unsigned char> corridor = GalleryPiece(sources.gallery, "d06g01_0.mds");
    for (const MdsFrame &frame : ReadMdsSkeleton(corridor)) {
        if (frame.mesh == 0) {
            continue;
        }
        Faces faces = ReadFaces(corridor, frame);
        Move(faces, [](const Vec3 &p) { return Vec3{-p[0], p[1], 160.0 - p[2]}; });
        faces = Only(faces, [&](const Face &face) {
            return Low(face, 2) >= 79.5 && High(face, 2) <= 88.5 && !(High(face, 1) > kShaft && High(face, 2) > 86.5 && NearX(face) > 50);
        });
        for (Face &face : faces) {
            for (Vec3 &point : face.at) {
                point[2] = FarX(face) < 4 ? std::min(point[2], kArchFront) : point[2]; // the arch's rib, flush with its front
            }
        }
        Faces outer = Only(faces, [&](const Face &face) { return NearX(face) >= kPillarSide && High(face, 1) <= kShaft; });
        Move(outer, [](const Vec3 &p) { return Vec3{std::copysign(120.0 - std::abs(p[0]), p[0]), p[1], p[2]}; });
        faces = placed(faces);
        FaceBy(faces, facing(before));
        outer = placed(outer);
        FaceBy(outer, of_pillar);
        Append(fixed, faces);
        Append(fixed, outer);
    }
    // Over each shaft the brickwork carried out to the pillar's width, and its side; and the front's top.
    Faces brick, top;
    for (double side : {-1.0, 1.0}) {
        const double near = side * 60, far = side * 66;
        Quad(brick, "d06b01",
             {
                 Vec3{near, 28.6, 86},
                 {far,  28.6, 86},
                 {far,  77,   86},
                 {near, 77,   86}
        },
             {Vec2{.746, .004}, {.624, .004}, {.624, .932}, {.746, .932}});
        Quad(brick, "d06b01",
             {
                 Vec3{far, 28.6, 86},
                 {far, 28.6, 80},
                 {far, 77,   80},
                 {far, 77,   86}
        },
             {Vec2{.324, .992}, {.477, .992}, {.477, .01}, {.324, .01}});
    }
    brick = placed(brick);
    FaceBy(brick, of_pillar);
    Quad(top, "d06b01",
         {
             Vec3{-66, 77, 86},
             {66,  77, 86},
             {66,  77, 80},
             {-66, 77, 80}
    },
         {Vec2{.01, .01}, {.14, .01}, {.14, .13}, {.01, .13}});
    top = placed(top);
    // The gallery's paving, run on in and turned back on itself at the wall's line so that no seam shows.
    auto paving = [](double x, double z) { return Vec2{.749 + x * .00249, .249 + std::abs(z + 500) * .00249}; };
    Quad(top, "i01t03",
         {
             Vec3{-60, 100, -580},
             {60,  100, -580},
             {60,  100, -500},
             {-60, 100, -500}
    },
         {paving(-60, -580), paving(60, -580), paving(60, -500), paving(-60, -500)});
    FaceBy(top, [](const Vec3 &, const Vec3 &normal) { return normal[1]; });
    Append(fixed, brick);
    Append(fixed, top);
    const Vec3 face = {kClockFace[0], kClockFace[1], kClockFace[2]};
    return BuildModel(sources.room, {
                                        {"deguti", fixed},
                                        {kLongHand, long_hand, face},
                                        {kShortHand, short_hand, face}
    });
}

Bytes Chest(const Sources &sources) {
    constexpr Vec3 kHinge = {0.0, 3.0, -3.0};
    auto           mesh = [&](const char *piece) {
        std::span<const unsigned char> mds = GalleryPiece(sources.gallery, piece);
        const std::vector<MdsFrame>    frames = ReadMdsSkeleton(mds);
        if (frames.empty() || frames[0].mesh == 0) {
            Bad(std::format("the Gallery of Time's {} is not as it was", piece));
        }
        return MdtAt(mds, static_cast<std::size_t>(frames[0].mesh));
    };
    return LayOutMds(sources.room, {FrameRecord(0, "null", -1), FrameRecord(1, "base", 0), FrameRecord(2, "top", 0, kIdentity, kHinge)},
                     {std::nullopt, mesh("iboxs_0.mds"), mesh("iboxs_t.mds")});
}

Bytes Room(const Sources &sources) {
    // The gallery's back wall, its frame obj27__n: 200 wide and 150 high at z -500; the mouth cut in it, hidden behind the
    // exit's front; its stones where they were.
    constexpr const char       *kWall = "obj27__n";
    constexpr double            kPlane = -500.0, kHalfWall = 100.0, kFoot = 100.0, kHead = 250.0, kHalf = 62.0, kTall = 76.5;
    const std::vector<MdsFrame> frames = ReadMdsSkeleton(sources.room);
    const MdsFrame             *frame = FindFrame(frames, kWall);
    if (frame == nullptr || frame->mesh == 0) {
        Bad("the shrine has no back wall");
    }
    MdtMesh mesh = MdtMesh::Parse(MdtAt(sources.room, static_cast<std::size_t>(frame->mesh)));
    int     material = -1, cut = 0;
    for (MdtMesh::Submesh &sub : mesh.submeshes) {
        MdtMesh::Submesh kept{.prim = 3, .material = sub.material, .records = {}};
        for (const auto &triangle : Triangles(sub)) {
            const bool wall = std::ranges::all_of(triangle, [&](const std::vector<int> &r) {
                return std::abs(mesh.positions.at(static_cast<std::size_t>(r[0]))[2] - kPlane) < 1.0;
            });
            if (wall) {
                material = sub.material;
                cut++;
            } else {
                kept.records.insert(kept.records.end(), triangle.begin(), triangle.end());
            }
        }
        sub = std::move(kept);
    }
    if (cut != 3) {
        Bad("the shrine's back wall is not as it was");
    }
    MdtMesh::Submesh round{.prim = 3, .material = material, .records = {}};
    mesh.normals.push_back({0, 0, 1, 1});
    for (const auto &[x0, x1, y0, y1] : {
             std::array{-kHalfWall, -kHalf,    kFoot,         kHead},
             std::array{kHalf,      kHalfWall, kFoot,         kHead},
             std::array{-kHalf,     kHalf,     kFoot + kTall, kHead}
    }) {
        const int first = static_cast<int>(mesh.positions.size()), uv = static_cast<int>(mesh.uvs.size());
        for (const auto &[x, y] : {
                 std::pair{x0, y0},
                 {x1, y0},
                 {x1, y1},
                 {x0, y1}
        }) {
            mesh.positions.push_back({x, y, kPlane, 1});
            mesh.uvs.push_back({.749 + x * .00249, (y - kFoot) / (kHead - kFoot) * .498, 1, 0});
        }
        for (int corner : {0, 1, 2, 0, 2, 3}) {
            round.records.push_back({first + corner, static_cast<int>(mesh.normals.size()) - 1, uv + corner});
        }
    }
    mesh.submeshes.push_back(std::move(round));
    std::erase_if(mesh.submeshes, [](const MdtMesh::Submesh &sub) { return sub.records.empty(); });
    for (auto &[block, pad] : mesh.pads) {
        pad.clear();
    }
    mesh.AlignDisplayList();
    return ReplaceMeshes(sources.room, {
                                           {kWall, mesh.Build()}
    });
}

} // namespace expanded::shrine
