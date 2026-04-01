#include "app.h"
#include "light_renderer.h"

namespace Tmpl8 {

	Application* CreateApplication()
	{
		return new Lighting::LightRenderer();
	}

} // namespace Tmpl8
