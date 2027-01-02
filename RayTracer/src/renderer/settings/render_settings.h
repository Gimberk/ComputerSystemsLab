#pragma once

#include "../utility/vec3.h"
#include "../utility/color.h"

enum display_mode {
    Final_Render,
    Direct_Lighting,
    Indirect_Lighting,
    Albedo,
    Surface_Normals,
    Depth,
    BVH_Visualization,
    Sample_Count,
    Variance
};

struct render_settings {
    double aspect_ratio = 16.0 / 9.0;

    // russian roulette settings
    int russian_roulette_depth = 5; // min depth before rr activation
    bool use_rr = true;

    // adaptive sampling
    float absolute_tolerance = 0.005f, relative_tolerance = 0.05f;
    int min_samples = 50, samples_per_convergence_check = 10;

    std::atomic<bool> reset_accumulation{ false };
    std::atomic<bool> imgui_reset_accumulation{ false };
    std::atomic<bool> save_render{ false };

    float atrous_c_phi = 0.05f, atrous_n_phi = 0.15, atrous_d_phi = 0.15;
    int atrous_pass_count = 3;

    bool environment_enabled = true;
    float environment_intensity = 1.0f;

    int width = 600, height = 337;

    bool use_mis = true;
    bool use_nee = true;

    bool use_bvh = true, use_one_layer_bvh = true;
    bool use_simd = true;

    int tile_size = 64;

    int maximum_worker_count = 6;
    int worker_count = maximum_worker_count;

    bool direct_lighting = true, indirect_lighting = true;

    float exposure = 0.0f;

    int debug_mode = 0;

    double minimum_depth_view = 0, maximum_depth_view = 100;
    double absolute_maximum_depth_view = 500;

    bool tone_mapping = true;
    bool show_lights = false;
    bool show_samples = false;
    bool multithreading = true;
    bool auto_save = true;
    bool denoising_enabled = true;

    std::string output_filename = "no";

    int max_ray_depth = 50;

    int accumulation_target = 1000;
    int thread_count = 6;

    int samples_per_pixel = 1;

    bool adaptive_sampling = true;

    bool running = false;

    const int get_image_height() const { return image_height; }

    const int get_image_width() const { return image_width; }

    void set_image_width(const int width) {
        if (aspect_ratio < 0) {
            std::cerr << "WTF do you want me to do with a negative aspect ratio?" << '\n';
            return;
        }

        image_width = width;
        image_height = width / aspect_ratio;
    }

private:
    int image_height = -1, image_width = -1;
};