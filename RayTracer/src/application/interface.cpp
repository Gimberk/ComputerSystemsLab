#define IMGUI_DEFINE_MATH_OPERATORS
#include "../ext/imgui/imgui.h"
#include "../ext/imgui/imgui_stdlib.h"

#include "interface.h"

namespace interface {
    void restart_render(std::shared_ptr<render_settings> settings) {
        settings->reset_accumulation.store(true);
        if (!settings->running)
            settings->imgui_reset_accumulation.store(true);
    }

	void render_viewport_panel(GLuint texture, ImVec2 render_dimensions, std::shared_ptr<render_settings> settings) {
		ImGui::Begin("Viewport");
		
		if (settings->imgui_reset_accumulation.load() && !settings->running) {
			ImGui::End();
			return;
		}

		ImVec2 available = ImGui::GetContentRegionAvail();
		
		if (available.x <= 0 || available.y <= 0) {
			ImGui::End();
			return;
		}

		float scale = std::min(available.x / render_dimensions.x, available.y / render_dimensions.y);

		ImVec2 image_size(render_dimensions.x * scale, render_dimensions.y * scale);

		ImVec2 offset((available.x - image_size.x) * 0.5f, (available.y - image_size.y) * 0.5f);

		ImGui::SetCursorPos(ImGui::GetCursorPos() + offset);

		ImGui::Image((ImTextureID)(intptr_t)texture, image_size, ImVec2(0, 0), ImVec2(1, 1));

		ImGui::End();
	}

    void render_settings_panel(std::shared_ptr<render_settings> settings) {
        ImGui::Begin("Render Settings");

        // ============================================================
        // RENDER CONTROL
        // ============================================================

        ImGui::SeparatorText("Render Control");

        ImGui::BeginDisabled(settings->running);
        if (ImGui::Button("Start", ImVec2(90, 0))) {
            settings->running = true;
            settings->imgui_reset_accumulation.store(false);
        }
        ImGui::EndDisabled();

        ImGui::SameLine();

        ImGui::BeginDisabled(!settings->running);
        if (ImGui::Button("Stop", ImVec2(90, 0))) {
            settings->running = false;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();

        if (ImGui::Button("Restart", ImVec2(90, 0))) {
            restart_render(settings);
        }

        ImGui::SameLine();

        ImVec4 color = settings->running ? ImVec4(0.2f, 0.85f, 0.3f, 1.0f) : ImVec4(0.85f, 0.65f, 0.2f, 1.0f);
        const char* text = settings->running ? "Rendering" : "Paused";

        ImVec2 pos = ImGui::GetCursorScreenPos();
        float radius = ImGui::GetTextLineHeight() * 0.25f;
        float centerY = pos.y + ImGui::GetTextLineHeight() * 0.5f + 4;

        // Draw the colored circle
        ImGui::GetWindowDrawList()->AddCircleFilled(
            ImVec2(pos.x + radius, centerY),
            radius,
            ImGui::ColorConvertFloat4ToU32(color)
        );

        // Offset cursor past the circle and render text
        ImGui::SetCursorScreenPos(ImVec2(pos.x + radius * 2.0f + 6.0f, pos.y));
        ImGui::TextColored(color, "%s", text);

        // ============================================================
        // IMAGE SETTINGS
        // ============================================================

        if (ImGui::CollapsingHeader("Image Settings", ImGuiTreeNodeFlags_DefaultOpen)) {

            ImGui::BeginDisabled(settings->running);
            ImGui::Text("Resolution");

            ImGui::SetNextItemWidth(40);
            ImGui::InputInt("Image Width", &settings->width, 0);

            int aspect_num = 16, aspect_denom = 9;

            ImGui::SetNextItemWidth(30);
            ImGui::InputInt("##Aspect RatioNum", &aspect_num, 0);
            ImGui::SameLine();
            ImGui::Text(":");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(30);
            ImGui::InputInt("##Aspect RatioDenom", &aspect_denom, 0);
            ImGui::SameLine();
            ImGui::Text("Aspect Ratio");
            if (ImGui::Button("Apply Dimensions")) {
                settings->aspect_ratio = static_cast<float>(aspect_num) / aspect_denom;
                settings->set_image_width(settings->width);
                restart_render(settings);
            }
            ImGui::EndDisabled();

            ImGui::Separator();

            ImGui::Text("Sampling");

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("Samples per pixel", &settings->samples_per_pixel, 1, 128);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("Maximum ray depth", &settings->max_ray_depth, 1, 64);

            ImGui::Checkbox("Adaptive Sampling", &settings->adaptive_sampling);

            ImGui::BeginDisabled(!settings->adaptive_sampling);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Absolute Tolerance", &settings->relative_tolerance,
                0.0001f, 0.1f, "%.5f");
            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Relative Tolerance", &settings->absolute_tolerance,
                0.0001f, 0.1f, "%.5f");

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("Minimum samples", &settings->min_samples, 1, 1024);
            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("Samples Per Convergence Check", &settings->samples_per_convergence_check, 1, 512);

            ImGui::EndDisabled();
        }

