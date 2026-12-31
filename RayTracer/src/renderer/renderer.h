#pragma once

// This is a wrapper struct containing all the random but necessary bullshit 
// for communication between the Path Tracer and the application side

#include <vector>

#include "settings/atrous_settings.h"
#include "settings/render_settings.h"

#include "utility/pixel_statistics.h"

#include "world.h"

#include <memory>

struct renderer {
	renderer(std::shared_ptr<render_settings> settings, std::shared_ptr<atrous_settings> atrous, skybox* sky = nullptr);

	void clear_accumulation();

	void apply_post_processing(std::vector<color> hdr, std::vector<unsigned char>& framebuffer) const;

	const std::vector<color>& get_final_render();

	const std::vector<pixel_statistics>& get_pixel_stats() { return cam->pixels; }

private:
	void initialize(skybox* sky = nullptr);

private:
	thread_pool pool;

	std::shared_ptr<render_settings> settings;
	std::shared_ptr<atrous_settings> atrous;

	std::unique_ptr<world> scene = nullptr;
	std::unique_ptr<camera> cam = nullptr;
};