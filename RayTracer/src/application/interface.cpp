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
        }

        // ============================================================
        // PERFORMANCE
        // ============================================================

        if (ImGui::CollapsingHeader("Performance", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("Adaptive Sampling");

            ImGui::Checkbox("Enable Adaptive Sampling", &settings->adaptive_sampling);

            ImGui::BeginDisabled(!settings->adaptive_sampling);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Absolute Tolerance", &settings->relative_tolerance,
                0.0001f, 0.1f, "%.5f");
            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Relative Tolerance", &settings->absolute_tolerance,
                0.0001f, 0.1f, "%.5f");

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("Minimum samples", &settings->min_samples, 1, 1000);
            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("Samples Per Convergence Check", &settings->samples_per_convergence_check, 1, 100);

            ImGui::EndDisabled();

            ImGui::Separator();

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

            ImGui::Separator();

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
            if (ImGui::Checkbox("Compute Direct lighting", &settings->direct_lighting)) restart_render(settings);
            if (ImGui::Checkbox("Compute Indirect lighting", &settings->indirect_lighting)) restart_render(settings);

            ImGui::Separator();

            ImGui::Text("Sampling");

            ImGui::Checkbox("Enable Light Sampling (NEE)", &settings->use_nee);

            ImGui::BeginDisabled(!settings->use_nee);
            ImGui::Checkbox("Multiple Importance Sampling", &settings->use_mis);
            ImGui::EndDisabled();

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
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Only applied after a frame is rendered; modifications are not accumulated. Changes can be applied while renderer is paused.");

            ImGui::Checkbox("Enable Denoising", &settings->denoising_enabled);

            ImGui::BeginDisabled(!settings->denoising_enabled);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("Denoising Passes", &settings->atrous_pass_count, 1, 10);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Color Sensitivity", &settings->atrous_c_phi, 0.01f, 2.0f);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Depth Sensitivity", &settings->atrous_n_phi, 0.001f, 1.0f);

            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Normal Sensitivity", &settings->atrous_d_phi, 0.001f, 1.0f);

            ImGui::EndDisabled();

            ImGui::Separator();

            ImGui::Text("Output");

            ImGui::Checkbox("Tone Mapping", &settings->tone_mapping);
            //ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("Exposure", &settings->exposure, -20.0f, 20.0f);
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
            if (ImGui::Combo("Visualization", &settings->debug_mode,
                display_modes, IM_ARRAYSIZE(display_modes))) restart_render(settings);

            if (settings->debug_mode == display_mode::Depth) {
                const double min_limit = 0.0;
                if (ImGui::SliderScalar("Minimum Depth", ImGuiDataType_Double, &settings->minimum_depth_view, &min_limit, &settings->absolute_maximum_depth_view)) {
                    if (settings->minimum_depth_view > settings->maximum_depth_view)
                        settings->maximum_depth_view = settings->minimum_depth_view;

                    restart_render(settings);
                }
                if (ImGui::SliderScalar("Maximum Depth", ImGuiDataType_Double, &settings->maximum_depth_view, &min_limit, &settings->absolute_maximum_depth_view)) {
                    if (settings->maximum_depth_view < settings->minimum_depth_view)
                        settings->minimum_depth_view = settings->maximum_depth_view;

                    restart_render(settings);
                }
            }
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