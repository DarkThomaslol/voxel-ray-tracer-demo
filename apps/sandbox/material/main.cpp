#include "app.h"
#include "material_renderer.h"

namespace Tmpl8 {

	Application* CreateApplication()
	{
		return new Materialization::MaterialRenderer();
	}

} // namespace Tmpl8
