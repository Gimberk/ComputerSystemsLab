#pragma once

#include <vector>
#include <string>
#include <filesystem>

class file
{
public:
#ifndef _MSC_VER
	const inline static std::string fn_frame_buffer = ("/csl/users/2027jfleming/Desktop/ComputerSystemsLab/RayTracer/data/frame_buffer.sav";
#else
	const inline static std::string fn_frame_buffer = "C:\\Users\\james\\source\\repos\\RayTracer\\RayTracer\\data\\frame_buffer.sav";
#endif

	static void save_frame_buffer_progress(const std::vector<unsigned char>& data);

	static void load_frame_buffer_progress(std::vector<unsigned char>* out);
};