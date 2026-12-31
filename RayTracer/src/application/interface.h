#pragma once

#include "application_window.h"

#include "../renderer/settings/atrous_settings.h"
#include "../renderer/settings/render_settings.h"

namespace interface {
	void render(application_window& window, std::shared_ptr<render_settings> settings, std::shared_ptr<atrous_settings> atrous);
}