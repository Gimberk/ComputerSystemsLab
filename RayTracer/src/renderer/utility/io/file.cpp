#include "file.h"

#include <fstream>
#include <stdexcept>

void file::save_frame_buffer_progress(const std::vector<unsigned char>& data) {
	std::ofstream out_file(fn_frame_buffer, std::ios::binary);
	if (!out_file) throw std::runtime_error("Failed to open file for writing.");

	if (!data.empty()) out_file.write(reinterpret_cast<const char*>(data.data()), data.size());
}

void file::load_frame_buffer_progress(std::vector<unsigned char>* out) {
	std::ifstream in_file(fn_frame_buffer, std::ios::binary | std::ios::ate);
	if (!in_file) throw std::runtime_error("Failed to open file for reading.");

	std::streamsize size = in_file.tellg();
	in_file.seekg(0, std::ios::beg);

	if (size > 0) {
		out->resize(size);
		in_file.read(reinterpret_cast<char*>(out->data()), size);
	}
	else out->clear();
}