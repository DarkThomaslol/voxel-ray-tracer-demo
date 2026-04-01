#pragma once
#include "template.h"
#include "rendering/materials/material_manager.h"

namespace Tmpl8
{
	class MaterialEditor
	{
	public:
		MaterialEditor();
		~MaterialEditor() = default;

		bool Initialize(MaterialManager* materialManager);

		bool Draw();

	private:
		bool isInitialized;
		MaterialManager* manager;

		/* AI generated the code below */

		uint selectedIndex;
		Material editBuffer;
		bool bufferDirty;

		//Helper functions
		void LoadBuffer(uint index);
		void CommitBuffer(uint index);
		bool DrawMaterialProperties();
		void DrawMaterialPreview() const;
		bool DrawF0Presets();
		void Tooltip(const char* text);
	};
}