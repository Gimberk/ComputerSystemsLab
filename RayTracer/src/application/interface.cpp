#define IMGUI_DEFINE_MATH_OPERATORS
#include "../ext/imgui/imgui.h"

#include "interface.h"

namespace interface {
	void render_viewport(GLuint texture, ImVec2 render_dimensions) {
		ImGui::Begin("Viewport");
		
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

	void render(application_window& window) {
		render_viewport(window.get_texture(), window.get_viewport_size());
	}
}