        // ============================================================
        // PERFORMANCE
        // ============================================================

        if (ImGui::CollapsingHeader("Performance", ImGuiTreeNodeFlags_DefaultOpen)) {

            ImGui::Text("Multithreading");

            ImGui::Checkbox("Enable multithreading", &settings->multithreading);

            ImGui::BeginDisabled(!settings->multithreading);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("Worker threads", &settings->worker_count,
                1, settings->maximum_worker_count);

            ImGui::SliderInt("Tile size", &settings->tile_size, 4, 128);

            ImGui::EndDisabled();

            ImGui::Separator();

            ImGui::Text("Rendering");

            //ImGui::SetNextItemWidth(-1);

            ImGui::Checkbox("Enable BVH", &settings->use_bvh);

            ImGui::BeginDisabled(settings->use_bvh);
            ImGui::Checkbox("Enable One-Layer BVH", &settings->use_one_layer_bvh);
            ImGui::EndDisabled();

            ImGui::Checkbox("Enable SIMD", &settings->use_simd);

            ImGui::Text("Russian Roulette");
            ImGui::Checkbox("Enable Russian Roulette", &settings->use_rr);

            ImGui::BeginDisabled(!settings->use_rr);
            ImGui::SliderInt("Depth", &settings->russian_roulette_depth, 1, 16);
            ImGui::EndDisabled();
        }

        // ============================================================
        // LIGHTING
        // ============================================================

        if (ImGui::CollapsingHeader("Lighting")) {

            ImGui::Checkbox("Direct lighting", &settings->direct_lighting);
            ImGui::Checkbox("Indirect lighting", &settings->indirect_lighting);

            ImGui::Separator();

            ImGui::Text("Sampling");

            ImGui::Checkbox("Next Event Estimation", &settings->use_nee);
            ImGui::Checkbox("Multiple Importance Sampling", &settings->use_mis);

            ImGui::Separator();

            ImGui::Text("Environment");

            ImGui::Checkbox("Enable environment lighting", &settings->environment_enabled);
            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Environment intensity",
                &settings->environment_intensity, 0.0f, 10.0f);
            // HDR Skybox file selection
        }

        // ============================================================
        // POST PROCESSING
        // ============================================================

        if (ImGui::CollapsingHeader("Post Processing", ImGuiTreeNodeFlags_DefaultOpen)) {

            ImGui::Checkbox("Enable denoising", &settings->denoising_enabled);

            ImGui::BeginDisabled(!settings->denoising_enabled);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("Denoising passes", &settings->atrous_pass_count, 1, 10);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Color sensitivity", &settings->atrous_c_phi, 0.01f, 2.0f);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Depth sensitivity", &settings->atrous_n_phi, 0.001f, 1.0f);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Normal sensitivity", &settings->atrous_d_phi, 0.001f, 1.0f);

            ImGui::EndDisabled();

            ImGui::Separator();

            ImGui::Text("Output");

            ImGui::Checkbox("Tone mapping", &settings->tone_mapping);
            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Exposure", &settings->exposure, -5.0f, 5.0f);
        }

        // ============================================================
        // DEBUGGING
        // ============================================================

        if (ImGui::CollapsingHeader("Debug Visualization")) {

            ImGui::Text("Display Mode");

            const char* display_modes[] = {
                "Final Render",
                "Direct Lighting",
                "Indirect Lighting",
                "Albedo",
                "Surface Normals",
                "Depth",
                "BVH Visualization",
                "Sample Count",
                "Variance"
            };

            //ImGui::SetNextItemWidth(-1);
            ImGui::Combo("Visualization", &settings->debug_mode,
                display_modes, IM_ARRAYSIZE(display_modes));

            ImGui::Separator();

            ImGui::Checkbox("Show BVH bounding boxes", &settings->show_bvh);
            ImGui::Checkbox("Show light sources", &settings->show_lights);
            ImGui::Checkbox("Show sample distribution", &settings->show_samples);
        }

        // ============================================================
        // OUTPUT
        // ============================================================

        if (ImGui::CollapsingHeader("Output")) {

            ImGui::Checkbox("Automatically save completed render",
                &settings->auto_save);

            ImGui::BeginDisabled(!settings->auto_save);
            ImGui::InputText("Output filename", &settings->output_filename);
            ImGui::EndDisabled();
        }

        if (ImGui::Button("Save Current Render", ImVec2(-1, 0))) settings->save_render.store(true);

        ImGui::End();
	}

	void render(application_window& window, std::shared_ptr<render_settings> settings) {
		render_viewport_panel(window.get_texture(), window.get_viewport_size(), settings);
		render_settings_panel(settings);
	}
}