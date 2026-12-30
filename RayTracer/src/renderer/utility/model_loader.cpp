#include "model_loader.h"

#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <iostream>
#include <cstdlib>

struct face {
    std::array<int, 3> vertex_indices;
    std::array<int, 3> normal_indices;
};

std::string model_loader::get_model_path() { 
    #ifndef _MSC_VER
        return "/csl/users/2027jfleming/Desktop/ComputerSystemsLab/RayTracer/assets/obj/";
    #else
        return "C:\\Users\\james\\source\\repos\\RayTracer\\RayTracer\\assets\\obj\\";
    #endif
}

int model_loader::parse_obj_index(const std::string& index, size_t count) {
    if (index.empty()) return -1;

    const int raw_index = std::stoi(index);
    const int resolved_index = (raw_index > 0) ? raw_index - 1 : static_cast<int>(count) + raw_index;

    if (resolved_index < 0 || resolved_index >= static_cast<int>(count)) return -1;
    return resolved_index;
}

int model_loader::parse_face_vertex(const std::string& token, size_t vertex_count, size_t normal_count) {
    const size_t first_slash = token.find('/');
    const std::string vertex_part = token.substr(0, first_slash);

    return parse_obj_index(vertex_part, vertex_count);
}

int model_loader::parse_face_normal(const std::string& token, size_t normal_count) {
    const size_t first_slash = token.find('/');

    if (first_slash == std::string::npos) return -1;

    const size_t second_slash = token.find('/', first_slash + 1);

    if (second_slash == std::string::npos) return -1;

    const std::string normal_part = token.substr(second_slash + 1);
    return parse_obj_index(normal_part, normal_count);
}

std::vector<std::shared_ptr<triangle>> model_loader::load_model(const std::string path, const vec3& offset, const double scale) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file at " << path << std::endl;
        std::abort();
    }

    std::vector<vec3> vertices;
    std::vector<vec3> normals;
    std::vector<face> faces;
    std::string line;

    while (std::getline(file, line)) {
        if (line.size() <= 1) continue;
        if (line.substr(0, 2) == "v ") {
            std::istringstream s(line.substr(2));
            vec3 v;
            s >> v.x >> v.y >> v.z;
            vertices.push_back(v * scale + offset);
        }
        else if (line.substr(0, 3) == "vn ") {
            std::istringstream s(line.substr(3));
            vec3 n;
            s >> n.x >> n.y >> n.z;
            normals.push_back(n);
        }
        else if (line.substr(0, 2) == "f ") {
            std::istringstream s(line.substr(2));

            std::vector<int> vertex_indices;
            std::vector<int> normal_indices;

            std::string token;

            while (s >> token) {
                if (token[0] == '#') break;

                const int vertex_index = parse_face_vertex(token, vertices.size(), normals.size());

                const int normal_index = parse_face_normal(token, normals.size());

                if (vertex_index < 0) {
                    std::cerr << "Invalid vertex index in OBJ face: " << token << '\n';
                    std::abort();
                }

                vertex_indices.push_back(vertex_index);
                normal_indices.push_back(normal_index);
            }

            if (vertex_indices.size() < 3) continue;

            for (size_t i = 1; i + 1 < vertex_indices.size(); i++) {
                face f{};
                f.vertex_indices = { vertex_indices[0], vertex_indices[i], vertex_indices[i + 1] };
                f.normal_indices = { normal_indices[0], normal_indices[i], normal_indices[i + 1] };
                faces.push_back(f);
            }
        }
    }
    
    file.close();

    std::vector<std::shared_ptr<triangle>> tris;
    for (const face& f : faces) {
        vec3 vertexA = vertices[f.vertex_indices[0]];
        vec3 vertexB = vertices[f.vertex_indices[1]];
        vec3 vertexC = vertices[f.vertex_indices[2]];

        vec3 normalA = normals[f.normal_indices[0]];
        vec3 normalB = normals[f.normal_indices[1]];
        vec3 normalC = normals[f.normal_indices[2]];

        std::shared_ptr<triangle> tri = std::make_shared<triangle>(std::array<vec3, 3>{vertexA, vertexB, vertexC}, std::make_unique<material>(get_null_mat()));
        
        //vec3 triangleNormals[3] = { normalA, normalB, normalC };
        //tri.SetNormals(triangleNormals); // only needed for barycentric shading
        tris.push_back(tri);
    }

    return tris;
}


void model_loader::split(std::string line, std::vector<std::string>& out) {
	std::string buffer;
	for (int i = 0; i < line.size(); i++) {
		const char c = line[i];
		if (c == '\n' || c == ' ') {
			out.push_back(buffer);
			buffer = "";
		}
		else buffer += c;
	}

	out.push_back(buffer);
}

/*
std::wstring model_loader::exe_path() {
	TCHAR buffer[MAX_PATH] = { 0 };
	GetModuleFileName(NULL, buffer, MAX_PATH);
	std::wstring::size_type pos = std::wstring(buffer).find_last_of(L"\\/");
	return std::wstring(buffer).substr(0, pos);
}

std::string model_loader::to_string(const std::wstring& wstr)
{
	using convert_typeX = std::codecvt_utf8<wchar_t>;
	std::wstring_convert<convert_typeX, wchar_t> converterX;
	return converterX.to_bytes(wstr);
}
*/