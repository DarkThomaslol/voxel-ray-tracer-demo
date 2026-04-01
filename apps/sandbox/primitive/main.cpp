#include "app.h"
#include "primitive_renderer.h"

namespace Tmpl8 {

	Application* CreateApplication()
	{
		return new Primitives::PrimitiveRenderer();
	}

} // namespace Tmpl8
