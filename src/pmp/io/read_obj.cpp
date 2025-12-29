// Copyright 2011-2022 the Polygon Mesh Processing Library developers.
// Distributed under a MIT-style license, see LICENSE.txt for details.

#include "pmp/io/read_obj.h"
#include "pmp/exceptions.h"

#include <fstream>

namespace pmp {

void read_obj(SurfaceMesh& mesh, const std::filesystem::path& file)
{
    std::ifstream in(file, std::ios::in);
    if (!in.is_open())
        throw std::runtime_error("Failed to open file: " + file.string());

    std::vector<Vertex> vertices;
    std::vector<TexCoord> all_tex_coords;
    std::vector<int> halfedge_tex_idx;

    HalfedgeProperty<TexCoord> tex_coords = mesh.halfedge_property<TexCoord>("h:tex");
    bool with_tex_coord = false;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#' || std::isspace(line[0]))
            continue;

        std::istringstream iss(line);
        iss.imbue(std::locale::classic());

        if (line.starts_with("v ")) {
            float x, y, z;
            iss.ignore(2); // skip "v "
            if (iss >> x >> y >> z)
                mesh.add_vertex(Point(x, y, z));
        }
        else if (line.starts_with("vn ")) {
            float x, y, z;
            iss.ignore(3); // skip "vn "
            if (iss >> x >> y >> z) {
                // normals can be stored here if needed
            }
        }
        else if (line.starts_with("vt ")) {
            float u, v = 0.f;
            iss.ignore(3); // skip "vt "
            if (iss >> u >> v)
                all_tex_coords.emplace_back(u, v);
        }
        else if (line.starts_with("f ")) {
            vertices.clear();
            halfedge_tex_idx.clear();

            std::istringstream face_stream(line.substr(2));
            std::string vertex_token;
            while (face_stream >> vertex_token) {
                std::istringstream vt_split(vertex_token);
                std::string idx_str;
                int component = 0;
                int v_idx = -1, t_idx = -1;

                while (std::getline(vt_split, idx_str, '/')) {
                    if (!idx_str.empty()) {
                        int idx = std::stoi(idx_str);
                        if (idx < 0)
                            idx += mesh.n_vertices() + 1;

                        if (component == 0) v_idx = idx - 1;
                        else if (component == 1) t_idx = idx - 1;
                    }
                    ++component;
                }

                if (v_idx != -1) vertices.emplace_back(v_idx);
                if (t_idx != -1) {
                    halfedge_tex_idx.push_back(t_idx);
                    with_tex_coord = true;
                }
            }

            try {
                const Face f = mesh.add_face(vertices);
                if (with_tex_coord && f.is_valid()) {
                    auto h_fit = mesh.halfedges(f);
                    auto h_end = h_fit;
                    unsigned i = 0;
                    do {
                        tex_coords[*h_fit] = all_tex_coords.at(halfedge_tex_idx.at(i++));
                        ++h_fit;
                    } while (h_fit != h_end);
                }
            } catch (const TopologyException& e) {
                std::cerr << e.what() << '\n';
            }
        }
    }

    if (!with_tex_coord)
        mesh.remove_halfedge_property(tex_coords);
}

} // namespace pmp
