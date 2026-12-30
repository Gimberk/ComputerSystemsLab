#pragma once

#include <string>
#include <codecvt>
#include <vector>
#include <memory>

#include "../hittables/primitives/triangle.h"

class model_loader
{
public:
	static std::vector<std::shared_ptr<triangle>> load_model(const std::string, const vec3&, const double);
	static std::string get_model_path();
	//static std::wstring exe_path();
	//static std::string to_string(const std::wstring&);
private:
	static void split(std::string line, std::vector<std::string>&);

	static int parse_obj_index(const std::string& index, size_t count);

	static int parse_face_vertex(const std::string& token, size_t vertex_count, size_t normal_count);

	static int parse_face_normal(const std::string& token, size_t normal_count);
};